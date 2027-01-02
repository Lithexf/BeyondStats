import QtQuick
import com.pocketbook.controls
import "."

Item {
    id: tab

    property var books: []
    readonly property bool hasError: stats.lastError !== ""
    readonly property real sideMargin: GlobalValues.defaultViewSideMargin
    readonly property real gap: Global.dp(16)
    readonly property int columns: width >= Global.dp(650) ? 6
                                      : width >= Global.dp(430) ? 4 : 3
    readonly property real cellWidth:
        Math.max(1, (width - 2 * sideMargin - (columns - 1) * gap) / columns)
    readonly property real coverHeight: cellWidth * 1.42
    signal bookSelected(var book)

    function refresh() {
        var b = stats.completedBooks();
        if (stats.lastError === "")
            books = b;
    }

    function shortTitle(title) {
        var text = (title || "").trim();
        if (text === "")
            return "";
        var words = text.split(/\s+/);
        if (words.length <= 3)
            return text;
        return words.slice(0, 3).join(" ") + "…";
    }

    function pageBy(delta) {
        if (!shelfGrid.visible || shelfGrid.contentHeight <= shelfGrid.height)
            return;
        var maxY = Math.max(0, shelfGrid.contentHeight - shelfGrid.height);
        var step = Math.max(shelfGrid.cellHeight, shelfGrid.height - shelfGrid.cellHeight);
        shelfGrid.contentY = Math.max(0, Math.min(maxY, shelfGrid.contentY + delta * step));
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

    Column {
        visible: !tab.hasError && tab.books.length === 0
        anchors.centerIn: parent
        width: parent.width - 2 * tab.sideMargin
        spacing: Global.dp(8)

        StyledText {
            width: parent.width
            horizontalAlignment: Text.AlignHCenter
            styledFont: FontStyles.Heading4
            color: GlobalValues.defaultTextColor
            wrapMode: Text.Wrap
            text: "No completed books yet"
        }

        StyledText {
            width: parent.width
            horizontalAlignment: Text.AlignHCenter
            styledFont: FontStyles.BodyS
            color: GlobalValues.defaultDisabledTextColor
            wrapMode: Text.Wrap
            text: "Mark a book as read in the library to see it here."
        }
    }

    StyledText {
        id: completedHeader
        visible: !tab.hasError && tab.books.length > 0
        anchors.top: parent.top
        anchors.topMargin: Global.dp(14)
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.leftMargin: tab.sideMargin
        anchors.rightMargin: tab.sideMargin
        styledFont: FontStyles.Heading2
        color: GlobalValues.defaultTextColor
        elide: Text.ElideRight
        text: tab.books.length + (tab.books.length === 1
                                  ? " completed book" : " completed books")
    }

    GridView {
        id: shelfGrid
        visible: !tab.hasError && tab.books.length > 0
        anchors.top: completedHeader.bottom
        anchors.topMargin: Global.dp(10)
        anchors.bottom: parent.bottom
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.leftMargin: tab.sideMargin
        anchors.rightMargin: Math.max(0, tab.sideMargin - tab.gap)
        topMargin: Global.dp(4)
        bottomMargin: Global.dp(24)
        cellWidth: tab.cellWidth + tab.gap
        cellHeight: tab.coverHeight + Global.dp(54) + Global.dp(22)
        clip: true
        boundsBehavior: Flickable.StopAtBounds
        cacheBuffer: Math.max(0, Math.round(height))
        model: tab.books

        delegate: Item {
            required property var modelData
            width: tab.cellWidth
            height: tab.coverHeight + Global.dp(54)

            Item {
                id: coverBox
                width: parent.width
                height: tab.coverHeight

                Image {
                    id: coverImage
                    readonly property string coverUrl: modelData.coverUrl || ""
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
                    visible: !coverImage.visible
                    anchors.fill: parent
                    color: "transparent"
                    border.width: Global.dp(1)
                    border.color: GlobalValues.defaultBorderColor

                    StyledText {
                        anchors.centerIn: parent
                        styledFont: FontStyles.Heading2
                        color: GlobalValues.defaultDisabledTextColor
                        text: (modelData.title || "?").charAt(0)
                    }
                }
            }

            StyledText {
                anchors.top: coverBox.bottom
                anchors.topMargin: Global.dp(6)
                width: coverBox.width
                styledFont: FontStyles.BodyXS
                color: GlobalValues.defaultTextColor
                horizontalAlignment: Text.AlignHCenter
                wrapMode: Text.Wrap
                maximumLineCount: 2
                elide: Text.ElideRight
                text: tab.shortTitle(modelData.title)
            }

            MouseArea {
                anchors.fill: parent
                onClicked: tab.bookSelected(modelData)
            }
        }
    }
}
