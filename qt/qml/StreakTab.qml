import QtQuick
import com.pocketbook.controls
import "."

Item {
    id: tab

    property var yr: ({
        heat: [], startWeekday: 0, ndays: 365, daysRead: 0,
        currentStreak: 0, bestStreak: 0, bestStreakStart: "",
        monthDaysRead: 0, monthSecs: 0, monthHours: 0,
        yearSecs: 0, yearHours: 0, booksFinished: 0,
        longestStreak: 0, longestStreakStart: ""
    })
    property var cardYr: yr
    property int yearNum: new Date().getFullYear()
    property int monthNum: new Date().getMonth() + 1
    property int dayNum: new Date().getDate()
    property int viewYear: new Date().getFullYear()
    property int viewMonth: new Date().getMonth() + 1
    property int hoveredDay: -1
    property int selectedDay: -1
    readonly property int activeDay: hoveredDay >= 0 ? hoveredDay : selectedDay
    readonly property bool canGoBack: viewYear > 1970 || (viewYear === 1970 && viewMonth > 1)
    readonly property bool canAdvance: viewYear < yearNum
                                       || (viewYear === yearNum && viewMonth < monthNum)
    readonly property bool hasError: stats.lastError !== ""
    readonly property real sideMargin: GlobalValues.defaultViewSideMargin
    readonly property var weekdayInitials: ["M", "T", "W", "T", "F", "S", "S"]

    function isLeapYear(y) {
        return (y % 4 === 0 && y % 100 !== 0) || (y % 400 === 0);
    }

    function daysInMonth(y, m) {
        var dim = [31, isLeapYear(y) ? 29 : 28,
                   31, 30, 31, 30, 31, 31, 30, 31, 30, 31];
        return dim[Math.max(0, Math.min(11, m - 1))];
    }

    function monthStartDoy(y, m) {
        var doy = 0;
        for (var i = 1; i < m; i++)
            doy += daysInMonth(y, i);
        return doy;
    }

    readonly property int monthDays: daysInMonth(viewYear, viewMonth)
    readonly property int monthDoy0: monthStartDoy(viewYear, viewMonth)
    readonly property int monthFirstWeekday: ((cardYr.startWeekday || 0) + monthDoy0) % 7
    readonly property int monthReadCount: {
        var heat = cardYr.heat || [];
        var cnt = 0;
        for (var i = 0; i < monthDays; i++) {
            if ((heat[monthDoy0 + i] || 0) > 0)
                cnt++;
        }
        return cnt;
    }

    function fmtHours(hours) {
        var v = Number(hours);
        if (!isFinite(v) || v <= 0)
            return "0";
        return v.toFixed(1);
    }

    function parseIsoDate(iso) {
        if (!iso || iso.length !== 10)
            return null;
        var y = parseInt(iso.substring(0, 4), 10);
        var m = parseInt(iso.substring(5, 7), 10);
        var d = parseInt(iso.substring(8, 10), 10);
        if (!isFinite(y) || !isFinite(m) || !isFinite(d) || m < 1 || m > 12)
            return null;
        return { year: y, month: m, day: d };
    }

    function tooltipText() {
        if (activeDay < 1 || activeDay > monthDays)
            return "";
        var st = (cardYr.heat || [])[monthDoy0 + activeDay - 1] || 0;
        var label = st === 2
            ? "Book finished"
            : st === 1
              ? "Read"
              : "Not read";
        return Tr.monthsShort[viewMonth - 1] + " " + activeDay + " · " + label;
    }

    function insightText() {
        var cur = Number(yr.currentStreak) || 0;
        var longest = Number(yr.longestStreak) || 0;
        if (longest <= 0)
            return "No reading streak yet — today is a good day to start one.";
        var p = parseIsoDate(yr.longestStreakStart || yr.bestStreakStart || "");
        var curPart = "Current streak: " + cur + (cur === 1 ? " day" : " days");
        if (!p)
            return curPart;
        var when = Tr.monthsShort[p.month - 1] + " " + p.day
                   + (p.year !== yearNum ? ", " + p.year : "");
        return curPart + " · Longest from " + when + " (" + longest
               + (longest === 1 ? " day)" : " days)");
    }

    function loadCardYear() {
        if (viewYear === yearNum) {
            cardYr = yr;
            return;
        }
        var data = stats.year(viewYear);
        if (data && typeof data === "object" && (data.ndays || 0) > 0)
            cardYr = data;
    }

    function shiftMonth(delta) {
        if (delta > 0 && !canAdvance)
            return;
        if (delta < 0 && !canGoBack)
            return;
        var mo = viewMonth + delta;
        var y = viewYear;
        if (mo < 1) { mo = 12; y--; }
        if (mo > 12) { mo = 1; y++; }
        if (y < 1970)
            return;
        viewMonth = mo;
        viewYear = y;
        hoveredDay = -1;
        selectedDay = -1;
        loadCardYear();
    }

    function refresh() {
        var now = new Date();
        var newYear = now.getFullYear();
        var newMonth = now.getMonth() + 1;
        var wasOnCurrent = (viewYear === yearNum && viewMonth === monthNum);
        yearNum = newYear;
        monthNum = newMonth;
        dayNum = now.getDate();
        if (wasOnCurrent || viewYear > yearNum
                || (viewYear === yearNum && viewMonth > monthNum)) {
            viewYear = yearNum;
            viewMonth = monthNum;
        }
        var data = stats.year(yearNum);
        if (data && typeof data === "object" && (data.ndays || 0) > 0)
            yr = data;
        loadCardYear();
        if (hoveredDay > monthDays)
            hoveredDay = -1;
        if (selectedDay > monthDays)
            selectedDay = -1;
    }

    Component.onCompleted: if (visible) refresh()
    onVisibleChanged: if (visible) refresh()
    Component.onDestruction: {
        dayRolloverTimer.stop();
        hoveredDay = -1;
        selectedDay = -1;
    }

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
            if (now.getFullYear() !== tab.yearNum
                    || (now.getMonth() + 1) !== tab.monthNum
                    || now.getDate() !== tab.dayNum)
                tab.refresh();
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

    // Top section: 6-metric responsive grid + streak summary
    Column {
        id: headBlock
        visible: !tab.hasError

        anchors.top: parent.top
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.leftMargin: tab.sideMargin
        anchors.rightMargin: tab.sideMargin
        spacing: Global.dp(14)

        Item { width: 1; height: Global.dp(6) }

        Grid {
            id: statsGrid

            width: parent.width
            columns: 3
            columnSpacing: Global.dp(10)
            rowSpacing: Global.dp(14)

            readonly property real cellWidth:
                (width - (columns - 1) * columnSpacing) / columns

            Repeater {
                model: [
                    {
                        v: tab.fmtHours(tab.yr.monthHours),
                        l: "Hours read this month"
                    },
                    {
                        v: String(Number(tab.yr.monthDaysRead) || 0),
                        l: "Days read this month"
                    },
                    {
                        v: tab.fmtHours(tab.yr.yearHours),
                        l: "Hours read this year"
                    },
                    {
                        v: String(Number(tab.yr.daysRead) || 0),
                        l: "Days read this year"
                    },
                    {
                        v: String(Number(tab.yr.longestStreak) || 0),
                        l: "Longest streak (days)"
                    },
                    {
                        v: String(Number(tab.yr.booksFinished) || 0),
                        l: "Books read this year"
                    }
                ]

                Column {
                    required property var modelData
                    width: statsGrid.cellWidth
                    spacing: Global.dp(3)

                    StyledText {
                        width: parent.width
                        styledFont: FontStyles.Heading2
                        color: GlobalValues.defaultTextColor
                        text: modelData.v
                        elide: Text.ElideRight
                    }

                    StyledText {
                        width: parent.width
                        styledFont: FontStyles.BodyS
                        color: GlobalValues.defaultDisabledTextColor
                        text: modelData.l
                        wrapMode: Text.Wrap
                    }
                }
            }
        }

        Rectangle {
            width: parent.width
            height: GlobalValues.defaultSolidSeparatorThickness
            color: GlobalValues.defaultBorderColor
        }

        StyledText {
            width: parent.width
            styledFont: FontStyles.BodyS
            color: GlobalValues.defaultTextColor
            text: tab.insightText()
            wrapMode: Text.Wrap
        }
    }

    // Legend pinned to the bottom edge
    Flow {
        id: legend
        visible: !tab.hasError

        anchors.bottom: parent.bottom
        anchors.bottomMargin: Global.dp(14)
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.leftMargin: tab.sideMargin
        anchors.rightMargin: tab.sideMargin
        spacing: Global.dp(16)

        Repeater {
            model: [
                { c: "#d8d8d8", dot: false, l: "not read" },
                { c: GlobalValues.defaultTextColor, dot: false, l: "read" },
                { c: GlobalValues.defaultTextColor, dot: true, l: "book finished" }
            ]

            Row {
                required property var modelData
                spacing: Global.dp(6)

                Rectangle {
                    anchors.verticalCenter: parent.verticalCenter
                    width: Global.dp(15)
                    height: Global.dp(15)
                    radius: Global.dp(3)
                    color: modelData.c

                    Rectangle {
                        visible: modelData.dot
                        anchors.centerIn: parent
                        width: Global.dp(5)
                        height: width
                        radius: width / 2
                        color: GlobalValues.defaultBackgroundColor
                    }
                }

                StyledText {
                    anchors.verticalCenter: parent.verticalCenter
                    styledFont: FontStyles.BodyS
                    color: GlobalValues.defaultDisabledTextColor
                    text: modelData.l
                }
            }
        }
    }

    // Bottom split workspace: left half holds the 1-month rounded heatmap card
    // with prev/next arrows; right half is intentionally open for future widgets.
    Item {
        id: bottomArea
        visible: !tab.hasError

        anchors.top: headBlock.bottom
        anchors.topMargin: Global.dp(16)
        anchors.bottom: legend.top
        anchors.bottomMargin: Global.dp(14)
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.leftMargin: tab.sideMargin
        anchors.rightMargin: tab.sideMargin

        Rectangle {
            id: heatmapCard

            readonly property real pad: Global.dp(12)
            readonly property real arrowW: Global.dp(28)
            readonly property real arrowGap: Global.dp(4)
            readonly property real headerH: Global.dp(26)
            readonly property real wdH: Global.dp(18)
            readonly property real footerH: Global.dp(22)
            readonly property real maxGridW: Math.max(
                Global.dp(40), width - pad * 2 - arrowW * 2 - arrowGap * 2)
            readonly property real maxGridH: Math.max(
                Global.dp(40),
                bottomArea.height - pad * 2 - headerH - wdH - footerH - Global.dp(16))
            readonly property real cellFromW: maxGridW / (7 + 6 * 0.18)
            readonly property real cellFromH: maxGridH / (6 + 5 * 0.18)
            readonly property real cell: Math.max(
                Global.dp(6), Math.min(cellFromW, cellFromH, Global.dp(24)))
            readonly property real gap: Math.max(1, cell * 0.18)
            readonly property real gridW: 7 * cell + 6 * gap
            readonly property real gridH: 6 * cell + 5 * gap

            anchors.left: parent.left
            anchors.bottom: parent.bottom
            width: Math.floor((parent.width - Global.dp(16)) / 2)
            height: Math.min(parent.height,
                             pad * 2 + headerH + Global.dp(6)
                             + wdH + Global.dp(4) + gridH + Global.dp(8) + footerH)
            radius: Global.dp(12)
            color: GlobalValues.defaultBackgroundColor
            border.width: Math.max(1, Global.dp(2))
            border.color: GlobalValues.defaultTextColor

            // Month & year title
            StyledText {
                id: cardHeader
                anchors.top: parent.top
                anchors.topMargin: heatmapCard.pad
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.leftMargin: heatmapCard.pad
                anchors.rightMargin: heatmapCard.pad
                height: heatmapCard.headerH
                horizontalAlignment: Text.AlignHCenter
                verticalAlignment: Text.AlignVCenter
                styledFont: FontStyles.BodyLBold
                color: GlobalValues.defaultTextColor
                elide: Text.ElideRight
                text: Tr.monthsFull[tab.viewMonth - 1] + " " + tab.viewYear
            }

            // Middle body: left arrow | 1-month grid | right arrow
            Item {
                id: cardMiddle
                anchors.top: cardHeader.bottom
                anchors.topMargin: Global.dp(6)
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.leftMargin: heatmapCard.pad
                anchors.rightMargin: heatmapCard.pad
                height: heatmapCard.wdH + Global.dp(4) + heatmapCard.gridH

                // Previous month arrow
                Item {
                    id: prevBtn
                    anchors.left: parent.left
                    anchors.top: parent.top
                    anchors.bottom: parent.bottom
                    width: heatmapCard.arrowW

                    StyledText {
                        anchors.centerIn: parent
                        styledFont: FontStyles.Heading3
                        color: GlobalValues.defaultTextColor
                        opacity: tab.canGoBack ? 1.0 : 0.3
                        text: "‹"
                    }

                    MouseArea {
                        anchors.fill: parent
                        enabled: tab.canGoBack
                        onClicked: tab.shiftMonth(-1)
                    }
                }

                // Next month arrow
                Item {
                    id: nextBtn
                    anchors.right: parent.right
                    anchors.top: parent.top
                    anchors.bottom: parent.bottom
                    width: heatmapCard.arrowW

                    StyledText {
                        anchors.centerIn: parent
                        styledFont: FontStyles.Heading3
                        color: GlobalValues.defaultTextColor
                        opacity: tab.canAdvance ? 1.0 : 0.3
                        text: "›"
                    }

                    MouseArea {
                        anchors.fill: parent
                        enabled: tab.canAdvance
                        onClicked: tab.shiftMonth(1)
                    }
                }

                // Centered 7-column single-month heatmap
                Item {
                    id: monthGridContainer
                    anchors.horizontalCenter: parent.horizontalCenter
                    anchors.top: parent.top
                    width: heatmapCard.gridW
                    height: parent.height

                    // Weekday initials (M T W T F S S)
                    Row {
                        id: weekdayLabels
                        anchors.top: parent.top
                        anchors.left: parent.left
                        spacing: heatmapCard.gap

                        Repeater {
                            model: tab.weekdayInitials

                            StyledText {
                                required property string modelData
                                width: heatmapCard.cell
                                height: heatmapCard.wdH
                                horizontalAlignment: Text.AlignHCenter
                                verticalAlignment: Text.AlignVCenter
                                styledFont: FontStyles.BodyXS
                                color: GlobalValues.defaultDisabledTextColor
                                text: modelData
                            }
                        }
                    }

                    // Month day squares (always 6-row height so card never jumps)
                    Item {
                        anchors.top: weekdayLabels.bottom
                        anchors.topMargin: Global.dp(4)
                        anchors.left: parent.left
                        width: heatmapCard.gridW
                        height: heatmapCard.gridH

                        Repeater {
                            model: tab.monthDays

                            Rectangle {
                                required property int index

                                readonly property int dayNum_: index + 1
                                readonly property int slot: tab.monthFirstWeekday + index
                                readonly property int col: slot % 7
                                readonly property int row: Math.floor(slot / 7)
                                readonly property int state_:
                                    (tab.cardYr.heat || [])[tab.monthDoy0 + index] || 0
                                readonly property bool selected: tab.activeDay === dayNum_

                                x: col * (heatmapCard.cell + heatmapCard.gap)
                                y: row * (heatmapCard.cell + heatmapCard.gap)
                                width: heatmapCard.cell
                                height: heatmapCard.cell
                                radius: Math.max(1, heatmapCard.cell * 0.15)
                                color: state_ > 0 ? GlobalValues.defaultTextColor : "#d8d8d8"
                                border.width: selected ? Math.max(1, Global.dp(2)) : 0
                                border.color: state_ > 0
                                              ? GlobalValues.defaultDisabledTextColor
                                              : GlobalValues.defaultTextColor

                                Rectangle {
                                    visible: parent.state_ === 2
                                    anchors.centerIn: parent
                                    width: Math.max(4, heatmapCard.cell * 0.3)
                                    height: width
                                    radius: width / 2
                                    color: GlobalValues.defaultBackgroundColor
                                }

                                HoverHandler {
                                    onHoveredChanged: {
                                        if (hovered)
                                            tab.hoveredDay = dayNum_;
                                        else if (tab.hoveredDay === dayNum_)
                                            tab.hoveredDay = -1;
                                    }
                                }

                                MouseArea {
                                    anchors.fill: parent
                                    onClicked: {
                                        tab.selectedDay =
                                            tab.selectedDay === dayNum_ ? -1 : dayNum_;
                                    }
                                }
                            }
                        }
                    }
                }
            }

            // Card footer: day tooltip when tapped, or monthly reading-day summary
            StyledText {
                anchors.bottom: parent.bottom
                anchors.bottomMargin: heatmapCard.pad
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.leftMargin: heatmapCard.pad
                anchors.rightMargin: heatmapCard.pad
                height: heatmapCard.footerH
                horizontalAlignment: Text.AlignHCenter
                verticalAlignment: Text.AlignVCenter
                styledFont: FontStyles.BodyXS
                color: tab.activeDay > 0
                       ? GlobalValues.defaultTextColor
                       : GlobalValues.defaultDisabledTextColor
                elide: Text.ElideRight
                text: {
                    if (tab.activeDay > 0)
                        return tab.tooltipText();
                    var cnt = tab.monthReadCount;
                    return cnt + (cnt === 1 ? " reading day" : " reading days");
                }
            }
        }
    }
}
