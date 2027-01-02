pragma Singleton
import QtQuick

/* English date labels and duration formatting helpers. */
QtObject {
    readonly property var monthsShort: [
        "Jan", "Feb", "Mar", "Apr", "May", "Jun",
        "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"
    ]

    readonly property var monthsFull: [
        "January", "February", "March", "April", "May", "June", "July",
        "August", "September", "October", "November", "December"
    ]

    readonly property var weekdaysShort: [
        "Mon", "Tue", "Wed", "Thu", "Fri", "Sat", "Sun"
    ]

    // Reading time "1h 05m" / "12 min" / "< 1m"
    function fmtHM(secs) {
        var s = secs || 0;
        if (s > 0 && s < 60)
            return "< 1m";
        var h = Math.floor(s / 3600);
        var m = Math.floor((s % 3600) / 60);
        if (h > 0)
            return h + "h " + (m < 10 ? "0" : "") + m + "m";
        return m + " min";
    }
}
