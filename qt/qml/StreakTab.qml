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
    property var graphData: ({
        days: [], count: 0, activeDays: 0, totalSecs: 0, maxSecs: 0,
        canRetreat: false, canAdvance: false,
        startDate: "", endDate: "", prevEndDate: "", nextEndDate: ""
    })
    property string graphEndDate: ""
    property int yearNum: new Date().getFullYear()
    property int monthNum: new Date().getMonth() + 1
    property int dayNum: new Date().getDate()
    property int viewYear: new Date().getFullYear()
    property int viewMonth: new Date().getMonth() + 1
    property int hoveredDay: -1
    property int selectedDay: -1
    readonly property int activeDay: hoveredDay >= 0 ? hoveredDay : selectedDay
    property int hoveredBar: -1
    property int selectedBar: -1
    readonly property int activeBar: hoveredBar >= 0 ? hoveredBar : selectedBar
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

    function niceCeilingMin(maxSecs) {
        var s = Number(maxSecs) || 0;
        if (s <= 0)
            return 60;
        var m = Math.ceil(s / 60.0);
        var steps = [10, 20, 30, 60, 90, 120, 180, 240, 360, 480, 720];
        for (var i = 0; i < steps.length; i++) {
            if (m <= steps[i])
                return steps[i];
        }
        return Math.min(1440, Math.ceil(m / 120.0) * 120);
    }

    function fmtTickMin(mins) {
        if (mins <= 0)
            return "0";
        if (mins < 60)
            return Math.round(mins) + "m";
        if (mins % 60 === 0)
            return (mins / 60) + "h";
        var h = mins / 60.0;
        return h.toFixed(1) + "h";
    }

    function fmtCompactDur(secs) {
        var s = Number(secs) || 0;
        if (s <= 0)
            return "0m";
        if (s < 60)
            return "<1m";
        var h = Math.floor(s / 3600);
        var m = Math.floor((s % 3600) / 60);
        if (h > 0)
            return h + "h " + (m < 10 ? "0" : "") + m + "m";
        return m + "m";
    }

    function graphHeaderTitle(compact) {
        var days = graphData.days || [];
        if (days.length === 0)
            return "Last 7 days";
        var first = days[0];
        var last = days[days.length - 1];
        var m1 = Tr.monthsShort[(first.month || 1) - 1];
        var m2 = Tr.monthsShort[(last.month || 1) - 1];
        var sep = compact ? "–" : " – ";
        if (first.year === last.year && first.month === last.month) {
            var base = m1 + " " + first.day + sep + last.day;
            if (last.year !== yearNum)
                return compact
                    ? (base + " '" + String(last.year % 100).padStart(2, "0"))
                    : (base + ", " + last.year);
            return base;
        }
        var span = m1 + " " + first.day + sep + m2 + " " + last.day;
        if (last.year !== yearNum)
            return span + " '" + String(last.year % 100).padStart(2, "0");
        return span;
    }

    function graphFooterText() {
        var days = graphData.days || [];
        if (activeBar >= 0 && activeBar < days.length) {
            var pt = days[activeBar];
            var lbl = Tr.monthsShort[(pt.month || 1) - 1] + " " + pt.day;
            var secs = Number(pt.secs) || 0;
            if (secs > 0 && secs < 60)
                return lbl + " · <1 min";
            return lbl + " · " + Tr.fmtHM(secs);
        }
        var total = Number(graphData.totalSecs) || 0;
        if (total <= 0)
            return "0 min total";
        if (total < 60)
            return "<1 min total";
        var cnt = Math.max(1, Number(graphData.count) || 7);
        var avg = total / cnt;
        return "Total " + fmtCompactDur(total) + " · avg " + fmtCompactDur(avg);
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

    function loadGraphSeries() {
        var data = stats.dailySeries(graphEndDate, 7);
        if (data && typeof data === "object" && (data.count || 0) > 0)
            graphData = data;
        if (hoveredBar >= (graphData.count || 0))
            hoveredBar = -1;
        if (selectedBar >= (graphData.count || 0))
            selectedBar = -1;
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

    function shiftGraph(delta) {
        if (delta < 0) {
            if (!graphData.canRetreat || !graphData.prevEndDate)
                return;
            graphEndDate = graphData.prevEndDate;
        } else {
            if (!graphData.canAdvance)
                return;
            graphEndDate = graphData.nextEndDate || "";
        }
        hoveredBar = -1;
        selectedBar = -1;
        loadGraphSeries();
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
        loadGraphSeries();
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
        hoveredBar = -1;
        selectedBar = -1;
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
                    || now.getDate() !== tab.dayNum) {
                tab.selectedDay = -1;
                tab.selectedBar = -1;
                tab.refresh();
            }
        }
    }

    // Background tap clears active day/bar selections cleanly.
    MouseArea {
        anchors.fill: parent
        visible: !tab.hasError && (tab.selectedDay > 0 || tab.selectedBar >= 0)
        onClicked: {
            tab.selectedDay = -1;
            tab.selectedBar = -1;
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

    // Top section: responsive 6-metric grid (3x2 portrait, 6x1 landscape) + streak summary
    Column {
        id: headBlock
        visible: !tab.hasError

        anchors.top: parent.top
        anchors.topMargin: Global.dp(12)
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.leftMargin: tab.sideMargin
        anchors.rightMargin: tab.sideMargin
        spacing: Global.dp(12)

        Grid {
            id: statsGrid

            width: parent.width
            columns: width >= Global.dp(650) ? 6 : 3
            columnSpacing: Global.dp(10)
            rowSpacing: Global.dp(12)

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

    // Compact legend pinned cleanly to the bottom edge
    Flow {
        id: legend
        visible: !tab.hasError

        anchors.bottom: parent.bottom
        anchors.bottomMargin: Global.dp(14)
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.leftMargin: tab.sideMargin
        anchors.rightMargin: tab.sideMargin
        spacing: Global.dp(12)

        Repeater {
            model: [
                { c: "#d8d8d8", dot: false, l: "not read" },
                { c: GlobalValues.defaultTextColor, dot: false, l: "read" },
                { c: GlobalValues.defaultTextColor, dot: true, l: "book finished" }
            ]

            Row {
                required property var modelData
                spacing: Global.dp(5)

                Rectangle {
                    anchors.verticalCenter: parent.verticalCenter
                    width: Global.dp(12)
                    height: Global.dp(12)
                    radius: Global.dp(3)
                    color: modelData.c

                    Rectangle {
                        visible: modelData.dot
                        anchors.centerIn: parent
                        width: Global.dp(4)
                        height: width
                        radius: width / 2
                        color: GlobalValues.defaultBackgroundColor
                    }
                }

                StyledText {
                    anchors.verticalCenter: parent.verticalCenter
                    styledFont: FontStyles.BodyXS
                    color: GlobalValues.defaultDisabledTextColor
                    text: modelData.l
                }
            }
        }
    }

    // Full-height equal dual-card workspace: Left = 1-Month Heatmap, Right = Daily Stats Graph
    Item {
        id: bottomArea
        visible: !tab.hasError

        anchors.top: headBlock.bottom
        anchors.topMargin: Global.dp(14)
        anchors.bottom: legend.top
        anchors.bottomMargin: Global.dp(12)
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.leftMargin: tab.sideMargin
        anchors.rightMargin: tab.sideMargin

        readonly property real cardGap: Global.dp(16)
        readonly property real cardW: Math.max(Global.dp(120), Math.floor((width - cardGap) / 2))
        readonly property real cardPad: Global.dp(12)
        readonly property real cardHeaderH: Global.dp(26)
        readonly property real cardFooterH: Global.dp(22)
        readonly property real arrowVisualW: Global.dp(28)
        readonly property real arrowHitSize: Global.dp(40)

        // ==================== LEFT CARD: 1-MONTH HEATMAP ====================
        Rectangle {
            id: heatmapCard

            readonly property real pad: bottomArea.cardPad
            readonly property real innerW: Math.max(Global.dp(40), width - pad * 2)
            readonly property real bodyTop: pad + bottomArea.cardHeaderH + Global.dp(8)
            readonly property real bodyBottom: height - pad - bottomArea.cardFooterH - Global.dp(8)
            readonly property real bodyH: Math.max(Global.dp(40), bodyBottom - bodyTop)
            readonly property real wdH: Global.dp(18)
            readonly property real wdGap: Global.dp(4)
            readonly property real maxGridH: Math.max(Global.dp(40), bodyH - wdH - wdGap)
            readonly property real cell: Math.max(
                Global.dp(6),
                Math.min(innerW / (7 + 6 * 0.18), maxGridH / (6 + 5 * 0.18), Global.dp(32)))
            readonly property real gap: Math.max(1, cell * 0.18)
            readonly property real gridW: 7 * cell + 6 * gap
            readonly property real gridH: 6 * cell + 5 * gap
            readonly property real contentBlockH: wdH + wdGap + gridH

            x: 0
            anchors.top: parent.top
            anchors.bottom: parent.bottom
            width: bottomArea.cardW
            radius: Global.dp(12)
            color: GlobalValues.defaultBackgroundColor
            border.width: Math.max(1, Global.dp(2))
            border.color: GlobalValues.defaultTextColor

            // Unified header: [ ‹  Month Year  › ]
            StyledText {
                anchors.top: parent.top
                anchors.topMargin: heatmapCard.pad
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.leftMargin: heatmapCard.pad + bottomArea.arrowVisualW
                anchors.rightMargin: heatmapCard.pad + bottomArea.arrowVisualW
                height: bottomArea.cardHeaderH
                horizontalAlignment: Text.AlignHCenter
                verticalAlignment: Text.AlignVCenter
                styledFont: FontStyles.BodyLBold
                color: GlobalValues.defaultTextColor
                elide: Text.ElideRight
                text: (heatmapCard.width < Global.dp(240)
                       ? Tr.monthsShort[tab.viewMonth - 1]
                       : Tr.monthsFull[tab.viewMonth - 1])
                      + " " + tab.viewYear
            }

            // Left corner prev-month arrow with generous 40x40 dp hitbox
            Item {
                anchors.left: parent.left
                anchors.top: parent.top
                width: bottomArea.arrowHitSize
                height: bottomArea.arrowHitSize

                StyledText {
                    x: heatmapCard.pad
                    y: heatmapCard.pad
                    width: bottomArea.arrowVisualW
                    height: bottomArea.cardHeaderH
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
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

            // Right corner next-month arrow with generous 40x40 dp hitbox
            Item {
                anchors.right: parent.right
                anchors.top: parent.top
                width: bottomArea.arrowHitSize
                height: bottomArea.arrowHitSize

                StyledText {
                    x: parent.width - heatmapCard.pad - bottomArea.arrowVisualW
                    y: heatmapCard.pad
                    width: bottomArea.arrowVisualW
                    height: bottomArea.cardHeaderH
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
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

            // Vertically centered 7-column single-month heatmap body
            Item {
                anchors.horizontalCenter: parent.horizontalCenter
                y: heatmapCard.bodyTop
                   + Math.max(0, (heatmapCard.bodyH - heatmapCard.contentBlockH) / 2)
                width: heatmapCard.gridW
                height: heatmapCard.contentBlockH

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

                Item {
                    anchors.top: weekdayLabels.bottom
                    anchors.topMargin: heatmapCard.wdGap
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

            // Card footer: tapped day tooltip or monthly reading-day summary
            StyledText {
                anchors.bottom: parent.bottom
                anchors.bottomMargin: heatmapCard.pad
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.leftMargin: heatmapCard.pad
                anchors.rightMargin: heatmapCard.pad
                height: bottomArea.cardFooterH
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

        // ==================== RIGHT CARD: DAILY STATS GRAPH ====================
        Rectangle {
            id: graphCard

            readonly property real pad: bottomArea.cardPad
            readonly property real innerW: Math.max(Global.dp(40), width - pad * 2)
            readonly property real yAxisW: Global.dp(34)
            readonly property real yAxisGap: Global.dp(6)
            readonly property real xLabelH: Global.dp(18)
            readonly property real xLabelGap: Global.dp(4)
            readonly property real footerGap: Global.dp(6)
            readonly property real plotX: pad + yAxisW + yAxisGap
            readonly property real plotW: Math.max(Global.dp(40), innerW - yAxisW - yAxisGap)
            readonly property real plotTop: pad + bottomArea.cardHeaderH + Global.dp(18)
            readonly property real plotBottom: Math.max(
                plotTop + Global.dp(40),
                height - pad - bottomArea.cardFooterH - footerGap - xLabelH - xLabelGap)
            readonly property real plotH: Math.max(Global.dp(40), plotBottom - plotTop)
            readonly property int barCount: Math.max(1, (tab.graphData.days || []).length)
            readonly property real slotW: plotW / barCount
            readonly property real barW: Math.max(
                Global.dp(10), Math.min(Math.floor(slotW * 0.56), Global.dp(24)))
            readonly property int yMaxMin: tab.niceCeilingMin(tab.graphData.maxSecs)
            readonly property real yMaxSecs: yMaxMin * 60.0
            readonly property bool isEmptyWindow: (Number(tab.graphData.totalSecs) || 0) <= 0

            x: bottomArea.width - bottomArea.cardW
            anchors.top: parent.top
            anchors.bottom: parent.bottom
            width: bottomArea.cardW
            radius: Global.dp(12)
            color: GlobalValues.defaultBackgroundColor
            border.width: Math.max(1, Global.dp(2))
            border.color: GlobalValues.defaultTextColor

            // Unified header: [ ‹  Dec 24 – 30  › ]
            StyledText {
                anchors.top: parent.top
                anchors.topMargin: graphCard.pad
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.leftMargin: graphCard.pad + bottomArea.arrowVisualW
                anchors.rightMargin: graphCard.pad + bottomArea.arrowVisualW
                height: bottomArea.cardHeaderH
                horizontalAlignment: Text.AlignHCenter
                verticalAlignment: Text.AlignVCenter
                styledFont: FontStyles.BodyLBold
                color: GlobalValues.defaultTextColor
                elide: Text.ElideRight
                text: tab.graphHeaderTitle(graphCard.width < Global.dp(240))
            }

            // Left corner prev-window arrow
            Item {
                anchors.left: parent.left
                anchors.top: parent.top
                width: bottomArea.arrowHitSize
                height: bottomArea.arrowHitSize

                StyledText {
                    x: graphCard.pad
                    y: graphCard.pad
                    width: bottomArea.arrowVisualW
                    height: bottomArea.cardHeaderH
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                    styledFont: FontStyles.Heading3
                    color: GlobalValues.defaultTextColor
                    opacity: tab.graphData.canRetreat ? 1.0 : 0.3
                    text: "‹"
                }

                MouseArea {
                    anchors.fill: parent
                    enabled: tab.graphData.canRetreat === true
                    onClicked: tab.shiftGraph(-1)
                }
            }

            // Right corner next-window arrow
            Item {
                anchors.right: parent.right
                anchors.top: parent.top
                width: bottomArea.arrowHitSize
                height: bottomArea.arrowHitSize

                StyledText {
                    x: parent.width - graphCard.pad - bottomArea.arrowVisualW
                    y: graphCard.pad
                    width: bottomArea.arrowVisualW
                    height: bottomArea.cardHeaderH
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                    styledFont: FontStyles.Heading3
                    color: GlobalValues.defaultTextColor
                    opacity: tab.graphData.canAdvance ? 1.0 : 0.3
                    text: "›"
                }

                MouseArea {
                    anchors.fill: parent
                    enabled: tab.graphData.canAdvance === true
                    onClicked: tab.shiftGraph(1)
                }
            }

            // Y-axis ticks (yMax, yMax/2, 0) + horizontal guide lines
            Repeater {
                model: [
                    { frac: 1.0, label: tab.fmtTickMin(graphCard.yMaxMin), base: false },
                    { frac: 0.5, label: tab.fmtTickMin(graphCard.yMaxMin / 2), base: false },
                    { frac: 0.0, label: "0", base: true }
                ]

                Item {
                    required property var modelData
                    readonly property real lineY:
                        graphCard.plotBottom - modelData.frac * graphCard.plotH

                    StyledText {
                        x: graphCard.pad
                        y: parent.lineY - Global.dp(9)
                        width: graphCard.yAxisW
                        height: Global.dp(18)
                        horizontalAlignment: Text.AlignRight
                        verticalAlignment: Text.AlignVCenter
                        styledFont: FontStyles.BodyXS
                        color: GlobalValues.defaultDisabledTextColor
                        text: modelData.label
                    }

                    Rectangle {
                        x: graphCard.plotX
                        y: Math.round(parent.lineY)
                        width: graphCard.plotW
                        height: modelData.base ? Math.max(1, Math.round(Global.dp(1))) : 1
                        color: modelData.base
                               ? GlobalValues.defaultDisabledTextColor
                               : "#d8d8d8"
                    }
                }
            }

            // 7 vertical bars + X-axis short day labels + full-column tap zones
            Repeater {
                model: tab.graphData.days || []

                Item {
                    required property var modelData
                    required property int index

                    readonly property real secs: Number(modelData.secs) || 0
                    readonly property bool hasSelection: tab.activeBar >= 0
                    readonly property bool selected: tab.activeBar === index
                    readonly property real rawH: secs > 0
                        ? (secs / graphCard.yMaxSecs) * graphCard.plotH : 0
                    readonly property real barH: secs > 0
                        ? Math.min(graphCard.plotH, Math.max(Math.max(3, Global.dp(3)), rawH))
                        : 0
                    readonly property real barRadius: Math.min(
                        Global.dp(3), graphCard.barW / 3, barH / 2)
                    readonly property color barColor:
                        (!hasSelection || selected)
                        ? GlobalValues.defaultTextColor
                        : GlobalValues.defaultDisabledTextColor

                    x: graphCard.plotX + index * graphCard.slotW
                    y: graphCard.plotTop - Global.dp(4)
                    width: graphCard.slotW
                    height: graphCard.plotH + Global.dp(4)
                            + graphCard.xLabelGap + graphCard.xLabelH

                    // Top-rounded, flat-bottom solid vertical bar (Qt 6.4+ safe)
                    Item {
                        visible: parent.barH > 0
                        x: Math.round((parent.width - graphCard.barW) / 2)
                        y: (graphCard.plotBottom - parent.y) - parent.barH
                        width: graphCard.barW
                        height: parent.barH
                        clip: true

                        Rectangle {
                            width: parent.width
                            height: parent.height + parent.parent.barRadius
                            radius: parent.parent.barRadius
                            color: parent.parent.barColor
                        }
                    }

                    // Selected slot baseline focus tick (visible even on 0-min days)
                    Rectangle {
                        visible: parent.selected
                        x: Math.round((parent.width - graphCard.barW) / 2)
                        y: graphCard.plotBottom - parent.y
                        width: graphCard.barW
                        height: Math.max(2, Global.dp(2))
                        color: GlobalValues.defaultTextColor
                    }

                    // Short date X-axis label (day of month: "24".."30")
                    StyledText {
                        x: 0
                        y: (graphCard.plotBottom - parent.y) + graphCard.xLabelGap
                        width: parent.width
                        height: graphCard.xLabelH
                        horizontalAlignment: Text.AlignHCenter
                        verticalAlignment: Text.AlignVCenter
                        styledFont: FontStyles.BodyXS
                        font.bold: parent.selected
                        color: parent.selected
                               ? GlobalValues.defaultTextColor
                               : GlobalValues.defaultDisabledTextColor
                        text: String(modelData.day || "")
                    }

                    HoverHandler {
                        onHoveredChanged: {
                            if (hovered)
                                tab.hoveredBar = index;
                            else if (tab.hoveredBar === index)
                                tab.hoveredBar = -1;
                        }
                    }

                    MouseArea {
                        anchors.fill: parent
                        onClicked: {
                            tab.selectedBar = tab.selectedBar === index ? -1 : index;
                        }
                    }
                }
            }

            // Empty-window message over white pill backdrop so 50% gridline never crosses text
            Rectangle {
                visible: graphCard.isEmptyWindow
                x: graphCard.plotX + (graphCard.plotW - width) / 2
                y: graphCard.plotTop + (graphCard.plotH - height) / 2
                width: Math.min(graphCard.plotW - Global.dp(8), emptyLbl.implicitWidth + Global.dp(14))
                height: emptyLbl.implicitHeight + Global.dp(8)
                radius: Global.dp(4)
                color: GlobalValues.defaultBackgroundColor

                StyledText {
                    id: emptyLbl
                    anchors.centerIn: parent
                    width: parent.width - Global.dp(8)
                    horizontalAlignment: Text.AlignHCenter
                    styledFont: FontStyles.BodyXS
                    color: GlobalValues.defaultDisabledTextColor
                    elide: Text.ElideRight
                    text: "No reading recorded"
                }
            }

            // Card footer: tapped bar details or window total + daily average
            StyledText {
                anchors.bottom: parent.bottom
                anchors.bottomMargin: graphCard.pad
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.leftMargin: graphCard.pad
                anchors.rightMargin: graphCard.pad
                height: bottomArea.cardFooterH
                horizontalAlignment: Text.AlignHCenter
                verticalAlignment: Text.AlignVCenter
                styledFont: FontStyles.BodyXS
                color: tab.activeBar >= 0
                       ? GlobalValues.defaultTextColor
                       : GlobalValues.defaultDisabledTextColor
                elide: Text.ElideRight
                text: tab.graphFooterText()
            }
        }
    }
}
