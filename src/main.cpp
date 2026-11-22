// SPDX-License-Identifier: GPL-2.0-only
// lightsd: device-independent notification light daemon.
//
//   lightsd                       run (user session)
//   lightsd --list                summarise the device description
//   lightsd --writable            light files the session must write
//   lightsd --capabilities        what Settings > Lights offers, as JSON
//   lightsd --preview EFFECT [SECONDS] [--level PERCENT]
#include "config.h"
#include "description.h"
#include "engine.h"
#include "output.h"
#include "service.h"
#include "settings.h"

#include <QCoreApplication>
#include <QCommandLineParser>
#include <QElapsedTimer>
#include <QJsonDocument>
#include <QTextStream>
#include <QSocketNotifier>
#include <QThread>

#include <fcntl.h>
#include <signal.h>
#include <unistd.h>

using namespace lightsd;

namespace {

QTextStream &out()
{
    static QTextStream s(stdout);
    return s;
}

void list(const Description &d)
{
    out() << d.name() << " - " << d.elements().size() << " elements\n";
    for (const QString &g : d.groupOrder())
        out() << "  group " << g << ' ' << d.group(g).size() << '\n';
    out() << "  effects: " << QStringList(d.effects().keys()).join(QStringLiteral(", ")) << '\n';
    for (const QString &event : d.events().keys())
        out() << "  event " << event << ": "
              << d.events().value(event).toObject().value(QStringLiteral("effect")).toString() << '\n';
}

int preview(Description &d, const QString &name, double seconds, double level)
{
    Output output(d);
    Settings settings(d);
    QString error;
    if (!output.init(&error)) {
        qCritical("lightsd: %s", qPrintable(error));
        return 1;
    }
    auto effect = Effect::create(d, QJsonValue(name), &error);
    if (!effect) {
        qCritical("lightsd: %s", qPrintable(error));
        return 1;
    }
    Context ctx;
    ctx.level = level;
    QElapsedTimer clock;
    clock.start();
    while (clock.elapsed() < seconds * 1000.0) {
        Frame frame;
        if (!effect->render(clock.elapsed() / 1000.0, ctx, frame))
            break;
        output.show(frame, settings.brightness());
        QThread::msleep(TickMs);
    }
    output.clear();
    return 0;
}

// SIGTERM/SIGINT end the event loop (self-pipe), so ~Engine turns the
// lights off before exit.
int signalPipe[2] = {-1, -1};

void onSignal(int)
{
    const char c = 1;
    ssize_t ignored = ::write(signalPipe[1], &c, 1);
    (void)ignored;
}

bool quitOnSignals(QCoreApplication &app)
{
    if (::pipe2(signalPipe, O_CLOEXEC | O_NONBLOCK) != 0)
        return false;
    auto *notifier = new QSocketNotifier(signalPipe[0], QSocketNotifier::Read, &app);
    QObject::connect(notifier, &QSocketNotifier::activated, &app, &QCoreApplication::quit);
    struct sigaction sa = {};
    sa.sa_handler = onSignal;
    sigemptyset(&sa.sa_mask);
    return ::sigaction(SIGTERM, &sa, nullptr) == 0 && ::sigaction(SIGINT, &sa, nullptr) == 0;
}

} // namespace

int main(int argc, char **argv)
{
    QCoreApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("lightsd"));
    app.setApplicationVersion(QStringLiteral(LIGHTSD_VERSION));

    QCommandLineParser parser;
    parser.setApplicationDescription(QStringLiteral("Notification light daemon"));
    parser.addHelpOption();
    parser.addVersionOption();
    const QCommandLineOption listOpt(QStringLiteral("list"), QStringLiteral("Summarise the device description."));
    const QCommandLineOption writableOpt(QStringLiteral("writable"), QStringLiteral("Print the light files to make writable."));
    const QCommandLineOption capsOpt(QStringLiteral("capabilities"), QStringLiteral("Print the settings capabilities as JSON."));
    const QCommandLineOption previewOpt(QStringLiteral("preview"), QStringLiteral("Play an effect and exit."), QStringLiteral("effect"));
    const QCommandLineOption levelOpt(QStringLiteral("level"), QStringLiteral("Battery level for meter effects."), QStringLiteral("percent"), QStringLiteral("60"));
    parser.addOptions({listOpt, writableOpt, capsOpt, previewOpt, levelOpt});
    parser.addPositionalArgument(QStringLiteral("seconds"), QStringLiteral("Preview length (default 6)."), QStringLiteral("[seconds]"));
    parser.process(app);

    const SystemConfig config = SystemConfig::load();
    const QString path = config.descriptionPath();
    if (path.isEmpty()) {
        qInfo("lightsd: no light description configured (%s/lightsd.conf); nothing to do", LIGHTSD_SYSCONFDIR);
        return 0;
    }
    Description d;
    QString error;
    if (!d.load(path, &error)) {
        qCritical("lightsd: %s: %s", qPrintable(path), qPrintable(error));
        return 1;
    }

    if (parser.isSet(listOpt)) {
        list(d);
        return 0;
    }
    if (parser.isSet(writableOpt)) {
        for (const QString &file : d.writablePaths())
            out() << file << '\n';
        return 0;
    }
    if (parser.isSet(capsOpt)) {
        out() << QJsonDocument::fromJson(Service::capabilities(d).toUtf8()).toJson();
        return 0;
    }
    if (parser.isSet(previewOpt)) {
        const QStringList args = parser.positionalArguments();
        const double seconds = args.isEmpty() ? 6.0 : args.first().toDouble();
        return preview(d, parser.value(previewOpt), seconds, parser.value(levelOpt).toDouble() / 100.0);
    }

    Output output(d);
    if (!output.init(&error)) {
        qCritical("lightsd: %s", qPrintable(error));
        return 1;
    }
    Settings settings(d);
    Engine engine(d, settings, output);
    if (!engine.start(&error)) {
        qCritical("lightsd: %s", qPrintable(error));
        return 1;
    }
    Service service(d, engine);
    if (!service.registerOnBus(&error))
        qWarning("lightsd: %s (settings previews unavailable)", qPrintable(error));

    if (!quitOnSignals(app))
        qWarning("lightsd: cannot handle signals");
    qInfo("lightsd: running %s (%d elements, %d backends)", qPrintable(d.name()),
          d.elements().size(), d.backends().size());
    return app.exec();
}
