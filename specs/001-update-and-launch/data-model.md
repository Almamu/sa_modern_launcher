# Data model and lifecycle

| Record | Fields and invariants |
| --- | --- |
| Session | Fixed canonical startup root and directory identity, host OS and supported CPU, attempt number, active operation, check deadline, close request, launch latch. One writer per root. |
| Local game | Base markers, executable path and architecture, permissions, required runtime files, known conflicts, optional version and evidence. Playability is separate from version confidence. |
| Release | Numeric version triple, original tag, release ID, compatible asset ID, exact name, optional byte count, SHA-256. Pin to the same release for one attempt. |
| Inventory | One normalized root-relative path per entry, type, size, digest, executable mode, required/optional role and source version. No duplicates under host comparison rules. |
| Receipt | Schema version, installed release and architecture, archive digest and verified inventory. Written as part of commit. Invalid or stale evidence cannot grant ownership. |
| Transaction | Unique ID, root identity, old receipt, target inventory, planned creates/replacements, backup references, per-entry intent and completion, final commit marker. |
| Snapshot | Attempt, sequence, semantic phase or problem, safe display parameters, optional received/total bytes and allowed commands. No translated text, widgets or callbacks. |

## Catalog records

[Edition profiles](contracts/catalog.md) relate one base to optional replacements and
one release inventory per platform and architecture. File decisions contain source,
destination, expected old and new digest, action (skip, create, replace or block)
and reason. A blocked decision prevents all live mutations.

## Identity and playability

Validate PC 1.0 US and optional PS2 groups via the catalog and runtime prerequisites from the [release contract](contracts/release.md).
Match an installed receipt or a catalog candidate against actual bytes. Recheck all
affected paths before replacement. Absence of optional symbols or documentation does
not prevent play. Missing runtime files block launch. A recognizable executable alone
does not prove a complete installation. A readable, compatible game with uncertain
version may be played explicitly only after the remaining playability checks pass.
Treat local records as untrusted input. Never infer ownership from a path alone.

## State transitions

1. Capture the working folder once. Acquire exclusive update ownership. Recover pending
   work first (S20). File locks (S21), contention (S21b) and unverified recovery (S21c) block work. Retry reacquires
   ownership and resumes recovery. Never change root on retry.
2. S01 inspects the folder and checks the stable release. Start the deadline on entry.
   Apply the [ordered decision table](spec.md#edition-and-update-decisions).
   Play installed revalidates the local copy before S06.
3. Current or newer goes directly to S06. Older requires a compatible asset (S11) and
   safe preflight. S02 or S03 streams bytes. S12 stops a failed transfer. Discard
   untrusted bytes on checksum failure (S13). S04 stages and applies, S05 verifies.
   Map file problems to S14–S18. Recover before claiming the previous copy is intact.
4. Only verified success can commit and advance to S06. A successful handoff ends
   the session. A refused start goes to S19. Retry rechecks without reinstalling a
   verified release. No automatic launch from a failed update.
5. Every retry invalidates previous results. Close suppresses pending launch and
   cancels work at a safe boundary. After handoff the game owns its lifetime.

## Durable update boundary

Use a process lock keyed by root identity before inspection. Reserve
`.sa_modern_launcher/` only on mutation for receipt, journal, backups and staging.
Require an exclusive initial create and a validated owner marker with application ID,
schema and root identity on reuse. Refuse linked, foreign or mismatched state. Fail safely on unrelated contents. Keep the tree on one filesystem.
Preflight space for download, bounded expansion and backups. Compare staged hashes with
the old inventory. Skip identical files. Only replace unchanged owned files or create
absent destinations. Treat unexpected collisions as S16. Preserve unrelated and obsolete
files unless a known launch conflict requires blocking. Replace a verified app bundle
as a unit only if its entire prior contents are accounted for.

Persist intent and backup information before each mutation. Flush files and directory
metadata using host durability primitives. Rename staged entries into place. Verify live
files, modes and launch prerequisites, persist the new receipt, then flush the commit
marker before cleanup. On restart finish cleanup for committed work, otherwise reverse
operations in reverse order, restoring the old receipt. Compare live, staged and backup
identities to handle a crash between rename and journal completion. Preserve ambiguous
or user-changed files and stop at S21c. Recovery must be safe to repeat.
Delete only transaction-owned staging and backups after verified rollback or durable
commit. Preserve the active receipt and owner marker. If recovery is blocked retain
all evidence and prohibit handoff until restoration or verified repair.
