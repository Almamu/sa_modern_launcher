# Warning checkpoint

On NixOS x86-64 a disposable v0.5.0 copy with an unreachable process-local
proxy reached S07 in 4,436 ms. Moving the executable aside before explicit play
blocked handoff. A fresh disconnected check without that file reached S09.
After restoring the file and connectivity the official lookup found a player
asset. The isolated stalled-worker test delivered S09b at 29,829 ms and
rejected the late start. This is separate from measuring human comprehension.

For the walkthrough use the [quickstart](../quickstart.md) on disposable
installations. Show each player a failed check with a playable copy, then a
blocked copy. Ask what was verified, what actions are available and what
they would do next. Record unaided answers before revealing the intended
choices. Verify Retry after reconnecting and test Close and Play installed
in separate runs. Require at least four of five correct responses.

On Windows 11 24H2 x64 the full offline fixture reached S07 at 19,009 ms
with v0.5.0. It blocked explicit play after the executable was moved, reached
S09 on a new offline check, restored the executable and found a compatible
release after reconnecting. The stalled-worker test reached S09b at 29,800 ms.

On macOS 27.2.1 arm64, v0.5.0 reached S07 after 2,064 ms with the offline
proxy. The fixture removed the executable from its expected location,
confirmed explicit play was blocked, checked S09, restored the executable
and completed the reconnected lookup. The stalled-worker test reached S09b
at 29,801 ms.

## Player walkthrough record

Deferred on 2026-12-31 until five players are available. The measurements
above cover warning behavior and timing. Comprehension remains unmeasured.

Use the [walkthrough](../quickstart.md#live-smoke-test) without coaching.
Record the player's explanation of version uncertainty and available actions
before scoring. A pass requires both parts. Leave unobserved results blank.

| Participant | OS and scale | Unaided explanation | Choices identified | Pass |
| --- | --- | --- | --- | --- |
| 1 | | | | |
| 2 | | | | |
| 3 | | | | |
| 4 | | | | |
| 5 | | | | |

### Facilitator instructions

Use five different players. Give each one a fresh [answer sheet](player.txt)
and the S07 and S09 images from the same platform and scale in the
[UI table](ui.md), named `1.png` and `2.png` in that order. Label the folder
with the platform and scale. Show only that folder to the player. Keep the
scoring notes and other responses private. For a live session, present the
two equivalent launcher states in order and record the answers verbatim.
Label each observation as live or screenshot-based.

Score after collecting both answers. In S07 the player should recognize that
currency is unknown, the installed copy can be played explicitly, and they
can retry or exit. In S09 the check is unresolved and play is unavailable.
They can restore the files and retry, or exit. Accept equivalent wording
and any safe choice. Count one pass only when both answers demonstrate
understanding. Record anonymized summaries above, including incorrect
answers. Four passes among five complete observations meet SC-003.

## UI 05 Linux synthetic results, 2027-01-01

Two 45-second inspections completed uninterrupted. A successful lookup produced
no warning. An unresolved lookup displayed V17 at 29,829 ms and completed in the
offline state despite a late success callback. Core uncertainty, warning rendering
and synthetic offline repair tests passed. The fixture removed the executable,
restored it from verified bytes, then changed it and rejected the subsequent scan.
Native reconnect, locked-service interactions and the five-player walkthrough
are separate from these tests.
