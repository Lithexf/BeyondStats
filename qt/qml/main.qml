import QtQuick
import QtQuick.Window
import com.pocketbook.controls
import "."

Window {
    id: root

    visible: true
    width: screenW
    height: screenH - panelH
    color: GlobalValues.defaultBackgroundColor
    title: "BeyondStats"

    function dismissTopDialog() {
        if (restartDialog.visible) {
            restartDialog.dismiss()
            return true
        }
        if (updateDialog.visible) {
            updateDialog.dismiss()
            return true
        }
        if (settingsDialog.visible) {
            settingsDialog.dismiss()
            return true
        }
        if (dayDialog.visible) {
            dayDialog.dismiss()
            return true
        }
        if (completedBookDialog.visible) {
            completedBookDialog.dismiss()
            return true
        }
        return false
    }

    AppHeader {
        id: appHeader

        anchors.top: parent.top
        anchors.left: parent.left
        anchors.right: parent.right

        title: root.title
        onClose: Qt.quit()

        Rectangle {
            width: GlobalValues.defaultListItemHeight
            height: GlobalValues.defaultListItemHeight
            radius: width / 2
            color: settingsTap.pressed
                   ? GlobalValues.defaultTextColor : "transparent"

            Canvas {
                anchors.centerIn: parent
                width: parent.width * 0.45
                height: parent.height * 0.45
                property bool inv: settingsTap.pressed
                onInvChanged: requestPaint()
                onPaint: {
                    var ctx = getContext("2d");
                    ctx.clearRect(0, 0, width, height);
                    ctx.fillStyle = inv
                        ? GlobalValues.defaultBackgroundColor
                        : GlobalValues.defaultTextColor;
                    var barH = Math.max(Math.round(height / 10), 1);
                    var gap = (height - 3 * barH) / 2;
                    for (var i = 0; i < 3; i++)
                        ctx.fillRect(0, i * (barH + gap), width, barH);
                }
            }

            TapHandler {
                id: settingsTap
                onTapped: {
                    settingsDialog.refresh()
                    settingsDialog.visible = true
                }
            }
        }
    }

    // Firmware-style tab bar: four large zones, active tab underlined.
    Item {
        id: tabBar

        anchors.top: appHeader.bottom
        anchors.left: parent.left
        anchors.right: parent.right
        height: GlobalValues.defaultListItemHeight

        property int current: 0
        onCurrentChanged: {
            if (dayDialog.visible)
                dayDialog.dismiss()
            if (completedBookDialog.visible)
                completedBookDialog.dismiss()
        }

        Row {
            anchors.fill: parent

            Repeater {
                model: ["Overview", "Activity", "Calendar", "Completed"]

                Item {
                    required property string modelData
                    required property int index

                    width: tabBar.width / 4
                    height: tabBar.height

                    StyledText {
                        anchors.centerIn: parent
                        styledFont: index === tabBar.current
                                    ? FontStyles.BodyLBold : FontStyles.BodyL
                        color: index === tabBar.current
                               ? GlobalValues.defaultTextColor
                               : GlobalValues.defaultDisabledTextColor
                        text: modelData
                    }

                    Rectangle {
                        visible: index === tabBar.current
                        anchors.bottom: parent.bottom
                        anchors.horizontalCenter: parent.horizontalCenter
                        width: parent.width * 0.55
                        height: Global.dp(4)
                        color: GlobalValues.defaultTextColor
                    }

                    MouseArea {
                        anchors.fill: parent
                        onClicked: tabBar.current = index
                    }
                }
            }
        }

        Rectangle {
            anchors.bottom: parent.bottom
            anchors.left: parent.left
            anchors.right: parent.right
            height: GlobalValues.defaultSolidSeparatorThickness
            color: GlobalValues.defaultBorderColor
        }
    }

    FocusScope {
        anchors.top: tabBar.bottom
        anchors.bottom: parent.bottom
        anchors.left: parent.left
        anchors.right: parent.right
        focus: true

        Keys.onPressed: function (event) {
            if (event.key === Qt.Key_Home) {
                event.accepted = true;
                Qt.quit();
            } else if (event.key === Qt.Key_Back || event.key === Qt.Key_Escape) {
                event.accepted = true;
                if (!root.dismissTopDialog())
                    Qt.quit();
            } else if (event.key === Qt.Key_Menu) {
                event.accepted = true;
                if (settingsDialog.visible) {
                    settingsDialog.dismiss();
                } else if (!root.dismissTopDialog()) {
                    settingsDialog.refresh();
                    settingsDialog.visible = true;
                }
            } else if (!restartDialog.visible && !updateDialog.visible
                       && !settingsDialog.visible && !dayDialog.visible
                       && !completedBookDialog.visible) {
                if (event.key === Qt.Key_Left) {
                    event.accepted = true;
                    if (tabBar.current > 0)
                        tabBar.current = tabBar.current - 1;
                } else if (event.key === Qt.Key_Right) {
                    event.accepted = true;
                    if (tabBar.current < 3)
                        tabBar.current = tabBar.current + 1;
                } else if (event.key === Qt.Key_PageUp || event.key === Qt.Key_PageDown) {
                    var delta = event.key === Qt.Key_PageUp ? -1 : 1;
                    event.accepted = true;
                    if (tabBar.current === 0 && overviewTab.books.length > 1) {
                        var ni = Math.max(0, Math.min(overviewTab.books.length - 1,
                                                      overviewTab.bookIdx + delta));
                        overviewTab.bookIdx = ni;
                    } else if (tabBar.current === 1) {
                        streakTab.shiftMonth(delta);
                    } else if (tabBar.current === 2) {
                        calendarTab.shiftMonth(delta);
                    } else if (tabBar.current === 3) {
                        completedTab.pageBy(delta);
                    }
                }
            }
        }

        OverviewTab {
            id: overviewTab
            anchors.fill: parent
            visible: tabBar.current === 0
        }

        StreakTab {
            id: streakTab
            anchors.fill: parent
            visible: tabBar.current === 1
        }

        CalendarTab {
            id: calendarTab
            anchors.fill: parent
            visible: tabBar.current === 2
            onDaySelected: function (year, month, day, title, entry) {
                dayDialog.year = year;
                dayDialog.month = month;
                dayDialog.day = day;
                dayDialog.title = title;
                dayDialog.entry = entry;
                dayDialog.visible = true;
            }
        }

        CompletedTab {
            id: completedTab
            anchors.fill: parent
            visible: tabBar.current === 3
            onBookSelected: function (book) {
                completedBookDialog.book = book;
                completedBookDialog.title = "Book details";
                completedBookDialog.visible = true;
            }
        }
    }

    Connections {
        target: stats

        function onUpdateAvailablePrompt() {
            updateDialog.visible = true
        }

        function onDataChanged() {
            if (dayDialog.visible && dayDialog.year > 0 && dayDialog.month > 0
                    && dayDialog.day > 0) {
                var mData = stats.month(dayDialog.year, dayDialog.month)
                if (stats.lastError === "" && mData && mData.days) {
                    var updated = mData.days[dayDialog.day - 1]
                    if (updated && (updated.secs || 0) > 0) {
                        var dateLabel = Tr.monthsFull[dayDialog.month - 1]
                                        + " " + dayDialog.day
                        dayDialog.title = dateLabel + "  ·  " + Tr.fmtHM(updated.secs)
                        dayDialog.entry = updated
                    } else {
                        dayDialog.dismiss()
                    }
                }
            }
            if (!completedBookDialog.visible)
                return
            var refreshed = stats.completedBooks()
            if (stats.lastError !== "")
                return
            var wanted = String(completedBookDialog.book.bookId || "")
            for (var i = 0; i < refreshed.length; ++i) {
                if (String(refreshed[i].bookId || "") === wanted) {
                    completedBookDialog.book = refreshed[i]
                    completedBookDialog.title = "Book details"
                    return
                }
            }
            completedBookDialog.dismiss()
        }
    }

    PanelDialog {
        id: updateDialog
        z: 11

        title: "New version available"

        StyledText {
            width: parent.width
            styledFont: FontStyles.Body
            color: GlobalValues.defaultTextColor
            wrapMode: Text.Wrap
            text: "New version (%1) is available.\n\nCheck the following link:\ngithub.com/Lithexf/BeyondStats".arg(stats.latestVersion)
        }

        footer: Rectangle {
            width: parent.width
            height: Global.dp(48)
            color: GlobalValues.defaultTextColor

            StyledText {
                anchors.centerIn: parent
                styledFont: FontStyles.BodyLBold
                color: GlobalValues.defaultBackgroundColor
                text: "Close"
            }

            MouseArea {
                anchors.fill: parent
                onClicked: updateDialog.dismiss()
            }
        }
    }

    PanelDialog {
        id: restartDialog
        z: 11

        title: "Restart required"

        Row {
            width: parent.width
            spacing: Global.dp(16)

            Rectangle {
                width: Global.dp(44)
                height: width
                radius: width / 2
                color: "transparent"
                border.width: GlobalValues.dialogBorderWidth
                border.color: GlobalValues.defaultTextColor

                StyledText {
                    anchors.centerIn: parent
                    styledFont: FontStyles.Heading3
                    color: GlobalValues.defaultTextColor
                    text: "?"
                }
            }

            StyledText {
                width: parent.width - Global.dp(60)
                styledFont: FontStyles.Body
                color: GlobalValues.defaultTextColor
                wrapMode: Text.Wrap
                text: "Autostart is off. Restart the reader so books open directly in the stock reader and G-sensor rotation works again."
            }
        }

        Row {
            width: parent.width
            spacing: Global.dp(12)

            Rectangle {
                width: (parent.width - parent.spacing) / 2
                height: Global.dp(48)
                color: GlobalValues.defaultTextColor

                StyledText {
                    anchors.centerIn: parent
                    styledFont: FontStyles.BodyLBold
                    color: GlobalValues.defaultBackgroundColor
                    text: "Restart now"
                }

                MouseArea {
                    anchors.fill: parent
                    onClicked: stats.rebootDevice()
                }
            }

            Rectangle {
                width: (parent.width - parent.spacing) / 2
                height: Global.dp(48)
                color: GlobalValues.defaultBackgroundColor
                border.width: GlobalValues.dialogBorderWidth
                border.color: GlobalValues.defaultTextColor

                StyledText {
                    anchors.centerIn: parent
                    styledFont: FontStyles.BodyLBold
                    color: GlobalValues.defaultTextColor
                    text: "Later"
                }

                MouseArea {
                    anchors.fill: parent
                    onClicked: restartDialog.dismiss()
                }
            }
        }
    }

    PanelDialog {
        id: settingsDialog

        title: "Settings"
        property var status: ({ enabled: false, available: false, message: "" })
        property bool autostartFailed: false

        function refresh() {
            autostartFailed = false
            status = stats.autostartStatus()
        }

        function updateStatusText() {
            if (stats.updateState === "checking")
                return "Checking for new version …"
            if (stats.updateState === "available")
                return "New version on GitHub: " + stats.latestVersion
            if (stats.updateState === "current")
                return "BeyondStats is up to date."
            if (stats.updateState !== "error")
                return "Not checked yet."
            if (stats.updateErrorKey === "network" || stats.updateError === -1)
                return "No Wi-Fi connection."
            if (stats.updateErrorKey === "download" || stats.updateError === -2)
                return "Update check failed."
            if (stats.updateErrorKey === "response" || stats.updateError === -3)
                return "Invalid release response."
            if (stats.updateErrorKey === "unsupported" || stats.updateError === -7)
                return "This firmware does not support Wi-Fi update checks."
            if (stats.updateErrorKey === "settings")
                return "Could not save update setting."
            return "Update check failed."
        }

        StyledText {
            width: parent.width
            styledFont: FontStyles.BodyLBold
            color: GlobalValues.defaultTextColor
            text: "Tracking"
        }

        SettingsBitmapTextSwitcher {
            width: parent.width
            height: GlobalValues.defaultListItemHeight
            title: "Autostart"
            switch_value: settingsDialog.status.enabled === true
            enabled: settingsDialog.status.available === true
                     || settingsDialog.status.enabled === true
            opacity: enabled ? 1 : 0.45

            onAction: {
                var wanted = !settingsDialog.status.enabled
                settingsDialog.status = stats.setAutostartEnabled(wanted)
                settingsDialog.autostartFailed = (settingsDialog.status.enabled !== wanted)
                if (settingsDialog.status.enabled === wanted && !wanted) {
                    restartDialog.visible = true
                }
            }
        }

        StyledText {
            width: parent.width
            styledFont: FontStyles.BodyS
            color: GlobalValues.defaultDisabledTextColor
            wrapMode: Text.Wrap
            text: settingsDialog.status.thirdPartyReader !== 0
                ? settingsDialog.status.enabled === true
                  ? "The other reader remains the default. The BeyondStats handler is also installed before the stock reader."
                  : "The other reader remains the default. Enabling leaves its association unchanged."
                : settingsDialog.status.enabled === true
                  ? "Tracking starts automatically for EPUB, FB2, and CBZ. On some devices this can disable G-sensor rotation in the reader."
                  : "Open BeyondStats once after each restart to start tracking. Books open directly in the stock reader and G-sensor rotation remains available."
        }

        StyledText {
            readonly property bool isThirdPartyNote:
                settingsDialog.status.thirdPartyReader !== 0
            visible: isThirdPartyNote && settingsDialog.status.enabled !== true
            width: parent.width
            styledFont: FontStyles.BodyS
            color: GlobalValues.defaultDisabledTextColor
            wrapMode: Text.Wrap
            text: settingsDialog.status.thirdPartyReader === 1
                ? "KOReader is registered. Enabling keeps it as the default."
                : "Another reader is registered. Enabling keeps it as the default."
        }

        StyledText {
            visible: settingsDialog.status.message !== ""
                     && (settingsDialog.autostartFailed
                         || settingsDialog.status.thirdPartyReader === 0
                         || settingsDialog.status.available !== true)
            width: parent.width
            styledFont: FontStyles.BodyS
            color: GlobalValues.defaultTextColor
            wrapMode: Text.Wrap
            text: "Reason: " + settingsDialog.status.message
        }

        Rectangle {
            width: parent.width
            height: GlobalValues.defaultSolidSeparatorThickness
            color: GlobalValues.defaultBorderColor
        }

        StyledText {
            width: parent.width
            styledFont: FontStyles.BodyLBold
            color: GlobalValues.defaultTextColor
            text: "Lock screen"
        }

        SettingsBitmapTextSwitcher {
            width: parent.width
            height: GlobalValues.defaultListItemHeight
            title: "Reading card on lock screen"
            switch_value: stats.lockScreenCardEnabled
            onAction: stats.setLockScreenCardEnabled(!stats.lockScreenCardEnabled)
        }

        StyledText {
            width: parent.width
            styledFont: FontStyles.BodyS
            color: GlobalValues.defaultDisabledTextColor
            wrapMode: Text.Wrap
            text: "Shows your current book, reading time, and time left on the lock screen. Turning it off restores the default lock screen."
        }

        StyledText {
            visible: stats.lockScreenError !== ""
            width: parent.width
            styledFont: FontStyles.BodyS
            color: GlobalValues.defaultTextColor
            wrapMode: Text.Wrap
            text: stats.lockScreenError
        }

        Rectangle {
            width: parent.width
            height: GlobalValues.defaultSolidSeparatorThickness
            color: GlobalValues.defaultBorderColor
        }

        StyledText {
            width: parent.width
            styledFont: FontStyles.BodyLBold
            color: GlobalValues.defaultTextColor
            text: "Updates"
        }

        SettingsBitmapTextSwitcher {
            width: parent.width
            height: GlobalValues.defaultListItemHeight
            title: "Check for updates automatically"
            switch_value: stats.automaticUpdates
            onAction: stats.setAutomaticUpdates(!stats.automaticUpdates)
        }

        StyledText {
            width: parent.width
            styledFont: FontStyles.BodyS
            color: GlobalValues.defaultDisabledTextColor
            wrapMode: Text.Wrap
            text: "Checks on launch over known Wi-Fi whether a new version is available on GitHub."
        }

        StyledText {
            width: parent.width
            styledFont: FontStyles.BodyS
            color: GlobalValues.defaultDisabledTextColor
            text: "Installed: "
                  + (stats.currentVersion === "" ? "–" : stats.currentVersion)
        }

        StyledText {
            width: parent.width
            styledFont: FontStyles.BodyS
            color: stats.updateState === "error"
                   ? GlobalValues.defaultTextColor
                   : GlobalValues.defaultDisabledTextColor
            wrapMode: Text.Wrap
            text: settingsDialog.updateStatusText()
        }

        Rectangle {
            property bool busy: stats.updateBusy
                                || stats.updateState === "checking"
            width: parent.width
            height: Global.dp(48)
            color: GlobalValues.defaultBackgroundColor
            border.width: GlobalValues.dialogBorderWidth
            border.color: busy ? GlobalValues.defaultDisabledTextColor
                               : GlobalValues.defaultTextColor

            StyledText {
                anchors.centerIn: parent
                styledFont: FontStyles.BodyLBold
                color: parent.busy ? GlobalValues.defaultDisabledTextColor
                                   : GlobalValues.defaultTextColor
                text: "Check now"
            }

            MouseArea {
                anchors.fill: parent
                enabled: !parent.busy
                onClicked: stats.checkForUpdates()
            }
        }
    }

    // Day dialog: covers side by side, only the reading time per book below;
    // total time is in the title row.
    PanelDialog {
        id: dayDialog

        property int year: 0
        property int month: 0
        property int day: 0
        property var entry: ({ secs: 0, books: [] })

        Flow {
            width: parent.width
            spacing: Global.dp(16)

            Repeater {
                model: dayDialog.entry.books || []

                Column {
                    required property var modelData
                    spacing: Global.dp(6)

                    Item {
                        width: Global.dp(100)
                        height: Global.dp(150)

                        Image {
                            id: dayDlgCover
                            readonly property string coverUrl: modelData.coverUrl || ""
                            anchors.fill: parent
                            source: coverUrl !== ""
                                    ? (stats.inverted
                                       ? "image://inverted-cover/" + encodeURIComponent(coverUrl)
                                       : coverUrl)
                                    : ""
                            visible: coverUrl !== "" && status === Image.Ready
                            sourceSize: Qt.size(Math.ceil(width), Math.ceil(height))
                            fillMode: Image.PreserveAspectFit
                        }

                        Rectangle {
                            visible: !dayDlgCover.visible
                            anchors.fill: parent
                            color: "transparent"
                            border.width: 1
                            border.color: GlobalValues.defaultBorderColor

                            StyledText {
                                anchors.centerIn: parent
                                styledFont: FontStyles.Heading3
                                color: GlobalValues.defaultDisabledTextColor
                                text: (modelData.title || "?").charAt(0)
                            }
                        }
                    }

                    StyledText {
                        anchors.horizontalCenter: parent.horizontalCenter
                        styledFont: FontStyles.BodyS
                        color: GlobalValues.defaultTextColor
                        text: Tr.fmtHM(modelData.secs)
                    }
                }
            }
        }
    }

    // Completed-book detail: cover, title, author, calendar days spent from
    // start to finish, total reading time, and qualifying session count.
    PanelDialog {
        id: completedBookDialog

        property var book: ({})

        Row {
            width: parent.width
            spacing: Global.dp(20)

            Item {
                width: Global.dp(110)
                height: Global.dp(156)

                Image {
                    id: completedDetailCover
                    readonly property string coverUrl: completedBookDialog.book.coverUrl || ""
                    anchors.fill: parent
                    source: coverUrl !== ""
                            ? (stats.inverted
                               ? "image://inverted-cover/" + encodeURIComponent(coverUrl)
                               : coverUrl)
                            : ""
                    visible: coverUrl !== "" && status === Image.Ready
                    sourceSize: Qt.size(Math.ceil(width), Math.ceil(height))
                    fillMode: Image.PreserveAspectFit
                }

                Rectangle {
                    visible: !completedDetailCover.visible
                    anchors.fill: parent
                    color: "transparent"
                    border.width: Global.dp(1)
                    border.color: GlobalValues.defaultBorderColor

                    StyledText {
                        anchors.centerIn: parent
                        styledFont: FontStyles.Heading2
                        color: GlobalValues.defaultDisabledTextColor
                        text: (completedBookDialog.book.title || "?").charAt(0)
                    }
                }
            }

            Column {
                width: parent.width - Global.dp(110) - Global.dp(20)
                spacing: Global.dp(8)

                StyledText {
                    width: parent.width
                    styledFont: FontStyles.Heading4
                    color: GlobalValues.defaultTextColor
                    wrapMode: Text.Wrap
                    text: completedBookDialog.book.title || ""
                }

                StyledText {
                    visible: (completedBookDialog.book.author || "") !== ""
                    width: parent.width
                    styledFont: FontStyles.BodyS
                    color: GlobalValues.defaultDisabledTextColor
                    wrapMode: Text.Wrap
                    text: completedBookDialog.book.author || ""
                }

                StyledText {
                    width: parent.width
                    styledFont: FontStyles.BodyS
                    color: GlobalValues.defaultTextColor
                    text: "Days spent: "
                          + ((completedBookDialog.book.daysSpent || 0) > 0
                             ? completedBookDialog.book.daysSpent : "—")
                }

                StyledText {
                    width: parent.width
                    styledFont: FontStyles.BodyS
                    color: GlobalValues.defaultTextColor
                    text: "Time spent reading: "
                          + Tr.fmtHM(completedBookDialog.book.totalSecs || 0)
                }

                StyledText {
                    width: parent.width
                    styledFont: FontStyles.BodyS
                    color: GlobalValues.defaultTextColor
                    text: "Sessions spent reading: "
                          + (completedBookDialog.book.sessionCount || 0)
                }
            }
        }
    }
}
