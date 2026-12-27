import QtQuick 2.0
import Sailfish.Silica 1.0
import "pages"

ApplicationWindow {
    id: app

    initialPage: Component { MapPage { } }
    cover: Qt.resolvedUrl("cover/CoverPage.qml")
    allowedOrientations: Orientation.Portrait
    _defaultPageOrientations: Orientation.Portrait

    // Goes back to the map, at the bottom of the stack, whatever page was open.
    function showMap() {
        pageStack.completeAnimation()
        if (pageStack.depth > 1)
            pageStack.pop(pageStack.find(function(page) { return page.objectName === "mapPage" }),
                          PageStackAction.Immediate)
    }

    // Links to places opened in other apps.
    Connections {
        target: links
        onActivated: app.activate()
        onPointShown: app.showMap()
        onSearchRequested: {
            app.showMap()
            pageStack.push(Qt.resolvedUrl("pages/SearchPage.qml"), { initialQuery: query },
                           PageStackAction.Immediate)
        }
    }
}
