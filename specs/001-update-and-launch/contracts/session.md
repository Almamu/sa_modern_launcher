# Core, presentation and adapter contract

## Dependency direction

The core exports value types and one transition operation. Given current session state
and an input, it returns the next state, an immutable snapshot and zero or more requested
effects. It imports only the C++ standard library. The runner executes effects through
adapters and posts typed results back to one serialized queue. The presenter sees only
snapshots and submits allowed commands. Only the composition root wires concrete services.

| Input or effect | Required values and result |
| --- | --- |
| Start | Host, distribution and saved profile. Resolve roots before an attempt. |
| Retry | Accepted only in a waiting state. Invalidate previous work and clear transient progress. |
| PlayInstalled | Only S07/S08, V19–V21, V20a or V21a. Revalidate the exact copy, then request one launch or emit a blocker. |
| Close | Latch before dispatch of any further launch, abort outstanding transfer, settle mutation safely. |
| Inspect / Recover | Return inventory, evidence and independent playability, or a typed problem with context. |
| VerifyPackage / Repair | Pinned identity, retained package observations and missing managed entries. Reuse verified bytes or return a typed failure. |
| ValidateSource | Inspect the selected folder in place. Return identity, required asset status and edition observations without writes. |
| Lookup / Fetch | Return release metadata, transfer observations and verified staged file, or a typed failure. |
| Apply / Verify / Commit / Restore | Return transaction identity and completed step or actionable failure. |
| Discover / Select | Candidate identities, host defaults and explicit selection. Return a validated source or request V03/V04. |
| OpenSettings / Reset / Save / Cancel | Suspend handoff, validate a draft, persist only on Save, recheck after returning. |
| Import / Verify / Retrieve | Transfer ID, identities and independent evidence. Retrieve only the original official package. Never log credentials. |
| ExportArchives / ExportPortable | Selection or complete export, destination, space estimate, confirmation, progress and verified publication. Never switch modes. |
| Migrate | Portable source, automatically resolved installed destinations, explicit confirmation and durable outcome. |
| Launch | Accept a single-use attempt token and validated launch descriptor. Return started or rejected. |

Stamp results with attempt and operation IDs. Ignore stale, duplicate and out-of-order
events. The runner must check cancellation at the point of launch and consume each token
once. Distinguish a refused start from a game that exits after handoff. Retry never
replays a successful launch. Use monotonic time for the 30-second release lookup.
Stop the lookup and invalidate late network completions without cancelling local
work. If local inspection is pending, show V17. Restart the separate 30-second
download inactivity timer only when bytes arrive. A stall triggers V23. Local
verification, migration, repair and extraction have no fixed timeout. Keep close,
cancel and settings responsive while workers run.

## Shared presentation

Follow the [ordered decision table](../spec.md#ordered-decisions-and-deadlines).
V17 supersedes S09b. S21b identifies another launcher and
S21c identifies unverified recovery. These variants retain Retry and Close only.
Never claim restoration or a missing file without evidence.

Include operation (first install, update or repair), optional installed
and target versions, source, data and runtime display paths, affected file and
space shortfall in snapshot parameters as applicable. Never invent an installed
version. First-install failures cannot offer Play installed or assert rollback
to a working copy. A matching relative name in two trees produces no event.

Map each semantic result to [the visual guide](../spec.md#ui-review-and-acceptance-criteria)
once. Use the same presenter for live sessions and scripted previews.

| Result | Guide | Actions |
| --- | --- | --- |
| Downloading known/unknown size, installing, verifying, starting | S02–S06 | Close |
| Remote unavailable, local version unknown with playable files | S07–S08 | Retry, Play installed, Close |
| Check blocked, missing game, incompatible package | S09–S11 | Retry, Close |
| Transfer, integrity, permission, space, collision, unsafe path, install, start failure | S12–S19 respectively | Retry, Close |
| Repair from verified package | S20b | Close safely |
| Restoring | S20 | Close safely |
| Recovery blocked, launch conflict | S21–S22 | Retry, Close |
| Startup, source selection and settings | V01–V05, V25 | Settings, native browse, select, save, reset or cancel as shown. No installed destination picker |
| Portable to installed | V06–V08 | Confirm copy and switch, retry or cancel |
| Package sharing and verification | V09–V16 | Select, import, export, verify independently, check online or cancel |
| Pending lookup outcome and offline installation | V17–V18 | Close safely, no play yet |
| Offline completion or intact runtime without usable package | V19–V21, V20a, V21a | Explicit play, retry or retrieve as applicable, exit |
| Unsafe repair, stall or unwritable portable folder | V22–V24 | Retrieve, retry, import or settings where offered, exit |
| Independent portable copy | V26–V28 | Browse, export, cancel or retry. Preserve installed mode |

Use localized message templates and escaped plain text for paths, amounts and versions.
Render percentages only with a positive known total. Never infer installation success
from a full bar. The platform policy supplies button ordering, Exit/Quit wording,
window decoration, keyboard conventions and focus per the spec. Use the outlined initial action in each guide. Actions emit commands only. No UI handler compares versions, touches game files,
chooses assets or spawns a process.

## Contract tests

Drive the core without Qt through all rows, including late timeouts, double clicks and
close during verification. Replay identical snapshots through all three presentation
policies for UI 01, UI 02, [UI 03](../ui/review.html?install) and [UI 04](../ui/storage.html). Assert the action set is unchanged, only ordering and labels vary. Reject
commands outside the advertised set in the core even if a view submits them.


Exercise settings during a fast startup, including Ctrl+, or Command+, before
dispatch. Native chooser cancellation restores field focus. Ignore stale picker
replies. Escape cancels the draft. Require fresh validation after return. Apply
UI 04 over superseded S01, S09b and first-install S09. Apply
[UI 05](../ui/direct.html) last. Retire S04b. Pass lookup outcome and observed
failure reason independently. V22/V22a require a proven missing runtime file.
Use V22b/V22c for insufficient proof. Only failed lookups use V20a/V21a/V22a/V22c. Replay both scales.
