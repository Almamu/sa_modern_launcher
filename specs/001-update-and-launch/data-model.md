# Data model and lifecycle

| Record | Fields and invariants |
| --- | --- |
| Session | Pinned source and authorized destination identities, host OS and supported CPU, attempt number, active operation, lookup deadline and last byte time, close request, launch latch. One writer per root. |
| Base source | Selected source, edition, required relative paths, optional PS2 groups and actual file observations. Clean, modified, missing and incompatible are distinct. |
| Release | Numeric version, tag, release and asset IDs, platform, architecture, exact asset name, byte count and checksum. Pin for the attempt. |
| Storage profile | Distribution, mode, owner, installation ID, relative portable roots or native per-user roots, settings revision. Working directory is discovery input only. |
| Preferences | Original source, optional portable subdirectory, compatible build and typed launch options. Separate saved and draft values. |
| Library entry | Release identity, immutable package bytes, sums, independently confirmed identity, descriptive imported metadata and verification status. Many entries per installation. No automatic eviction. |
| Trust reference | Independent user and host binding, verified release identity and expected inventory digest. Never transferred. Unavailable proof requires revalidation. |
| Transfer | Operation ID, archive-only export, import, migration or portable export, selected identities, pinned destination, required bytes, progress, verified entries and publication status. |
| Runtime inventory | Derived from the verified archive. Keys are normalized relative paths within runtime. Values include type, size, digest, mode and permitted link target. |
| Receipt | Schema, root identity, committed transaction ID, release identity, archive digest and runtime inventory reference. Persist evidence after verification. Never use as sole overwrite authority. |
| Transaction | Unique ID, root identity, old receipt, target inventory, planned creates/replacements, backup references, per-entry intent and completion, final commit marker. |
| Snapshot | Attempt, sequence, semantic phase or problem, safe display parameters, optional received/total bytes and allowed commands. No translated text, widgets or callbacks. |

## Identity and playability

Bind read-only [edition observations](contracts/catalog.md) to the selected folder identity. Invalidate on reselection.
Join [package entries](contracts/release.md) to installed files by runtime path.
Include the tree in every operation key. Equal relative names across trees never
collide. A file decision includes prior and proposed content, action and reason.

| Observation | Classification |
| --- | --- |
| Valid base with no managed installation or interrupted transaction | First installation, including a manual executable among the source files |
| Existing managed state with missing or malformed evidence | Damaged or unknown, never silently reinitialize. Block if integrity cannot be established |
| Release tag unreadable but archive integrity, runtime and base independently verified | Playable with unknown version, S08 when online |
| Missing managed file with safe verified source | Repair, then inspect again |
| Verified managed installation | Compare numeric versions. Preserve a newer local version |

Unmanaged source files remain untouched. Existing in-place launcher receipts do
not authorize replacement. Recover any pending old transaction under its original
rules before creating isolated state. Preserve old records separately when safe.
Stop at S21c on ambiguous ownership or unsupported recovery.

## State transitions

1. Resolve the [storage profile](contracts/storage.md), then discover and select
   inputs. Lock affected roots. Recover prior work before mutation. Settings,
   cancellation or a changed selection invalidate pending handoff.
2. V01 or V25 begins independent online lookup and local inspection. V17
   reports uncertainty by 30 seconds while local checks continue. Retry begins
   a new attempt. Use the [ordered decision table](spec.md#ordered-decisions-and-deadlines).
3. Rehash matching packages. Check missing or damaged archives against independent
   runtime evidence. V20–V21 require explicit play. V22 blocks unsafe repair.
   S20b repairs from the matching package, preserving the lookup outcome.
4. Online, prefer the exact local match for the selected release. Otherwise
   transfer via S02/S03. Offline first install follows V16 or V18. Verify before
   extraction, apply S04, verify runtime and recheck the selected folder at S05. Offline
   completion waits at V19. An existing offline runtime never changes version.
5. Revalidate before S06 and consume the launch token once. S19 allows retry
   without reinstalling. Use the selected source directly. Never launch after a failed
   operation or automatically fall back to another release.

Transfers follow [the transfer contract](contracts/transfer.md). Selection and
confirmation precede staging and verification. Only successful migration changes
the active profile. Transfer failures leave the original installation usable.

## Durable update boundary

Require exclusive initial creation and validate owner, schema and installation
ID. Pin filesystem identities during operations. On portable relocation rebuild
relative paths under the new root and revalidate ownership and content. Never
replay an old journal into an ambiguous location. Block at S21c if evidence fails.
Keep each staging area on its own destination filesystem. A durable verified
package survives independently of installation success.

Preflight space for the compressed download, bounded expansion, runtime
backups and transaction metadata. Recheck actual capacity before applying.
Commit runtime and receipt as one recoverable unit. Compare staged hashes with
the old inventory. Skip identical files. Only replace unchanged owned files or create
absent destinations. Treat unexpected collisions as S16. Remove obsolete release entries only when the old verified package and live
observations prove they are unchanged managed files. Preserve unrelated files.
Block on conflicts that prevent a safe launch. Replace a verified app bundle
as a unit only if its entire prior contents are accounted for.

Persist intent and backup information before each mutation. Flush files and directory
metadata using host durability primitives. Rename staged entries into place. Verify live
files, modes and launch prerequisites, persist the new receipt, then flush the commit
marker before cleanup. On restart finish cleanup for committed work, otherwise reverse
operations in reverse order, restoring the old receipt. Compare live, staged and backup
identities to handle a crash between rename and journal completion. Preserve ambiguous
or user-changed files and stop at S21c. Recovery must be safe to repeat.
Delete only transaction-owned staging and backups after verified rollback or durable
commit. Preserve every verified package, runtime, receipt and owner marker. If recovery is blocked retain
all evidence and prohibit handoff until restoration or verified repair.
