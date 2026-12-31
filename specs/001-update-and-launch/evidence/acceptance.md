# Acceptance status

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
