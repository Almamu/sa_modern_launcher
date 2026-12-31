# Core, presentation and adapter contract

## Dependency direction

The core exports value types and one transition operation. Given current session state
and an input, it returns the next state, an immutable snapshot and zero or more requested
effects. It imports only the C++ standard library. The runner executes effects through
adapters and posts typed results back to one serialized queue. The presenter sees only
snapshots and submits allowed commands. Only the composition root wires concrete services.

| Input or effect | Required values and result |
| --- | --- |
| Start | Captured root and host. Emit one initial attempt. |
| Retry | Accepted only in a waiting state. Invalidate previous work and clear transient progress. |
| PlayInstalled | Only S07/S08. Revalidate the exact copy, then request one launch or emit a blocker. |
| Close | Latch before dispatch of any further launch, abort outstanding transfer, settle mutation safely. |
| Inspect / Recover | Return inventory, evidence and independent playability, or a typed problem with context. |
| Lookup / Fetch | Return release metadata, transfer observations and verified staged file, or a typed failure. |
| Apply / Verify / Commit / Restore | Return transaction identity and completed step or actionable failure. |
| Launch | Accept a single-use attempt token and validated launch descriptor. Return started or rejected. |

Stamp results with attempt and operation IDs. Ignore stale, duplicate and out-of-order
events. The runner must check cancellation at the point of launch and consume each token
once. Distinguish a refused start from a game that exits after handoff. Retry never
replays a successful launch. Use a monotonic 30-second check deadline independent of
network activity. Keep a responsive event loop while inspecting files. If local checks
are incomplete at timeout, warn with play blocked until a fresh successful check.

## Shared presentation

Follow the [ordered decision table](../spec.md#edition-and-update-decisions).
S09b reports an unfinished local inspection. S21b identifies another launcher and
S21c identifies unverified recovery. These variants retain Retry and Close only.
Never claim restoration or a missing file without evidence.

Map each semantic result to [the visual guide](../spec.md#ui-review-and-acceptance-criteria)
once. Use the same presenter for live sessions and scripted previews.

| Result | Guide | Actions |
| --- | --- | --- |
| Checking, downloading known/unknown size, installing, verifying, starting | S01–S06 | Close |
| Remote unavailable, local version unknown with playable files | S07–S08 | Retry, Play installed, Close |
| Check blocked, missing game, incompatible package | S09–S11 | Retry, Close |
| Transfer, integrity, permission, space, collision, unsafe path, install, start failure | S12–S19 respectively | Retry, Close |
| Restoring | S20 | Close safely |
| Recovery blocked, launch conflict | S21–S22 | Retry, Close |

Use localized message templates and escaped plain text for paths, amounts and versions.
Render percentages only with a positive known total. Never infer installation success
from a full bar. The platform policy supplies button ordering, Exit/Quit wording,
window decoration, keyboard conventions and focus per the spec. Retry receives initial
focus. Actions emit commands only. No UI handler compares versions, touches game files,
chooses assets or spawns a process.

## Contract tests

Drive the core without Qt through all rows, including late timeouts, double clicks and
close during verification. Replay identical snapshots through all three presentation
policies. Assert the action set is unchanged, only ordering and labels vary. Reject
commands outside the advertised set in the core even if a view submits them.
