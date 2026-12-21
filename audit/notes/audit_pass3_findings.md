# Audit pass 3 — working notes

Read-only at b6226f3 (main, 54 commits, BeyondStats v1.5.4-fork.54). Prior
AUDIT_REPORT_2 findings: AUD-101/102 fixed by unified hours; AUD-103 open;
AUD-104/105/106/107 open; AUD-108 dead modules; AUD-109 N+1 persists; AUD-110
release notes still v1.3.2; AUD-111 tracked artifacts.

Rebrand review:
- Old-brand string search outside audit/to_install/vendor leaves only upstream
  credit/reference and compatibility migration literals. Source/tests/docs
  broadly rebranded; C/QML/InkView display strings BeyondStats.
- `packaging/BeyondStats.app` lines 10-22 silently moves legacy data dir and
  db/wal/shm with `|| :`; partial/existing-destination failures ignored.
- Old `applications/BetterStats.app`, `applications/betterstats/` and
  `betterstats-handler.app` are not removed by launcher/autostart; new autostart
  owns only `beyondstats-handler.app`. Old hook can run old daemon (AUD-112).
- `src/app_icons.c` patches/adds only `U_beyondstats`; no JSON remove of old
  `U_betterstats`, old BMPs untouched (AUD-113).
- New OTA package layout incompatible with old installed updater; README
  doesn't document mandatory manual upgrade; GitHub releases still old names.
- New Streak allocation `src/stats_model.c` calls full `enrich_finished_book`
  + two period SUM statements per finished book on each `bs_load_year`;
  Qt refresh synchronous/dataChanged → performance regression (AUD-116).
- Tests cover allocation arithmetic and successful launcher migration only;
  no upgrade fixture for legacy handler/icon/WAL failure.

No code/source files modified; only audit/* documents written. Tests not run
during read-only audit; last CI observed from prior session run 50876819954.
