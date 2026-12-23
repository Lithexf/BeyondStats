import QtQuick
import com.pocketbook.controls
import "."

Item {
    id: tab

    property var books: []
    readonly property bool hasError: stats.lastError !== ""
    readonly property real sideMargin: GlobalValues.defaultViewSideMargin
    readonly property real gap: Global.dp(16)
    readonly property int columns: width >= Global.dp(600) ? 6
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
            text: Tr.t("Noch keine Bücher beendet",
                       "No completed books yet")
        }

        StyledText {
            width: parent.width
            horizontalAlignment: Text.AlignHCenter
            styledFont: FontStyles.BodyS
            color: GlobalValues.defaultDisabledTextColor
            wrapMode: Text.Wrap
            text: Tr.t("Markiere ein Buch in der Bibliothek als gelesen, um es hier zu sehen.",
                       "Mark a book as read in the library to see it here.")
        }
    }

    Flickable {
        id: scroller
        visible: !tab.hasError && tab.books.length > 0
        anchors.fill: parent
        contentWidth: width
        contentHeight: grid.height + Global.dp(32)
        clip: true
        boundsBehavior: Flickable.StopAtBounds

        Grid {
            id: grid
            anchors.top: parent.top
            anchors.left: parent.left
            anchors.leftMargin: tab.sideMargin
            anchors.topMargin: Global.dp(18)
            width: parent.width - 2 * tab.sideMargin
            columns: tab.columns
            columnSpacing: tab.gap
            rowSpacing: Global.dp(22)

            Repeater {
                model: tab.books

                Item {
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
                            sourceSize: Qt.size(Math.ceil(width), Math.ceil(height))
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
    }
}
