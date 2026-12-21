#ifndef BEYONDSTATS_APP_ICONS_H
#define BEYONDSTATS_APP_ICONS_H

#ifdef __cplusplus
extern "C" {
#endif

/* Install the embedded PocketBook launcher icons and register/repair the
 * U_beyondstats entry in system/config/desktop/view.json. Shared by the Qt
 * entry point and the Qt-free InkView --prepare path (including hard-float
 * devices where the Qt binary never runs). Returns 0 on success/no-op. */
int bs_icons_install(const char *root);

#ifdef __cplusplus
}
#endif

#endif
