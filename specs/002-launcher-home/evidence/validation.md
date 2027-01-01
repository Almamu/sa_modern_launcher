# Launcher home validation

The feature branch implements the two approved UI revisions. Almamu approved states 01–23 and 24–34 on 2027-01-01. The [capture index](captures.md) maps each state to both scales on each platform. The client images use synthetic state and the actual Qt widgets. The review records distinguish automated checks, visual observations and remaining physical desktop checks.

## Test results

| Environment | Core-only | Desktop | Staged distribution checks |
| --- | --- | --- | --- |
| [Linux GNOME](gnome.md) | 8 passed | 38 passed | [Debian storage matrix](linux-storage.md) passed 12 checks across portable, installed and package-managed builds. |
| [macOS](macos.md) | 8 passed | 38 passed | Portable signature and startup passed. Both installed variants passed startup, storage and exported payload checks. |
| [Windows](windows.md) | Included in desktop | 39 passed including Windows files | Portable, installed and package-managed startup passed. Both installed variants passed storage and exported payload checks. |

The NixOS Release build used GCC 16.2.0, CMake 4.5.0, Qt 6.12.0 and libarchive 3.8.10. The locally staged Nix binary needs the development library paths after installation. The independent clean Linux deployment checks used Debian and its system libraries. The [baseline](baseline.md) predates the new tests. The three Linux checkpoints passed 3/3, 5/5 and 8/8 respectively. For repeatable commands see the [quickstart](../quickstart.md).

## Success criteria

| Criterion | Evidence |
| --- | --- |
| SC-001 | One Play for the default and three actions for a different version. The native replays exercised control activation. The [default path](us1.md) and [switch tests](us2.md) check the corresponding runtime behavior with safety prompts counted separately. |
| SC-002 | The delayed-response tests reordered 20 selections including a build change. No stale notes or unintended starts were accepted. Native keyboard replay and the process probe checked matching notes. |
| SC-003 | Opening, importing, refreshing, switching settings and cancelling never granted a launch claim. A successful attempt handed off once. Installed reuse transferred zero game archive bytes. See [recovery and retry](us3.md). |
| SC-004 | Both trusted revisions and the earlier release stayed usable through switches. The fixture compared hashes of player assets, saves, settings and mods before and after the operations. |
| SC-005 | All 204 state, platform and scale combinations were compared with the guides. Keyboard and focus checks passed. The captures show client areas. The three platform records document regional formatting, dark themes, popup composition and limits of automated input. |
| SC-006 | All 100-archive process probes met the 2,000 ms startup, 200 ms selection and 1,000 ms cached notes limits with zero redundant game transfer. |

### Recorded 100-archive runs

Each process loads the home window with synthetic evidence, activates Settings through the event loop, then commits 20 alternating versions. The selection interval includes rendering the matching cached notes. These are sample measurements using small fixture executables and a normal OS cache. Large real collections can take longer to verify in the background.

| Platform | First / repeat Settings | Slowest selection including notes | Archive bytes on disk |
| --- | ---: | ---: | ---: |
| Linux Qt offscreen | 118 / 119 ms | 4 ms | 455,416 |
| macOS Cocoa | 194 / 193 ms | 7 ms | 388,292 |
| Windows Qt native | 362 / 93 ms | 32 ms | 771,260 |

### Review limits

Synthetic packages and a native recorder replaced proprietary game data and the game executable. Linux isolation used two user namespaces. Windows and macOS used isolated fixture profiles and simulated destination identity. Separate interactive OS logins, physical pointer grabs, OS-owned title bars and real-game play remain manual acceptance checks. A maintainer can inspect the captures in the feature PR before merging. No launcher release or tag is part of this feature.
