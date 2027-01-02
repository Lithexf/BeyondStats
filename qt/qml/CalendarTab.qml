import QtQuick
import com.pocketbook.controls
import "."

Item {
    id: tab

    property int year: new Date().getFullYear()
    property int month: new Date().getMonth() + 1
    property var m: ({ ndays: 30, firstWeekday: 0, days: [] })
    property int thisYear: new Date().getFullYear()
    property int thisMonth: new Date().getMonth() + 1
    property int thisDay: new Date().getDate()
    readonly property bool canGoBack: year > 1970 || (year === 1970 && month > 1)
    readonly property bool canAdvance: year < thisYear
                                       || (year === thisYear
                                           && month < thisMonth)
    readonly property bool hasError: stats.lastError !== ""

    readonly property var monthNames: Tr.monthsFull

    signal daySelected(int year, int month, int day, string title, var entry)

    function refresh() {
        var now = new Date();
        var newYear = now.getFullYear();
        var newMonth = now.getMonth() + 1;
        var wasOnCurrent = (year === thisYear && month === thisMonth);
        thisYear = newYear;
        thisMonth = newMonth;
        thisDay = now.getDate();
        if (wasOnCurrent || year > thisYear
                || (year === thisYear && month > thisMonth)) {
            year = thisYear;
            month = thisMonth;
        }
        var data = stats.month(year, month);
        if (data && typeof data === "object" && (data.ndays || 0) > 0)
            m = data;
    }

    function shiftMonth(delta) {
        if (delta > 0 && !canAdvance)
            return;
        if (delta < 0 && !canGoBack)
            return;
        var mo = month + delta;
        var y = year;
        if (mo < 1) { mo = 12; y--; }
        if (mo > 12) { mo = 1; y++; }
        if (y < 1970)
            return;
        month = mo;
        year = y;
        refresh();
    }

    Component.onCompleted: if (visible) refresh()
    onVisibleChanged: if (visible) refresh()
    Component.onDestruction: dayRolloverTimer.stop()

    Connections {
        target: stats
        function onDataChanged() {
            if (tab.visible)
                tab.refresh();
        }
    }

    Timer {
        id: dayRolloverTimer
        interval: 60000
        repeat: true
        running: tab.visible && Qt.application.state === Qt.ApplicationActive
        onTriggered: {
            var now = new Date();
            if (now.getFullYear() !== tab.thisYear
                    || (now.getMonth() + 1) !== tab.thisMonth
                    || now.getDate() !== tab.thisDay) {
                tab.refresh();
            }
        }
    }

    readonly property int rows: Math.max(
        1, Math.ceil(((m.firstWeekday || 0) + (m.ndays || 0)) / 7))
    readonly property real sideMargin: GlobalValues.defaultViewSideMargin

    // Month row with large paging zones
    Item {
        id: monthRow

        anchors.top: parent.top
        anchors.left: parent.left
        anchors.right: parent.right
        height: GlobalValues.defaultListItemHeight

        StyledText {
            anchors.verticalCenter: parent.verticalCenter
            anchors.left: parent.left
            anchors.leftMargin: tab.sideMargin
            styledFont: FontStyles.Heading3
            color: GlobalValues.defaultTextColor
            opacity: tab.canGoBack ? 1.0 : 0.3
            text: "‹"
        }

        StyledText {
            anchors.centerIn: parent
            styledFont: FontStyles.Heading4
            color: GlobalValues.defaultTextColor
            text: tab.monthNames[tab.month - 1] + " " + tab.year
        }

        StyledText {
            anchors.verticalCenter: parent.verticalCenter
            anchors.right: parent.right
            anchors.rightMargin: tab.sideMargin
            styledFont: FontStyles.Heading3
            color: GlobalValues.defaultTextColor
            opacity: tab.canAdvance ? 1.0 : 0.3
            text: "›"
        }

        MouseArea {
            anchors.left: parent.left
            anchors.top: parent.top
            anchors.bottom: parent.bottom
            width: parent.width / 3
            enabled: tab.canGoBack
            onClicked: tab.shiftMonth(-1)
        }

        MouseArea {
            anchors.right: parent.right
            anchors.top: parent.top
            anchors.bottom: parent.bottom
            width: parent.width / 3
            enabled: tab.canAdvance
            onClicked: tab.shiftMonth(1)
        }
    }

    Column {
        visible: tab.hasError
        anchors.centerIn: parent
        width: parent.width - 2 * tab.sideMargin
        spacing: Global.dp(8)

        StyledText {
            width: parent.width
            horizontalAlignment: Text.AlignHCenter
            styledFont: FontStyles.Heading4
            color: GlobalValues.defaultTextColor
            wrapMode: Text.Wrap
            text: "Could not load statistics"
        }

        StyledText {
            width: parent.width
            horizontalAlignment: Text.AlignHCenter
            styledFont: FontStyles.BodyS
            color: GlobalValues.defaultDisabledTextColor
            wrapMode: Text.Wrap
            text: stats.lastError
        }
    }

    // Weekday headers
    Row {
        id: weekdayRow
        visible: !tab.hasError

        anchors.top: monthRow.bottom
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.leftMargin: tab.sideMargin
        anchors.rightMargin: tab.sideMargin
        height: Global.dp(30)

        Repeater {
            model: Tr.weekdaysShort

            Item {
                required property string modelData
                width: parent.width / 7
                height: parent.height

                StyledText {
                    anchors.centerIn: parent
                    styledFont: FontStyles.BodyS
                    color: GlobalValues.defaultDisabledTextColor
                    text: modelData
                }
            }
        }
    }

    function fmtHM(secs) { return Tr.fmtHM(secs); }

    function openDay(day, entry) {
        var dateLabel = monthNames[month - 1] + " " + day;
        daySelected(year, month, day, dateLabel + "  ·  " + fmtHM(entry.secs), entry);
    }

    // Grid: the cover of the most-read book per reading day
    Item {
        id: grid
        visible: !tab.hasError

        anchors.top: weekdayRow.bottom
        anchors.topMargin: Global.dp(6)
        anchors.bottom: parent.bottom
        anchors.bottomMargin: Global.dp(16)
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.leftMargin: tab.sideMargin
        anchors.rightMargin: tab.sideMargin

        readonly property real cw: width / 7
        readonly property real ch: height / tab.rows

        Repeater {
            model: tab.m.ndays

            Rectangle {
                id: cell

                required property int index

                readonly property int day: index + 1
                readonly property int cellIdx: tab.m.firstWeekday + index
                readonly property var entry: (tab.m.days || [])[index]
                                             || ({ secs: 0, books: [] })
                readonly property var topBook: (entry.books || [])[0] || null

                x: (cellIdx % 7) * grid.cw
                y: Math.floor(cellIdx / 7) * grid.ch
                width: grid.cw
                height: grid.ch
                color: "transparent"
                border.width: 1
                border.color: GlobalValues.defaultBorderColor

                StyledText {
                    anchors.top: parent.top
                    anchors.left: parent.left
                    anchors.margins: Global.dp(5)
                    styledFont: FontStyles.BodyS
                    color: GlobalValues.defaultTextColor
                    text: cell.day
                }

                // Cover: full cell height, out to the right edge; the left
                // keeps room for the day number.
                Item {
                    id: coverBox

                    visible: cell.topBook !== null
                    anchors.top: parent.top
                    anchors.bottom: parent.bottom
                    anchors.right: parent.right
                    anchors.margins: Global.dp(3)
                    anchors.leftMargin: 0
                    width: Math.max(0, grid.cw - Global.dp(30))

                    Image {
                        id: coverImg
                        readonly property string coverUrl:
                            cell.topBook ? (cell.topBook.coverUrl || "") : ""
                        anchors.fill: parent
                        source: coverUrl !== ""
                                ? (stats.inverted
                                   ? "image://inverted-cover/" + encodeURIComponent(coverUrl)
                                   : coverUrl)
                                : ""
                        visible: coverUrl !== "" && status === Image.Ready
                        sourceSize: Qt.size(Math.max(1, Math.ceil(width)),
                                            Math.max(1, Math.ceil(height)))
                        fillMode: Image.PreserveAspectFit
                        horizontalAlignment: Image.AlignRight
                    }

                    Rectangle {
                        visible: !coverImg.visible
                        anchors.fill: parent
                        color: "transparent"
                        border.width: 1
                        border.color: GlobalValues.defaultBorderColor

                        StyledText {
                            anchors.centerIn: parent
                            styledFont: FontStyles.BodyLBold
                            color: GlobalValues.defaultDisabledTextColor
                            text: cell.topBook
                                  ? (cell.topBook.title || "?").charAt(0) : ""
                        }
                    }

                    // "+n" when several books on that day
                    Rectangle {
                        visible: (cell.entry.books || []).length > 1
                        anchors.right: parent.right
                        anchors.bottom: parent.bottom
                        anchors.margins: -Global.dp(4)
                        width: Global.dp(26)
                        height: Global.dp(26)
                        radius: width / 2
                        color: GlobalValues.defaultTextColor

                        StyledText {
                            anchors.centerIn: parent
                            styledFont: FontStyles.BodyXS
                            color: GlobalValues.defaultBackgroundColor
                            text: "+" + ((cell.entry.books || []).length - 1)
                        }
                    }
                }

                MouseArea {
                    anchors.fill: parent
                    enabled: (cell.entry.books || []).length > 0
                    onClicked: tab.openDay(cell.day, cell.entry)
                }
            }
        }
    }
}
