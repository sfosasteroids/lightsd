// SPDX-License-Identifier: GPL-2.0-only
// One event on Settings > Lights: whether it lights up, and with which effect.
import QtQuick 2.0
import Sailfish.Silica 1.0
import Nemo.Configuration 1.0

Column {
    id: section

    property string event
    property var spec   // {mandatory, default, effect, offer: [{id, label}]}

    signal previewRequested(string effect, real seconds)

    readonly property var titles: ({
        "notification": "Notifications",
        "call": "Incoming calls",
        "charging": "Charging"
    })
    readonly property var switchTexts: ({
        "notification": "Light up on notifications",
        "call": "Light up on incoming calls",
        "charging": "Show battery level while charging"
    })
    readonly property var descriptions: ({
        "charging": "Hides when the phone lies still"
    })
    readonly property real previewSeconds: event === "call" ? 3.0 : 2.5

    function offerIndex(id) {
        for (var i = 0; i < spec.offer.length; ++i) {
            if (spec.offer[i].id === id)
                return i
        }
        return 0
    }

    ConfigurationValue {
        id: enabledSetting
        key: "/desktop/lightsd/" + section.event + "/enabled"
        defaultValue: section.spec["default"]
    }

    ConfigurationValue {
        id: effectSetting
        key: "/desktop/lightsd/" + section.event + "/effect"
        defaultValue: section.spec.effect
    }

    SectionHeader {
        text: section.titles[section.event] || section.event
    }

    TextSwitch {
        visible: !section.spec.mandatory
        text: section.switchTexts[section.event] || section.event
        description: section.descriptions[section.event] || ""
        checked: enabledSetting.value
        automaticCheck: false
        onClicked: enabledSetting.value = !checked
    }

    ComboBox {
        width: parent.width
        label: "Effect"
        enabled: section.spec.mandatory || enabledSetting.value
        visible: section.spec.offer.length > 1
        currentIndex: section.offerIndex(effectSetting.value)

        menu: ContextMenu {
            Repeater {
                model: section.spec.offer
                delegate: MenuItem {
                    text: modelData.label
                    onClicked: {
                        effectSetting.value = modelData.id
                        section.previewRequested(modelData.id, section.previewSeconds)
                    }
                }
            }
        }
    }
}
