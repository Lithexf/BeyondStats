# Raw Audit Notes — Qt/QML, InkView & Build System

Captured from read-only subagent `UI & Build Auditor` (`6e30b081`) for Phase 2 independent verification:

- **BUILD-01 [CRITICAL]**: Missing `packaging/BetterStats.app` breaks `make package` and `test_launcher.sh`.
- **INK-01 [HIGH]**: `ClearTimer`, `IvGetScreenModeInversion`, `IvSetAppCapability` missing from `inkview/hardfp_stubs.c` -> statically resolved to 0 on hardfp non-PIE ELF.
- **INK-02 [HIGH]**: `app.loaded_tab = -1` in `poll_data_changes()` bypasses `bs_*_free()` in `load_tab()` -> memory leak on every live DB reload.
- **INK-03 [HIGH]**: `SetClip(0, 0, app.width, app.content_height)` clips out bottom status panel before `DrawPanel()`.
- **INK-04 [HIGH]**: `draw_cover()` bitwise-inverts alpha bytes on 32-bit bitmaps + lacks `global.cfg` fallback + unguarded `<= 0` dimensions.
- **INK-05 [HIGH]**: Unchecked integer divisions by zero in `inkview/main.c` (`calendar_rows()`, `cell_h`, `row_h`, `app.current_month`).
- **QT-01 [HIGH]**: Non-atomic in-place truncation of `/mnt/ext1/system/config/desktop/view.json` in `qt/src/installer.cpp` + unchecked backup copy.
- **QT-02 [HIGH]**: `HoverHandler` + `MouseArea.onClicked` conflict breaks tap-to-select heatmap tooltip in `StreakTab.qml`.
- **QT-03 [HIGH]**: Blocking network/install I/O on Qt main thread + `processEvents()` re-entrancy hazard (no busy guard in C++ `checkForUpdates`/`automaticUpdate`).
- **QT-04 [HIGH]**: Silent `bs_error` swallowing in `StatsBridge` -> `CalendarTab` `ch = Infinity` and blank `StreakTab`.
- **QT-05 [HIGH]**: `Back`/`Escape` quits entire Qt app when settings/update/restart/day/month dialogs are open (`main.qml`).
- **UI-01 [HIGH]**: `stats.onDataChanged` only connected in `StreakTab.qml` (even when hidden), missing on Overview/Calendar/Year.
- **QT-06..15 [MEDIUM/LOW]**: `InvertedCoverProvider` empty URL warnings, `dayDialog`/`monthDialog` not modal over header/tabs, date rollover bugs (`CalendarTab`/`YearTab`/`StreakTab`), `YearTab` mini-covers overflow, `StreakTab` landscape overlap, Autostart error hidden when disable fails, misleading `updateError` translation for settings/restart failures, `isScreenInverted()` disk read every 2s, dead `currentBook()`, `PanelDialog` closeBox alignment, `StreakTab` eager 1,460 QML items.
- **INK-06..10 [MEDIUM/LOW]**: Single-slot `cached_cover` thrashing + negative caching, calendar/detail/overview hit-test & pagination bugs, `dp()` width-only scaling breaking PB1030/landscape + fixed `settings_layout` collision, `continue_automatic_update` timer not cleared on `EVT_EXIT`, `EVT_INIT` open error overwritten by `load_tab()`.
- **UI-02..03 / BUILD-02..04 / DOC-01 [MEDIUM/INFO]**: Qt vs InkView feature divergences, unpinned Docker/SDK + unused `zlib1g-dev`, `Makefile` macOS-only `shasum`/`/Volumes/PB710`/host `-lsqlite3`, outdated vendored `miniz 3.0.0` / `sqlite3 3.45.1`, `README.md` contradictions.
