# Acceptance status

## Direct game data revision, 2027-01-01

This revision replaces the in-place updater in commit 93ad1ad. The implementation is under validation on the feature branch. The results below supersede the older acceptance table for the new workflow.

| Host | CTest | Live official archive and runtime | UI replay |
| --- | --- | --- | --- |
| NixOS x86-64, Qt 6.12.0 | 7/7 core, 33/33 desktop in 90.01 s | v0.5.0 Linux x86-64, 182 entries | GNOME 51.1 Wayland, 100% and 150% |
| Windows 11 24H2 x64, Qt 6.9.3 | 34/34 desktop in 90.07 s | v0.5.0 Windows x64, 198 entries | Windows plugin, 100% and 150% |
| macOS 27.2.1 arm64, Qt 6.12.1 | 33/33 desktop in 90.31 s | v0.5.0 universal, 206 entries | Cocoa, 100% and 150% |

The full runs include the ten-second progress test and two 45-second inspection scenarios. Targeted reruns followed changes to the dialogs, settings and transfer tests. The [live release evidence](update.md), [launch traces](current.md), [timing](warnings.md), [storage](storage.md), [transfers](transfer.md) and [UI comparison](ui.md) describe the boundaries of each check.

| Criterion | Current evidence and gaps |
| --- | --- |
| SC-001 | One observed Linux game handoff on repeat. All hosts installed and reinspected a real release in isolation. Real first-run and upgrade handoffs remain to be checked across hosts. |
| SC-002 | Controlled progress passed on three hosts. Linux first advance was 102 ms. |
| SC-003 | The unresolved lookup warning appeared at 29,829 ms in the recorded Linux run. The player walkthrough is deferred. |
| SC-004 | Synthetic failure, rollback and recovery suites passed. No incomplete game launch was observed. |
| SC-005 | Linux checked 405 real required paths. PC, PS2, mixed maps, modified and missing assets have automated coverage. Real PS2 overlay runs remain open. |
| SC-006 | All hosts verified a release without a bundled release catalog. Synthetic v8.9.0 to v8.10.0 upgrades passed. |
| SC-007 | Linux direct and launcher startup traces matched for the observed game inputs. Windows and macOS direct game comparisons remain open. |
| SC-008 | Synthetic base-only and manual folders preserved overlapping files. Full real-media combinations remain open. |
| SC-009 | Transaction tests covered interrupted writes, rollback and changed destinations. Physical power loss was not tested. |
| SC-010 | Candidate, reset, picker cancellation and stale session tests passed. Native first-use review remains open. |
| SC-011 | Simulated users, isolated roots, migration, protected destinations and package ownership passed. Two real accounts and physical volume interruption remain open. |
| SC-012 | Three packages, two architectures, offline selection, reimport and separate trust were checked with synthetic releases. |
| SC-013 | Missing executable repair, digest substitution, quarantine, retry and locked evidence passed in fixtures. Real keyring lock and reconnect remain open. |
| SC-014 | The 45-second checks passed on all hosts. The inactivity threshold has boundary tests. |
| SC-015 | Manual decoys and personal files stayed outside managed transfers. Native modded gameplay and source relocation still need review. |
| SC-016 | Windows and macOS exported real standalone payloads and launched them without SDK paths. A separate clean machine and a distributable non-Nix Linux payload remain open. |

See the [current validation checks](https://github.com/Almamu/sa_modern_launcher/pull/1/checks) for this revision. The earlier validation below applies only to the old launcher.

## Historical in-place launcher

Partial validation on 2026-12-31. The Linux and macOS core-only builds each passed 4 tests.
The desktop builds passed 17 tests each on NixOS x86-64 and macOS 27.2.1 arm64, and 18 on Windows 11
24H2 x64. The additional Windows test exercises native file handles.
The [UI record](ui.md) indexes 150 captures at 100% and 150% scale.

| Criterion | Observed result | Remaining evidence |
| --- | --- | --- |
| SC-001 | One observed handoff for both [current](current.md) and [updated](update.md) Linux, Windows and macOS copies. Repeat inspection selected direct launch. | No further automated handoff checks pending |
| SC-002 | The [ten-second fixture](update.md) advanced at 102 ms on Linux, 100 ms on Windows and 103 ms on macOS. | [Visual appearance approved by Almamu](ui.md#client-area-comparison-on-2026-12-31). Physical desktop checks remain open. |
| SC-003 | [Warnings](warnings.md) met the 30-second limit on all three hosts. | Player comprehension deferred until five players are available |
| SC-004 | [Recovery](update.md), no-replace operations, disk budget checks and sampled file preservation passed. | Physical failure testing |
| SC-005 | PC-only and 103 protected PS2 destinations passed inspection. PLAYER.IMG, CUTSCENE.IMG and PLANTS.DAT passed separately. Mixed GTA_INT.IMG, altered data/gta.dat and invalid checksums were rejected. | Independently confirm the PC disc region |

The Linux live runs used Xvfb and steam-run. One intermediate game process
reached the loader's ready state and exited because SDL could not open X11.
With the virtual display configured, the repeat and fresh upgrade ran until
the harness stopped them. The initial Windows inspection exceeded the deadline.
After the Windows hashing change the complete check took 16.7 seconds.
The game runs establish handoff, with no full gameplay assessment.

See the [facilitator instructions](warnings.md#facilitator-instructions) and [answer sheet](player.txt).
On 2026-12-31 Almamu reported that the project has no player group yet.
The walkthrough is a follow-up. No player responses or comprehension score exist.
The CI matrix has been authored
but has not run remotely. Link completed evidence in the PR to develop.

## PC media identification

The source DVD image measured 4,215,537,664 bytes with SHA-1
`2323df82c43d0871d5150a6b8347b4b8c451e023`. Its English readme reports V1.00
and lists US and Canadian support. The installer lists English and Spanish.
These observations support a North American edition. An independent US
reference is still needed. This disc identifier is for provenance only.
Runtime verification uses the catalog's SHA-256 digests.

## Constitution 5.0 baseline before implementation

2027-01-01 on Linux x86-64, GCC 16.2.0, CMake 4.5.0, Qt 6.12.0 and
libarchive 3.8.10. CTest passed 4/4 in build/core and 17/17 in build/desktop
(40.35 s). No baseline failures. These results cover the previous in-place
launcher only. The Windows and macOS SSH hosts responded to hostname probes.
