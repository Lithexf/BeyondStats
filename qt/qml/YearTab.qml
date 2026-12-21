import QtQuick
import com.pocketbook.controls
import "."

Item {
    id: tab

    property var yb: ({ months: [], total: 0 })
    property int yearNum: new Date().getFullYear()
    property int thisYear: new Date().getFullYear()
    property int thisMonth: new Date().getMonth() + 1
    readonly property int monthCount: Math.max(
        1, yearNum === thisYear ? thisMonth : 12)
    readonly property bool hasError: stats.lastError !== ""
    readonly property var monthNames: Tr.monthsShort
    readonly property var monthNamesFull: Tr.monthsFull

    signal monthSelected(string title, var books)

    function openMonth(idx) {
        var books = ((yb.months || [])[idx]) || [];
        if (books.length === 0)
            return;
        var title = monthNamesFull[idx] + " " + yearNum + "  ·  "
                    + books.length + (books.length === 1
                        ? Tr.t(" Buch", " book") : Tr.t(" Bücher", " books"));
        monthSelected(title, books);
    }
    readonly property real sideMargin: GlobalValues.defaultViewSideMargin

    readonly property int maxCount: {
        var mx = 1;
        var ms = yb.months || [];
        for (var i = 0; i < ms.length; i++)
            if ((ms[i] || []).length > mx)
                mx = ms[i].length;
        return mx;
    }

    function shiftYear(delta) {
        var next = yearNum + delta;
        if (next < 2015 || next > thisYear)
            return;
        yearNum = next;
        refresh();
    }

    function refresh() {
        var now = new Date();
        thisYear = now.getFullYear();
        thisMonth = now.getMonth() + 1;
        var data = stats.yearBooks(yearNum);
        if (data && typeof data === "object" && data.months)
            yb = data;
    }

    Component.onCompleted: refresh()
    onVisibleChanged: if (visible) refresh()

    Connections {
        target: stats
        function onDataChanged() {
            if (tab.visible)
                tab.refresh();
        }
    }

    Column {
        id: header

        anchors.top: parent.top
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.leftMargin: tab.sideMargin
        anchors.rightMargin: tab.sideMargin
        spacing: Global.dp(10)

        Item {
            width: parent.width
            height: GlobalValues.defaultListItemHeight

            StyledText {
                anchors.verticalCenter: parent.verticalCenter
                anchors.left: parent.left
                styledFont: FontStyles.Heading3
                color: GlobalValues.defaultTextColor
                opacity: tab.yearNum > 2015 ? 1.0 : 0.3
                text: "‹"
            }

            Row {
                anchors.centerIn: parent
                spacing: Global.dp(12)

                StyledText {
                    styledFont: FontStyles.Heading1
                    color: GlobalValues.defaultTextColor
                    text: tab.yb.total || 0
                }

                StyledText {
                    anchors.verticalCenter: parent.verticalCenter
                    styledFont: FontStyles.Body
                    color: GlobalValues.defaultDisabledTextColor
                    text: Tr.t("Bücher beendet in ", "Books finished in ") + tab.yearNum
                }
            }

            StyledText {
                anchors.verticalCenter: parent.verticalCenter
                anchors.right: parent.right
                styledFont: FontStyles.Heading3
                color: GlobalValues.defaultTextColor
                opacity: tab.yearNum < tab.thisYear ? 1.0 : 0.3
                text: "›"
            }

            MouseArea {
                anchors.left: parent.left
                anchors.top: parent.top
                anchors.bottom: parent.bottom
                width: parent.width / 3
                enabled: tab.yearNum > 2015
                onClicked: tab.shiftYear(-1)
            }

            MouseArea {
                anchors.right: parent.right
                anchors.top: parent.top
                anchors.bottom: parent.bottom
                width: parent.width / 3
                enabled: tab.yearNum < tab.thisYear
                onClicked: tab.shiftYear(1)
            }
        }

        Rectangle {
            width: parent.width
            height: GlobalValues.defaultSolidSeparatorThickness
            color: GlobalValues.defaultBorderColor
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

    // Month rows: height adapts so everything is visible without scrolling
    Item {
        id: rowsArea
        visible: !tab.hasError

        anchors.top: header.bottom
        anchors.topMargin: Global.dp(10)
        anchors.bottom: parent.bottom
        anchors.bottomMargin: Global.dp(14)
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.leftMargin: tab.sideMargin
        anchors.rightMargin: tab.sideMargin

        readonly property real rowH: height / Math.max(1, tab.monthCount)
        readonly property real barH: Math.max(
            Global.dp(8), Math.min(Global.dp(44), rowH - Global.dp(8)))

        Repeater {
            model: tab.monthCount

            Item {
                required property int index

                readonly property var books:
                    ((tab.yb.months || [])[index]) || []

                x: 0
                y: index * rowsArea.rowH
                width: rowsArea.width
                height: rowsArea.rowH

                StyledText {
                    id: monthLabel
                    anchors.verticalCenter: parent.verticalCenter
                    anchors.left: parent.left
                    width: Global.dp(52)
                    styledFont: FontStyles.BodyS
                    color: GlobalValues.defaultDisabledTextColor
                    text: tab.monthNames[index]
                }

                Rectangle {
                    anchors.left: monthLabel.right
                    anchors.right: parent.right
                    anchors.verticalCenter: parent.verticalCenter
                    height: rowsArea.barH
                    radius: Global.dp(6)
                    color: "#eeeeee"
                }

                Rectangle {
                    visible: books.length > 0
                    anchors.left: monthLabel.right
                    anchors.verticalCenter: parent.verticalCenter
                    width: (parent.width - monthLabel.width)
                           * books.length / tab.maxCount
                    height: rowsArea.barH
                    radius: Global.dp(6)
                    color: "#c4c4c4"
                }

                Row {
                    anchors.left: monthLabel.right
                    anchors.leftMargin: Global.dp(6)
                    anchors.right: parent.right
                    anchors.rightMargin: Global.dp(6)
                    anchors.verticalCenter: parent.verticalCenter
                    height: Math.max(Global.dp(4), rowsArea.barH - Global.dp(6))
                    spacing: Global.dp(4)
                    clip: true

                    Repeater {
                        model: books

                        Item {
                            required property var modelData

                            width: height * 0.7
                            height: parent.height

                            Image {
                                id: mini
                                readonly property string coverUrl: modelData.coverUrl || ""
                                anchors.fill: parent
                                source: coverUrl !== ""
                                        ? (stats.inverted
                                           ? "image://inverted-cover/" + encodeURIComponent(coverUrl)
                                           : coverUrl)
                                        : ""
                                visible: coverUrl !== "" && status === Image.Ready
                                fillMode: Image.PreserveAspectCrop
                            }

                            Rectangle {
                                visible: !mini.visible
                                anchors.fill: parent
                                color: GlobalValues.defaultBackgroundColor
                                border.width: 1
                                border.color: GlobalValues.defaultTextColor

                                StyledText {
                                    anchors.centerIn: parent
                                    styledFont: FontStyles.BodyXS
                                    color: GlobalValues.defaultTextColor
                                    text: (modelData.title || "?").charAt(0)
                                }
                            }
                        }
                    }
                }

                MouseArea {
                    anchors.fill: parent
                    enabled: books.length > 0
                    onClicked: tab.openMonth(index)
                }
            }
        }
    }
}
