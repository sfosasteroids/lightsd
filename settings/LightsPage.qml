// SPDX-License-Identifier: GPL-2.0-only
// Settings > Lights: what lightsd shows, per event, for this device.
// The choices come from lightsd (Capabilities), the values live in dconf
// under /desktop/lightsd, where lightsd picks them up immediately.
import QtQuick 2.0
import Sailfish.Silica 1.0
import Nemo.Configuration 1.0
import Nemo.DBus 2.0

Page {
    id: page

    property var capabilities: null
    property bool loading: true
    // Display order on the page; events the device does not offer are skipped.
    readonly property var eventOrder: ["notification", "call", "charging"]

    function events() {
        if (!capabilities)
            return []
        var list = []
        for (var i = 0; i < eventOrder.length; ++i) {
            var name = eventOrder[i]
            var spec = capabilities.events[name]
            if (spec)
                list.push({ "name": name, "spec": spec })
        }
        return list
    }

    DBusInterface {
        id: lightsd
        service: "org.lightsd"
        path: "/org/lightsd"
        iface: "org.lightsd.Lights"
        bus: DBus.SessionBus

        function preview(effect, seconds) {
            call("Preview", [effect, seconds])
        }
    }

    Component.onCompleted: {
        lightsd.typedCall("Capabilities", [], function(result) {
            page.capabilities = JSON.parse(result)
            page.loading = false
        }, function() {
            page.loading = false
        })
    }

    ConfigurationValue {
        id: brightness
        key: "/desktop/lightsd/brightness"
        defaultValue: page.capabilities ? page.capabilities.brightness : 60
    }

    SilicaFlickable {
        anchors.fill: parent
        contentHeight: column.height + Theme.paddingLarge

        BusyIndicator {
            anchors.centerIn: parent
            size: BusyIndicatorSize.Large
            running: page.loading
        }

        ViewPlaceholder {
            enabled: !page.loading && !page.capabilities
            text: "Lights are not available"
            hintText: "The lights service is not running"
        }

        Column {
            id: column
            width: parent.width
            visible: page.capabilities !== null

            PageHeader {
                title: page.capabilities && page.capabilities.ui_name ? page.capabilities.ui_name : "Lights"
            }

            Repeater {
                model: page.events()
                delegate: LightsEventSection {
                    width: column.width
                    event: modelData.name
                    spec: modelData.spec
                    onPreviewRequested: lightsd.preview(effect, seconds)
                }
            }

            SectionHeader {
                text: "Brightness"
            }

            Slider {
                width: parent.width
                minimumValue: 10
                maximumValue: 255
                stepSize: 1
                value: brightness.value
                valueText: Math.round(sliderValue / 255 * 100) + " %"
                label: "Light brightness"
                onDownChanged: {
                    if (down)
                        return
                    brightness.value = Math.round(sliderValue)
                    var sample = page.events()[0]
                    if (sample)
                        lightsd.preview(sample.spec.effect, 2.5)
                }
            }
        }

        VerticalScrollDecorator {}
    }
}
