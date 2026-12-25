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
    property int yearNum: new Date().getFullYear()
    property int monthNum: new Date().getMonth() + 1
    property int dayNum: new Date().getDate()
    property int hoveredDayIndex: -1
    property int selectedDayIndex: -1
    readonly property int activeDayIndex: hoveredDayIndex >= 0
                                          ? hoveredDayIndex : selectedDayIndex
    property bool hasAutoScrolled: false
    readonly property bool hasError: stats.lastError !== ""
    readonly property real sideMargin: GlobalValues.defaultViewSideMargin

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

    function dateForDayIndex(index) {
        if (index < 0)
            return null;
        var dim = [31, (tab.yr.ndays || 365) === 366 ? 29 : 28,
                   31, 30, 31, 30, 31, 31, 30, 31, 30, 31];
        var rem = index;
        for (var m = 0; m < 12; m++) {
            if (rem < dim[m])
                return { year: tab.yearNum, month: m + 1, day: rem + 1 };
            rem -= dim[m];
        }
        return null;
    }

    function tooltipText() {
        if (activeDayIndex < 0 || activeDayIndex >= (yr.ndays || 0))
            return "";
        var dt = dateForDayIndex(activeDayIndex);
        if (!dt)
            return "";
        var when = Tr.de
            ? (dt.day + ". " + Tr.monthsShort[dt.month - 1])
            : (Tr.monthsShort[dt.month - 1] + " " + dt.day);
        var st = (yr.heat || [])[activeDayIndex] || 0;
        var label = st === 2
            ? Tr.t("Buch beendet", "Book finished")
            : st === 1
              ? Tr.t("Gelesen", "Read")
              : Tr.t("Nicht gelesen", "Not read");
        return when + " · " + label;
    }

    function insightText() {
        var cur = Number(yr.currentStreak) || 0;
        var longest = Number(yr.longestStreak) || 0;
        if (longest <= 0)
            return Tr.t("Noch keine Lese-Serie — heute ist ein guter Tag, um eine zu starten.",
                        "No reading streak yet — today is a good day to start one.");
        var p = parseIsoDate(yr.longestStreakStart || yr.bestStreakStart || "");
        var curPart = Tr.de
            ? ("Aktuelle Serie: " + cur + (cur === 1 ? " Tag" : " Tage"))
            : ("Current streak: " + cur + (cur === 1 ? " day" : " days"));
        if (!p)
            return curPart;
        var when = Tr.de
            ? (p.day + ". " + Tr.monthsShort[p.month - 1]
               + (p.year !== yearNum ? " " + p.year : ""))
            : (Tr.monthsShort[p.month - 1] + " " + p.day
               + (p.year !== yearNum ? ", " + p.year : ""));
        return Tr.de
            ? (curPart + " · Längste seit " + when + " (" + longest
               + (longest === 1 ? " Tag)" : " Tage)"))
            : (curPart + " · Longest from " + when + " (" + longest
               + (longest === 1 ? " day)" : " days)"));
    }

    function scrollToCurrentWeek() {
        if (heatmapFlick.contentWidth <= heatmapFlick.width) {
            heatmapFlick.contentX = 0;
            return;
        }
        var now = new Date();
        var utcToday = Date.UTC(now.getFullYear(), now.getMonth(), now.getDate());
        var utcStart = Date.UTC(tab.yearNum, 0, 1);
        var doy = Math.max(0, Math.min((tab.yr.ndays || 365) - 1,
                           Math.floor((utcToday - utcStart) / 86400000)));
        var week = Math.floor((doy + (tab.yr.startWeekday || 0)) / 7);
        var weekX = heatmap.cellX(week);
        var maxX = Math.max(0, heatmapFlick.contentWidth - heatmapFlick.width);
        var target = weekX - heatmapFlick.width * 0.75;
        heatmapFlick.contentX = Math.max(0, Math.min(maxX, target));
    }

    function scrollHeatmapBy(delta) {
        var maxX = Math.max(0, heatmapFlick.contentWidth - heatmapFlick.width);
        heatmapFlick.contentX = Math.max(0, Math.min(maxX, heatmapFlick.contentX + delta));
    }

    function refresh() {
        var now = new Date();
        var newYear = now.getFullYear();
        if (newYear !== yearNum)
            hasAutoScrolled = false;
        yearNum = newYear;
        monthNum = now.getMonth() + 1;
        dayNum = now.getDate();
        var data = stats.year(yearNum);
        if (data && typeof data === "object" && (data.ndays || 0) > 0)
            yr = data;
        if (hoveredDayIndex >= (yr.ndays || 0))
            hoveredDayIndex = -1;
        if (selectedDayIndex >= (yr.ndays || 0))
            selectedDayIndex = -1;
        if (!hasAutoScrolled) {
            hasAutoScrolled = true;
            Qt.callLater(scrollToCurrentWeek);
        }
    }

    Component.onCompleted: if (visible) refresh()
    onVisibleChanged: if (visible) refresh()
    Component.onDestruction: {
        dayRolloverTimer.stop();
        hoveredDayIndex = -1;
        selectedDayIndex = -1;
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
            text: Tr.t("Statistiken konnten nicht geladen werden",
                       "Could not load statistics")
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
            columns: width >= Global.dp(460) ? 3 : 2
            columnSpacing: Global.dp(12)
            rowSpacing: Global.dp(14)

            readonly property real cellWidth:
                (width - (columns - 1) * columnSpacing) / columns

            Repeater {
                model: [
                    {
                        v: String(Number(tab.yr.monthDaysRead) || 0),
                        l: Tr.t("Lesetage diesen Monat", "Days read this month")
                    },
                    {
                        v: tab.fmtHours(tab.yr.monthHours),
                        l: Tr.t("Stunden diesen Monat", "Hours read this month")
                    },
                    {
                        v: String(Number(tab.yr.daysRead) || 0),
                        l: Tr.t("Lesetage dieses Jahr", "Days read this year")
                    },
                    {
                        v: tab.fmtHours(tab.yr.yearHours),
                        l: Tr.t("Stunden dieses Jahr", "Hours read this year")
                    },
                    {
                        v: String(Number(tab.yr.booksFinished) || 0),
                        l: Tr.t("Bücher dieses Jahr", "Books read this year")
                    },
                    {
                        v: String(Number(tab.yr.longestStreak) || 0),
                        l: Tr.t("Längste Serie (Tage)", "Longest streak (days)")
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
                { c: "#d8d8d8", dot: false, l: Tr.t("nicht gelesen", "not read") },
                { c: GlobalValues.defaultTextColor, dot: false, l: Tr.t("gelesen", "read") },
                { c: GlobalValues.defaultTextColor, dot: true, l: Tr.t("Buch beendet", "book finished") }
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

    // Single-row heatmap anchored at the bottom above the legend, horizontally
    // scrollable on narrow screens so cells stay legible and evenly sized.
    Item {
        id: heatmapSection
        visible: !tab.hasError
        clip: true

        anchors.top: headBlock.bottom
        anchors.topMargin: Global.dp(14)
        anchors.bottom: legend.top
        anchors.bottomMargin: Global.dp(12)
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.leftMargin: tab.sideMargin
        anchors.rightMargin: tab.sideMargin

        readonly property real maxFlickH: Math.max(
            0, height - heatmapHeader.height - Global.dp(18))

        Item {
            id: heatmapHeader

            anchors.left: parent.left
            anchors.right: parent.right
            anchors.bottom: heatmapFlick.top
            anchors.bottomMargin: Global.dp(8)
            height: Global.dp(28)

            StyledText {
                anchors.left: parent.left
                anchors.right: scrollButtons.visible ? scrollButtons.left : parent.right
                anchors.rightMargin: Global.dp(8)
                anchors.verticalCenter: parent.verticalCenter
                styledFont: FontStyles.Caption1
                color: tab.activeDayIndex >= 0
                       ? GlobalValues.defaultTextColor
                       : GlobalValues.defaultDisabledTextColor
                elide: Text.ElideRight
                text: {
                    if (tab.activeDayIndex >= 0)
                        return tab.tooltipText();
                    var days = Number(tab.yr.daysRead) || 0;
                    return days + (days === 1
                        ? Tr.t(" LESETAG IN ", " READING DAY IN ")
                        : Tr.t(" LESETAGE IN ", " READING DAYS IN ")) + tab.yearNum;
                }
            }

            Row {
                id: scrollButtons
                visible: heatmapFlick.contentWidth > heatmapFlick.width + 1
                anchors.right: parent.right
                anchors.verticalCenter: parent.verticalCenter
                spacing: Global.dp(16)

                Item {
                    width: Global.dp(32)
                    height: Global.dp(28)

                    StyledText {
                        anchors.centerIn: parent
                        styledFont: FontStyles.Heading4
                        color: GlobalValues.defaultTextColor
                        opacity: heatmapFlick.contentX > 1 ? 1.0 : 0.3
                        text: "‹"
                    }

                    MouseArea {
                        anchors.fill: parent
                        enabled: heatmapFlick.contentX > 1
                        onClicked: tab.scrollHeatmapBy(-heatmapFlick.width * 0.7)
                    }
                }

                Item {
                    width: Global.dp(32)
                    height: Global.dp(28)

                    StyledText {
                        anchors.centerIn: parent
                        styledFont: FontStyles.Heading4
                        color: GlobalValues.defaultTextColor
                        opacity: heatmapFlick.contentX
                                 < heatmapFlick.contentWidth - heatmapFlick.width - 1
                                 ? 1.0 : 0.3
                        text: "›"
                    }

                    MouseArea {
                        anchors.fill: parent
                        enabled: heatmapFlick.contentX
                                 < heatmapFlick.contentWidth - heatmapFlick.width - 1
                        onClicked: tab.scrollHeatmapBy(heatmapFlick.width * 0.7)
                    }
                }
            }
        }

        Flickable {
            id: heatmapFlick

            anchors.left: parent.left
            anchors.right: parent.right
            anchors.bottom: scrollTrack.top
            anchors.bottomMargin: scrollTrack.visible ? Global.dp(6) : 0
            height: Math.min(heatmap.totalH, heatmapSection.maxFlickH)
            contentWidth: heatmap.totalW
            contentHeight: heatmap.totalH
            flickableDirection: Flickable.HorizontalFlick
            boundsBehavior: Flickable.StopAtBounds
            clip: true

            onWidthChanged: if (tab.hasAutoScrolled) Qt.callLater(tab.scrollToCurrentWeek)

            Item {
                id: heatmap

                readonly property int totalWeeks:
                    Math.max(1, Math.ceil(((tab.yr.startWeekday || 0)
                                           + (tab.yr.ndays || 365)) / 7))
                readonly property real labelH: Global.dp(24)
                readonly property real minCell: Global.dp(16)
                readonly property real maxCell: Global.dp(24)
                readonly property real availH: Math.max(0, heatmapSection.maxFlickH)
                readonly property real cellFromW:
                    heatmapFlick.width / (totalWeeks + (totalWeeks - 1) * 0.18)
                readonly property real cellFromH:
                    Math.max(0, (availH - labelH) / (7 + 6 * 0.18))
                readonly property real cell:
                    cellFromW >= minCell
                    ? Math.max(Global.dp(4), Math.min(cellFromW, cellFromH, maxCell))
                    : Math.max(Global.dp(4), Math.min(cellFromH, maxCell))
                readonly property real gap: Math.max(1, cell * 0.18)
                readonly property real gridH: 7 * cell + 6 * gap
                readonly property real totalW:
                    Math.max(heatmapFlick.width,
                             totalWeeks * cell + Math.max(0, totalWeeks - 1) * gap)
                readonly property real totalH: gridH + labelH

                width: totalW
                height: totalH

                function cellX(week) {
                    return week * (cell + gap);
                }

                Repeater {
                    model: tab.yr.ndays || 0

                    Rectangle {
                        required property int index

                        readonly property int slot: index + (tab.yr.startWeekday || 0)
                        readonly property int week: Math.floor(slot / 7)
                        readonly property int state_: (tab.yr.heat || [])[index] || 0
                        readonly property bool selected: tab.activeDayIndex === index

                        x: heatmap.cellX(week)
                        y: (slot % 7) * (heatmap.cell + heatmap.gap)
                        width: heatmap.cell
                        height: heatmap.cell
                        radius: Math.max(1, heatmap.cell * 0.15)
                        color: state_ > 0 ? GlobalValues.defaultTextColor : "#d8d8d8"
                        border.width: selected ? Math.max(1, Global.dp(2)) : 0
                        border.color: state_ > 0
                                      ? GlobalValues.defaultDisabledTextColor
                                      : GlobalValues.defaultTextColor

                        Rectangle {
                            visible: parent.state_ === 2
                            anchors.centerIn: parent
                            width: Math.max(4, heatmap.cell * 0.3)
                            height: width
                            radius: width / 2
                            color: GlobalValues.defaultBackgroundColor
                        }

                        HoverHandler {
                            onHoveredChanged: {
                                if (hovered)
                                    tab.hoveredDayIndex = index;
                                else if (tab.hoveredDayIndex === index)
                                    tab.hoveredDayIndex = -1;
                            }
                        }

                        MouseArea {
                            anchors.fill: parent
                            onClicked: {
                                tab.selectedDayIndex =
                                    tab.selectedDayIndex === index ? -1 : index;
                            }
                        }
                    }
                }

                // Month labels beneath the single-row heatmap
                Repeater {
                    model: Tr.monthsShort

                    StyledText {
                        required property string modelData
                        required property int index

                        readonly property int firstDoy: {
                            var doy = 0;
                            var dim = [31, 28, 31, 30, 31, 30,
                                       31, 31, 30, 31, 30, 31];
                            if ((tab.yr.ndays || 365) === 366)
                                dim[1] = 29;
                            for (var i = 0; i < index; i++)
                                doy += dim[i];
                            return doy;
                        }
                        readonly property int week:
                            Math.floor((firstDoy + (tab.yr.startWeekday || 0)) / 7)

                        x: heatmap.cellX(week)
                        y: heatmap.gridH + Global.dp(4)
                        styledFont: FontStyles.BodyXS
                        color: GlobalValues.defaultDisabledTextColor
                        text: modelData
                    }
                }
            }
        }

        // Subtle horizontal scroll indicator when heatmap overflows width
        Rectangle {
            id: scrollTrack

            visible: heatmapFlick.contentWidth > heatmapFlick.width + 1
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.bottom: parent.bottom
            height: visible ? Global.dp(4) : 0
            radius: height / 2
            color: "#e4e4e4"

            Rectangle {
                height: parent.height
                radius: height / 2
                color: GlobalValues.defaultDisabledTextColor
                width: heatmapFlick.contentWidth > 0
                       ? Math.max(Global.dp(24),
                                  parent.width * heatmapFlick.width
                                  / heatmapFlick.contentWidth)
                       : 0
                x: {
                    var maxScroll = heatmapFlick.contentWidth - heatmapFlick.width;
                    if (maxScroll <= 0)
                        return 0;
                    return (parent.width - width) * heatmapFlick.contentX / maxScroll;
                }
            }
        }
    }
}
