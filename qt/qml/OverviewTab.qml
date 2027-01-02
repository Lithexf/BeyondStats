import QtQuick
import com.pocketbook.controls
import "."

Item {
    id: tab

    property var ov: ({})
    property var books: []
    property int bookIdx: 0
    property var book: books.length > 0 ? books[bookIdx] : ({})
    property int yearNum: new Date().getFullYear()
    property int monthNum: new Date().getMonth() + 1
    property int dayNum: new Date().getDate()
    property string errorMessage: stats.lastError
    readonly property bool hasError: errorMessage !== "" || stats.lastError !== ""

    function fmtPages(n) {
        var v = Math.max(0, Math.floor(Number(n) || 0));
        return v.toString().replace(/\B(?=(\d{3})+(?!\d))/g, ",") + " p";
    }

    function fmtPeakWindow(hasRhythm, startHour) {
        if (!hasRhythm || startHour === undefined || startHour === null || Number(startHour) < 0)
            return "No reading data yet";
        var h0 = ((Math.floor(Number(startHour)) % 24) + 24) % 24;
        var h1 = (h0 + 2) % 24;
        var p0 = (h0 < 10 ? "0" : "") + h0;
        var p1 = (h1 < 10 ? "0" : "") + h1;
        return "Peak: " + p0 + ":00 \u2013 " + p1 + ":00";
    }

    function rhythmMaxPct() {
        return Math.max(
            Number(ov.rhythmMorning) || 0,
            Number(ov.rhythmAfternoon) || 0,
            Number(ov.rhythmEvening) || 0,
            Number(ov.rhythmNight) || 0
        );
    }

    function refresh() {
        var now = new Date();
        yearNum = now.getFullYear();
        monthNum = now.getMonth() + 1;
        dayNum = now.getDate();
        var o = stats.overall();
        var err = stats.lastError;
        if (o && Object.keys(o).length > 0)
            ov = o;
        var b = stats.readingBooks();
        if (stats.lastError === "" && err === "") {
            books = b;
            if (bookIdx >= books.length)
                bookIdx = Math.max(0, books.length - 1);
        }
        errorMessage = stats.lastError !== "" ? stats.lastError : err;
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
            if (now.getFullYear() !== tab.yearNum
                    || (now.getMonth() + 1) !== tab.monthNum
                    || now.getDate() !== tab.dayNum) {
                tab.refresh();
            }
        }
    }

    Column {
        visible: tab.hasError
        anchors.centerIn: parent
        width: parent.width - 2 * GlobalValues.defaultViewSideMargin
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
            text: tab.errorMessage !== "" ? tab.errorMessage : stats.lastError
        }
    }

    // Fits on one screen with zero vertical scrolling on PB619/Era;
    // falls back to scrolling only on unusually small screens/large fonts.
    Flickable {
        id: overviewFlick
        anchors.fill: parent
        anchors.bottomMargin: Global.dp(4)
        visible: !tab.hasError
        clip: true
        contentWidth: width
        contentHeight: overviewColumn.y + overviewColumn.height + Global.dp(6)
        flickableDirection: Flickable.VerticalFlick
        boundsBehavior: Flickable.StopAtBounds
        interactive: contentHeight > height

        Column {
            id: overviewColumn
            x: GlobalValues.defaultViewSideMargin
            y: Global.dp(6)
            width: parent.width - 2 * GlobalValues.defaultViewSideMargin
            spacing: Global.dp(8)

            // Current book with side arrows
            Item {
                id: bookSection
                width: parent.width
                height: bookRow.height
                visible: tab.book.ok === true

                // Left arrow
                StyledText {
                    visible: tab.books.length > 1
                    anchors.verticalCenter: parent.verticalCenter
                    anchors.left: parent.left
                    styledFont: FontStyles.Heading3
                    color: GlobalValues.defaultTextColor
                    opacity: tab.bookIdx > 0 ? 1.0 : 0.3
                    text: "‹"
                }

                MouseArea {
                    visible: tab.books.length > 1
                    anchors.left: parent.left
                    anchors.top: parent.top
                    anchors.bottom: parent.bottom
                    width: parent.width / 3
                    enabled: tab.bookIdx > 0
                    onClicked: tab.bookIdx--
                }

                // Right arrow
                StyledText {
                    visible: tab.books.length > 1
                    anchors.verticalCenter: parent.verticalCenter
                    anchors.right: parent.right
                    styledFont: FontStyles.Heading3
                    color: GlobalValues.defaultTextColor
                    opacity: tab.bookIdx < tab.books.length - 1 ? 1.0 : 0.3
                    text: "›"
                }

                MouseArea {
                    visible: tab.books.length > 1
                    anchors.right: parent.right
                    anchors.top: parent.top
                    anchors.bottom: parent.bottom
                    width: parent.width / 3
                    enabled: tab.bookIdx < tab.books.length - 1
                    onClicked: tab.bookIdx++
                }

                Row {
                    id: bookRow
                    anchors.horizontalCenter: parent.horizontalCenter
                    width: parent.width - (tab.books.length > 1 ? Global.dp(60) : 0)
                    spacing: Global.dp(20)

                    Item {
                        id: coverBox
                        width: Global.dp(88)
                        height: Global.dp(132)

                        Image {
                            id: cover
                            readonly property string coverUrl: tab.book.coverUrl || ""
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
                        }

                        Rectangle {
                            visible: !cover.visible
                            anchors.fill: parent
                            color: "transparent"
                            border.width: Global.dp(1)
                            border.color: GlobalValues.defaultBorderColor

                            StyledText {
                                anchors.centerIn: parent
                                styledFont: FontStyles.Heading2
                                color: GlobalValues.defaultDisabledTextColor
                                text: (tab.book.title || "?").charAt(0)
                            }
                        }
                    }

                    Column {
                        width: parent.width - coverBox.width - Global.dp(20)
                        spacing: Global.dp(3)

                        StyledText {
                            width: parent.width
                            styledFont: FontStyles.Heading4
                            color: GlobalValues.defaultTextColor
                            text: tab.book.title || ""
                            wrapMode: Text.Wrap
                            maximumLineCount: 2
                            elide: Text.ElideRight
                        }

                        StyledText {
                            width: parent.width
                            styledFont: FontStyles.BodyS
                            color: GlobalValues.defaultDisabledTextColor
                            text: tab.book.author || ""
                            elide: Text.ElideRight
                        }

                        Item { width: 1; height: Global.dp(2) }

                        StyledText {
                            styledFont: FontStyles.Body
                            color: GlobalValues.defaultTextColor
                            text: "Progress: "
                                  + Math.max(0, Math.min(100, tab.book.percent || 0)) + " %"
                        }

                        ProgressBar {
                            width: parent.width
                            height: Global.dp(8)
                            minValue: 0
                            maxValue: 100
                            value: {
                                var pct = Math.max(0, Math.min(100, tab.book.percent || 0));
                                return pct > 0 && width > 0
                                       ? Math.max(pct, maxValue * height / width)
                                       : 0;
                            }
                        }

                        StyledText {
                            width: parent.width
                            styledFont: FontStyles.BodyS
                            color: GlobalValues.defaultDisabledTextColor
                            elide: Text.ElideRight
                            text: "Read: "
                                  + Tr.fmtHM((tab.book.bookSecs || 0)
                                             + Math.max(0, tab.book.priorSecs || 0))
                        }

                        StyledText {
                            visible: (tab.book.leftSecs || 0) > 0
                            width: parent.width
                            styledFont: FontStyles.BodyS
                            color: GlobalValues.defaultDisabledTextColor
                            elide: Text.ElideRight
                            text: "Until end: about " + Tr.fmtHM(tab.book.leftSecs)
                        }
                    }
                }
            }

            // Page dots (28x28 dp touch targets around 8x8 dp visual dots)
            Row {
                anchors.horizontalCenter: parent.horizontalCenter
                visible: tab.books.length > 1
                spacing: 0
                Repeater {
                    model: tab.books.length
                    Item {
                        required property int index
                        width: Global.dp(28)
                        height: Global.dp(28)

                        Rectangle {
                            anchors.centerIn: parent
                            width: Global.dp(8)
                            height: width
                            radius: width / 2
                            color: index === tab.bookIdx
                                   ? GlobalValues.defaultTextColor
                                   : "transparent"
                            border.width: index === tab.bookIdx ? 0 : Global.dp(1)
                            border.color: GlobalValues.defaultTextColor
                        }

                        MouseArea {
                            anchors.fill: parent
                            onClicked: tab.bookIdx = index
                        }
                    }
                }
            }

            StyledText {
                visible: tab.books.length === 0
                styledFont: FontStyles.Body
                color: GlobalValues.defaultDisabledTextColor
                text: "No book opened yet"
            }

            // First straight separator line
            Rectangle {
                visible: tab.book.ok === true
                width: parent.width
                height: GlobalValues.defaultSolidSeparatorThickness
                color: GlobalValues.defaultBorderColor
            }

            // Per-book key stat tiles inside a long rounded-rectangle card
            Rectangle {
                visible: tab.book.ok === true
                width: parent.width
                height: keyStatRow.height + Global.dp(20)
                radius: Global.dp(12)
                color: GlobalValues.defaultBackgroundColor
                border.width: Math.max(1, Global.dp(2))
                border.color: GlobalValues.defaultTextColor

                Row {
                    id: keyStatRow
                    anchors.left: parent.left
                    anchors.right: parent.right
                    anchors.leftMargin: Global.dp(14)
                    anchors.rightMargin: Global.dp(14)
                    anchors.verticalCenter: parent.verticalCenter
                    anchors.verticalCenterOffset: Global.dp(1)

                    Repeater {
                        model: [
                            { v: Tr.fmtHM(tab.book.todaySecs || 0),
                              l: "Read Today" },
                            { v: Math.round(tab.book.avgSessionMin || 0) + "",
                              l: "Avg. Min. / Session" },
                            { v: (tab.book.pagesPerMin || 0) > 0
                                 ? ((tab.book.pagesPerMin || 0) * 60).toFixed(0) : "—",
                              l: "Avg. Pages / Hour" }
                        ]

                        Column {
                            required property var modelData
                            width: parent.width / 3
                            y: Math.round((parent.height - height) / 2)
                            spacing: Global.dp(2)

                            StyledText {
                                width: parent.width - Global.dp(8)
                                styledFont: FontStyles.Heading2
                                color: GlobalValues.defaultTextColor
                                text: modelData.v
                                elide: Text.ElideRight
                            }

                            StyledText {
                                width: parent.width - Global.dp(8)
                                styledFont: FontStyles.BodyS
                                color: GlobalValues.defaultDisabledTextColor
                                text: modelData.l
                                wrapMode: Text.Wrap
                            }
                        }
                    }
                }
            }

            // Second straight separator line + ALL BOOKS header + bottom dual-card row
            Column {
                id: allBooksSection
                width: parent.width
                spacing: 0

                Rectangle {
                    width: parent.width
                    height: GlobalValues.defaultSolidSeparatorThickness
                    color: GlobalValues.defaultBorderColor
                }

                Item { width: 1; height: Global.dp(4) }

                StyledText {
                    id: allBooksTitle
                    width: parent.width
                    styledFont: FontStyles.Caption1
                    color: GlobalValues.defaultDisabledTextColor
                    text: "ALL BOOKS"
                }

                Item { width: 1; height: Global.dp(4) }

                // Bottom dual-card row: Left = LIBRARY PROGRESS + Lifetime reading, Right = Pages turned + WHEN YOU READ
                Item {
                    id: bottomCardsRow
                    width: parent.width
                    readonly property real cardGap: Global.dp(12)
                    readonly property real cardW: Math.max(
                        Global.dp(120), Math.floor((width - cardGap) / 2))
                    readonly property real minLibCardH:
                        Math.max(Global.dp(116),
                                 libHeader.implicitHeight + topStatsRow.implicitHeight + Global.dp(24))
                    readonly property real minRhythmSubH:
                        Math.max(Global.dp(134),
                                 rhythmHeader.implicitHeight + rhythmFooter.implicitHeight + Global.dp(112))
                    readonly property real minCardH: Math.max(
                        Global.dp(198),
                        minLibCardH + lifetimeCol.implicitHeight + Global.dp(34),
                        rhythmMiniCard.height + minRhythmSubH + Global.dp(22))
                    readonly property real availH:
                        overviewFlick.height - overviewColumn.y - allBooksSection.y - y - Global.dp(6)
                    height: Math.max(minCardH, availH)

                    // ==================== LEFT CARD: LIBRARY PROGRESS & LIFETIME READING ====================
                    Rectangle {
                        id: allBooksCard
                        x: 0
                        y: 0
                        width: bottomCardsRow.cardW
                        height: bottomCardsRow.height
                        radius: Global.dp(12)
                        color: GlobalValues.defaultBackgroundColor
                        border.width: Math.max(1, Global.dp(2))
                        border.color: GlobalValues.defaultTextColor

                        readonly property real pad: Global.dp(8)
                        readonly property real innerW: Math.max(Global.dp(80), width - pad * 2)
                        readonly property real botH: Math.max(
                            lifetimeCol.implicitHeight + Global.dp(12),
                            Math.min(Global.dp(84), Math.round(height * 0.25)))
                        readonly property real topH: Math.max(
                            bottomCardsRow.minLibCardH, height - pad * 2 - Global.dp(6) - botH)

                        // Top inner sub-card: responsive Donut (%) + Books finished
                        Rectangle {
                            id: libraryProgressCard
                            x: allBooksCard.pad
                            y: allBooksCard.pad
                            width: allBooksCard.innerW
                            height: allBooksCard.topH
                            clip: true
                            radius: Global.dp(8)
                            color: GlobalValues.defaultBackgroundColor
                            border.width: Math.max(1, Global.dp(2))
                            border.color: GlobalValues.defaultTextColor

                            StyledText {
                                id: libHeader
                                anchors.top: parent.top
                                anchors.topMargin: Global.dp(5)
                                anchors.left: parent.left
                                anchors.right: parent.right
                                anchors.leftMargin: Global.dp(8)
                                anchors.rightMargin: Global.dp(8)
                                styledFont: FontStyles.BodySBold
                                color: GlobalValues.defaultTextColor
                                text: "LIBRARY PROGRESS"
                                elide: Text.ElideRight
                            }

                            Item {
                                id: libBodyArea
                                anchors.top: libHeader.bottom
                                anchors.topMargin: Global.dp(4)
                                anchors.bottom: parent.bottom
                                anchors.bottomMargin: Global.dp(6)
                                anchors.left: parent.left
                                anchors.right: parent.right
                                anchors.leftMargin: Global.dp(6)
                                anchors.rightMargin: Global.dp(6)

                                Row {
                                    id: topStatsRow
                                    anchors.verticalCenter: parent.verticalCenter
                                    width: parent.width
                                    spacing: Global.dp(6)
                                    readonly property real halfW: (width - spacing) / 2
                                    readonly property real donutSz: Math.max(
                                        Global.dp(54),
                                        Math.min(Global.dp(96),
                                                 Math.floor(Math.min(
                                                     halfW * 0.84,
                                                     Math.max(Global.dp(54),
                                                              libBodyArea.height - Global.dp(40)) * 0.88))))

                                    // Top-left: responsive circular progress ring
                                    Column {
                                        width: topStatsRow.halfW
                                        spacing: Global.dp(5)

                                        Item {
                                            id: donut
                                            anchors.horizontalCenter: parent.horizontalCenter
                                            width: topStatsRow.donutSz
                                            height: width

                                            property real frac: Math.max(
                                                0, Math.min(1, Number(tab.ov.finishedFrac) || 0))

                                            onFracChanged: donutCanvas.requestPaint()
                                            onWidthChanged: donutCanvas.requestPaint()

                                            Canvas {
                                                id: donutCanvas
                                                anchors.fill: parent
                                                onPaint: {
                                                    var ctx = getContext("2d");
                                                    ctx.reset();
                                                    var cx = width / 2, cy = height / 2;
                                                    var lw = Math.max(Global.dp(6), width * 0.115);
                                                    var r = Math.max(2, width / 2 - lw / 2 - 1);
                                                    ctx.lineWidth = lw;
                                                    ctx.strokeStyle = "#cccccc";
                                                    ctx.beginPath();
                                                    ctx.arc(cx, cy, r, 0, 2 * Math.PI);
                                                    ctx.stroke();
                                                    if (donut.frac > 0) {
                                                        ctx.strokeStyle = GlobalValues.defaultTextColor;
                                                        ctx.beginPath();
                                                        ctx.arc(cx, cy, r, -Math.PI / 2,
                                                                -Math.PI / 2 + donut.frac * 2 * Math.PI);
                                                        ctx.stroke();
                                                    }
                                                }
                                            }

                                            StyledText {
                                                anchors.centerIn: parent
                                                styledFont: donut.width >= Global.dp(74)
                                                            ? FontStyles.Heading4
                                                            : FontStyles.BodySBold
                                                color: GlobalValues.defaultTextColor
                                                text: Math.round(donut.frac * 100) + " %"
                                            }
                                        }

                                        StyledText {
                                            width: parent.width
                                            horizontalAlignment: Text.AlignHCenter
                                            styledFont: FontStyles.BodyXS
                                            color: GlobalValues.defaultTextColor
                                            text: "of your books finished"
                                            wrapMode: Text.Wrap
                                        }
                                    }

                                    // Top-right: Books finished / total books in storage
                                    Column {
                                        width: topStatsRow.halfW
                                        spacing: Global.dp(5)

                                        Item {
                                            width: parent.width
                                            height: donut.height

                                            StyledText {
                                                anchors.centerIn: parent
                                                width: parent.width
                                                horizontalAlignment: Text.AlignHCenter
                                                readonly property string ratioText:
                                                    (tab.ov.booksFinished || 0) + " / " + (tab.ov.booksTotal || 0)
                                                styledFont: ratioText.length > 7
                                                            ? FontStyles.Heading4
                                                            : FontStyles.Heading3
                                                color: GlobalValues.defaultTextColor
                                                elide: Text.ElideRight
                                                text: ratioText
                                            }
                                        }

                                        StyledText {
                                            width: parent.width
                                            horizontalAlignment: Text.AlignHCenter
                                            styledFont: FontStyles.BodyXS
                                            color: GlobalValues.defaultTextColor
                                            text: "Books finished"
                                            wrapMode: Text.Wrap
                                        }
                                    }
                                }
                            }
                        }

                        // Bottom inner mini-card: Lifetime reading (mirrors right card's Pages turned)
                        Rectangle {
                            id: lifetimeMiniCard
                            x: allBooksCard.pad
                            y: libraryProgressCard.y + libraryProgressCard.height + Global.dp(6)
                            width: allBooksCard.innerW
                            height: allBooksCard.botH
                            radius: Global.dp(8)
                            color: GlobalValues.defaultBackgroundColor
                            border.width: Math.max(1, Global.dp(2))
                            border.color: GlobalValues.defaultTextColor

                            Column {
                                id: lifetimeCol
                                anchors.centerIn: parent
                                width: parent.width - Global.dp(10)
                                spacing: Global.dp(2)

                                StyledText {
                                    width: parent.width
                                    horizontalAlignment: Text.AlignHCenter
                                    styledFont: FontStyles.Heading2
                                    color: GlobalValues.defaultTextColor
                                    elide: Text.ElideRight
                                    text: (tab.ov.totalHours || 0).toFixed(1) + " h"
                                }

                                StyledText {
                                    width: parent.width
                                    horizontalAlignment: Text.AlignHCenter
                                    styledFont: FontStyles.BodyXS
                                    color: GlobalValues.defaultTextColor
                                    text: "Lifetime reading"
                                    elide: Text.ElideRight
                                }
                            }
                        }
                    }

                // ==================== RIGHT CARD: PAGES TURNED & LIFETIME RHYTHM ====================
                Rectangle {
                    id: rhythmCard
                    x: bottomCardsRow.width - bottomCardsRow.cardW
                    y: 0
                    width: bottomCardsRow.cardW
                    height: bottomCardsRow.height
                    radius: Global.dp(12)
                    color: GlobalValues.defaultBackgroundColor
                    border.width: Math.max(1, Global.dp(2))
                    border.color: GlobalValues.defaultTextColor

                    readonly property real pad: Global.dp(8)
                    readonly property real innerW: Math.max(Global.dp(80), width - pad * 2)

                    // Top inner mini-card: Global total pages turned
                    Rectangle {
                        id: rhythmMiniCard
                        x: rhythmCard.pad
                        y: rhythmCard.pad
                        width: rhythmCard.innerW
                        height: pagesCol.implicitHeight + Global.dp(8)
                        radius: Global.dp(8)
                        color: GlobalValues.defaultBackgroundColor
                        border.width: Math.max(1, Global.dp(2))
                        border.color: GlobalValues.defaultTextColor

                        Column {
                            id: pagesCol
                            anchors.centerIn: parent
                            width: parent.width - Global.dp(10)
                            spacing: Global.dp(1)

                            StyledText {
                                readonly property string pagesStr: tab.fmtPages(tab.ov.totalPagesTurned)
                                width: parent.width
                                horizontalAlignment: Text.AlignHCenter
                                styledFont: pagesStr.length > 8
                                            ? FontStyles.BodyLBold
                                            : FontStyles.Heading3
                                color: GlobalValues.defaultTextColor
                                elide: Text.ElideRight
                                text: pagesStr
                            }

                            StyledText {
                                width: parent.width
                                horizontalAlignment: Text.AlignHCenter
                                styledFont: FontStyles.BodyXS
                                color: GlobalValues.defaultTextColor
                                text: "Pages turned"
                                elide: Text.ElideRight
                            }
                        }
                    }

                    // Bottom inner sub-card: WHEN YOU READ (4-bucket time-of-day rhythm)
                    Rectangle {
                        id: rhythmSubCard
                        x: rhythmCard.pad
                        y: rhythmMiniCard.y + rhythmMiniCard.height + Global.dp(6)
                        width: rhythmCard.innerW
                        height: Math.max(bottomCardsRow.minRhythmSubH, parent.height - y - rhythmCard.pad)
                        clip: true
                        radius: Global.dp(8)
                        color: GlobalValues.defaultBackgroundColor
                        border.width: Math.max(1, Global.dp(2))
                        border.color: GlobalValues.defaultTextColor

                        StyledText {
                            id: rhythmHeader
                            anchors.top: parent.top
                            anchors.topMargin: Global.dp(5)
                            anchors.left: parent.left
                            anchors.right: parent.right
                            anchors.leftMargin: Global.dp(8)
                            anchors.rightMargin: Global.dp(8)
                            styledFont: FontStyles.BodySBold
                            color: GlobalValues.defaultTextColor
                            text: "WHEN YOU READ"
                            elide: Text.ElideRight
                        }

                        Item {
                            id: rhythmBarsArea
                            anchors.top: rhythmHeader.bottom
                            anchors.topMargin: Global.dp(3)
                            anchors.bottom: rhythmFooter.top
                            anchors.bottomMargin: Global.dp(3)
                            anchors.left: parent.left
                            anchors.right: parent.right
                            anchors.leftMargin: Global.dp(8)
                            anchors.rightMargin: Global.dp(8)

                            readonly property real slotH: height / 4

                            Repeater {
                                model: [
                                    { label: "Morning \u00b7 06\u201312",   pct: Number(tab.ov.rhythmMorning) || 0 },
                                    { label: "Afternoon \u00b7 12\u201318", pct: Number(tab.ov.rhythmAfternoon) || 0 },
                                    { label: "Evening \u00b7 18\u201322",   pct: Number(tab.ov.rhythmEvening) || 0 },
                                    { label: "Night \u00b7 22\u201306",     pct: Number(tab.ov.rhythmNight) || 0 }
                                ]

                                Item {
                                    required property int index
                                    required property var modelData
                                    readonly property int pct: Math.max(0, Math.min(100, modelData.pct))
                                    readonly property bool hasData: tab.ov.hasRhythm === true
                                    readonly property bool isPeak: hasData && pct > 0 && pct === tab.rhythmMaxPct()

                                    x: 0
                                    y: Math.round(index * rhythmBarsArea.slotH)
                                    width: rhythmBarsArea.width
                                    height: Math.max(Global.dp(18), Math.floor(rhythmBarsArea.slotH))

                                    Column {
                                        anchors.verticalCenter: parent.verticalCenter
                                        width: parent.width
                                        spacing: Global.dp(2)

                                        Item {
                                            width: parent.width
                                            height: rowLbl.implicitHeight

                                            StyledText {
                                                id: rowLbl
                                                anchors.left: parent.left
                                                anchors.right: rowPct.left
                                                anchors.rightMargin: Global.dp(4)
                                                styledFont: isPeak
                                                            ? FontStyles.BodySBold
                                                            : FontStyles.BodyS
                                                color: GlobalValues.defaultTextColor
                                                text: modelData.label
                                                elide: Text.ElideRight
                                            }

                                            StyledText {
                                                id: rowPct
                                                anchors.right: parent.right
                                                styledFont: isPeak
                                                            ? FontStyles.BodySBold
                                                            : FontStyles.BodyS
                                                color: GlobalValues.defaultTextColor
                                                text: hasData ? (pct + "%") : "\u2014"
                                            }
                                        }

                                        Rectangle {
                                            width: parent.width
                                            height: Math.max(2, Global.dp(5))
                                            radius: height / 2
                                            color: "#c8c8c8"

                                            Rectangle {
                                                visible: hasData && pct > 0
                                                width: Math.min(parent.width,
                                                                Math.max(parent.height,
                                                                         Math.round(parent.width * pct / 100)))
                                                height: parent.height
                                                radius: height / 2
                                                color: GlobalValues.defaultTextColor
                                            }
                                        }
                                    }
                                }
                            }
                        }

                        StyledText {
                            id: rhythmFooter
                            anchors.bottom: parent.bottom
                            anchors.bottomMargin: Global.dp(5)
                            anchors.left: parent.left
                            anchors.right: parent.right
                            anchors.leftMargin: Global.dp(6)
                            anchors.rightMargin: Global.dp(6)
                            horizontalAlignment: Text.AlignHCenter
                            styledFont: FontStyles.BodyXS
                            color: GlobalValues.defaultTextColor
                            text: tab.fmtPeakWindow(tab.ov.hasRhythm === true, tab.ov.peakHourStart)
                            elide: Text.ElideRight
                        }
                    }
                }
            }
            }
        }
    }
}
