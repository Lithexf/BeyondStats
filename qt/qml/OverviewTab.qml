import QtQuick
import com.pocketbook.controls
import "."

Item {
    id: tab

    property var ov: ({})
    property var books: []
    property int bookIdx: 0
    property var book: books.length > 0 ? books[bookIdx] : ({})
    property string errorMessage: stats.lastError
    readonly property bool hasError: errorMessage !== "" || stats.lastError !== ""

    function refresh() {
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

    Connections {
        target: stats
        function onDataChanged() {
            if (tab.visible)
                tab.refresh();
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

    // Fits on one screen with bottom clearance above the firmware nav bar;
    // falls back to vertical scrolling only on unusually small screens/large fonts.
    Flickable {
        id: overviewFlick
        anchors.fill: parent
        anchors.bottomMargin: Global.dp(24)
        visible: !tab.hasError
        clip: true
        contentWidth: width
        contentHeight: overviewColumn.y + overviewColumn.height + Global.dp(16)
        flickableDirection: Flickable.VerticalFlick
        boundsBehavior: Flickable.StopAtBounds
        interactive: contentHeight > height

        Column {
            id: overviewColumn
            x: GlobalValues.defaultViewSideMargin
            y: Global.dp(12)
            width: parent.width - 2 * GlobalValues.defaultViewSideMargin
            spacing: Global.dp(14)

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

                    Image {
                        id: cover
                        readonly property string coverUrl: tab.book.coverUrl || ""
                        source: coverUrl !== ""
                                ? (stats.inverted
                                   ? "image://inverted-cover/" + encodeURIComponent(coverUrl)
                                   : coverUrl)
                                : ""
                        visible: coverUrl !== "" && status !== Image.Error
                        width: Global.dp(110)
                        height: Global.dp(165)
                        sourceSize: Qt.size(Math.ceil(width), Math.ceil(height))
                        fillMode: Image.PreserveAspectFit
                    }

                    Column {
                        width: parent.width
                               - (cover.visible ? cover.width + Global.dp(20) : 0)
                        spacing: Global.dp(5)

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
                            height: Global.dp(10)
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

            // Page dots
            Row {
                anchors.horizontalCenter: parent.horizontalCenter
                visible: tab.books.length > 1
                spacing: Global.dp(8)
                Repeater {
                    model: tab.books.length
                    Rectangle {
                        required property int index
                        width: Global.dp(8)
                        height: width
                        radius: width / 2
                        color: index === tab.bookIdx
                               ? GlobalValues.defaultTextColor
                               : "transparent"
                        border.width: index === tab.bookIdx ? 0 : Global.dp(1)
                        border.color: GlobalValues.defaultTextColor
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
                height: keyStatRow.implicitHeight + Global.dp(28)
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
                    anchors.verticalCenterOffset: -Global.dp(1)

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
                            spacing: Global.dp(4)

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

            // Second straight separator line
            Rectangle {
                width: parent.width
                height: GlobalValues.defaultSolidSeparatorThickness
                color: GlobalValues.defaultBorderColor
            }

            // Bottom dual-card row: Left = ALL BOOKS triangle card, Right = empty card
            Item {
                id: bottomCardsRow
                width: parent.width
                readonly property real cardGap: Global.dp(16)
                readonly property real cardW: Math.max(
                    Global.dp(120), Math.floor((width - cardGap) / 2))
                readonly property real minCardH: Math.max(
                    Global.dp(224), allBooksBody.implicitHeight + Global.dp(46))
                readonly property real availH: overviewFlick.height - overviewColumn.y - y - Global.dp(16)
                height: Math.max(minCardH, availH)

                // ==================== LEFT CARD: ALL BOOKS (TRIANGLE) ====================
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

                    StyledText {
                        id: allBooksTitle
                        anchors.top: parent.top
                        anchors.topMargin: Global.dp(12)
                        anchors.left: parent.left
                        anchors.right: parent.right
                        anchors.leftMargin: Global.dp(14)
                        anchors.rightMargin: Global.dp(14)
                        styledFont: FontStyles.Caption1
                        color: GlobalValues.defaultDisabledTextColor
                        text: "ALL BOOKS"
                    }

                    // Triangle layout: 2 stats on top row, 1 stat centered below
                    Column {
                        id: allBooksBody
                        anchors.left: parent.left
                        anchors.right: parent.right
                        anchors.leftMargin: Global.dp(12)
                        anchors.rightMargin: Global.dp(12)
                        y: (allBooksTitle.y + allBooksTitle.implicitHeight + Global.dp(6))
                           + Math.max(0, (parent.height - (allBooksTitle.y + allBooksTitle.implicitHeight + Global.dp(6)) - Global.dp(12) - height) / 2)
                        spacing: Global.dp(14)

                        // Top two triangle vertices: Donut (%) + Books finished
                        Row {
                            width: parent.width
                            spacing: Global.dp(8)
                            readonly property real halfW: (width - spacing) / 2

                            // Top-left: compact circular progress ring
                            Column {
                                width: parent.halfW
                                spacing: Global.dp(4)

                                Item {
                                    id: donut
                                    anchors.horizontalCenter: parent.horizontalCenter
                                    width: Global.dp(66)
                                    height: width

                                    property real frac: Math.max(
                                        0, Math.min(1, Number(tab.ov.finishedFrac) || 0))

                                    onFracChanged: donutCanvas.requestPaint()

                                    Canvas {
                                        id: donutCanvas
                                        anchors.fill: parent
                                        onPaint: {
                                            var ctx = getContext("2d");
                                            ctx.reset();
                                            var cx = width / 2, cy = height / 2;
                                            var r = width / 2 - Global.dp(4.5);
                                            ctx.lineWidth = Global.dp(7.5);
                                            ctx.strokeStyle = "#d8d8d8";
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
                                        styledFont: FontStyles.BodySBold
                                        color: GlobalValues.defaultTextColor
                                        text: Math.round(donut.frac * 100) + " %"
                                    }
                                }

                                StyledText {
                                    width: parent.width
                                    horizontalAlignment: Text.AlignHCenter
                                    styledFont: FontStyles.BodyXS
                                    color: GlobalValues.defaultDisabledTextColor
                                    text: "of your books finished"
                                    wrapMode: Text.Wrap
                                }
                            }

                            // Top-right: Books finished
                            Column {
                                width: parent.halfW
                                spacing: Global.dp(4)

                                Item {
                                    width: parent.width
                                    height: donut.height

                                    StyledText {
                                        anchors.centerIn: parent
                                        width: parent.width
                                        horizontalAlignment: Text.AlignHCenter
                                        styledFont: FontStyles.Heading2
                                        color: GlobalValues.defaultTextColor
                                        elide: Text.ElideRight
                                        text: (tab.ov.booksFinished || 0) + ""
                                    }
                                }

                                StyledText {
                                    width: parent.width
                                    horizontalAlignment: Text.AlignHCenter
                                    styledFont: FontStyles.BodyXS
                                    color: GlobalValues.defaultDisabledTextColor
                                    text: "Books finished"
                                    wrapMode: Text.Wrap
                                }
                            }
                        }

                        // Bottom triangle apex: Lifetime reading centered
                        Column {
                            width: parent.width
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
                                color: GlobalValues.defaultDisabledTextColor
                                text: "Lifetime reading"
                                wrapMode: Text.Wrap
                            }
                        }
                    }
                }

                // ==================== RIGHT CARD: RESERVED EMPTY CARD ====================
                Rectangle {
                    x: bottomCardsRow.width - bottomCardsRow.cardW
                    y: 0
                    width: bottomCardsRow.cardW
                    height: bottomCardsRow.height
                    radius: Global.dp(12)
                    color: GlobalValues.defaultBackgroundColor
                    border.width: Math.max(1, Global.dp(2))
                    border.color: GlobalValues.defaultTextColor
                }
            }
        }
    }
}
