# What's new since `fork_update1`

*Current build: `v1.5.3-fork.34`*

- **Unified reading hours** — Streak's “Hours read this month/year” now uses the same completed-book extrapolation as the Completed tab, so the totals agree.
- **Fair period allocation** — estimated prior reading time follows the dates actually read, split proportionally when a book spans multiple months or years. In-progress books stay on recorded time, and incomplete data falls back safely to raw duration.
- **Single calculation path** — Completed and Streak now call the same reading-time helper, so future speed/progress fixes apply to both. Zero or invalid estimates fall back to recorded time.
- **Regression coverage** — added tests for same-period totals, cross-month and cross-year splitting, and safe fallback behavior.
- **Refreshed project docs** — tightened README with a fork-highlights summary, ASCII layout and data-flow graphs; moved guides into `docs/`, screenshots into `docs/images/`, and resolution history into `audit/resolution/`.
- **CI fix** — the upstream-URL tripwire no longer treats legitimate README upstream credits as an OTA regression.
- **New install bundle** — updated to `v1.5.3-fork.34`; the previous released bundle archive remains under `to_install/archive/`.
