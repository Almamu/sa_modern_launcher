# Launcher home data model

## Persistent records

| Record | Fields and ownership | Rules |
| --- | --- | --- |
| Version choice | Optional `gameVersion` in the active schema-1 `preferences.json` | Missing means Latest stable. A string is one exact canonical stable tag. Choosing Latest removes the field. A malformed stored value resets to Latest stable with a non-blocking warning. An unavailable valid pin stays selected. |
| Notes cache | Under the existing cache directory, keyed by official repository, release ID, tag and archive revision, with update timestamp, publication date, body and fetch time | Disposable, atomic and bounded. Match both identity and tag when known. Distinguish an empty published body from a missing entry. Cached notes confer no trust. |
| Retained package | Existing SavedPackage, tagged release, platform, filename, asset identity, archive size, SHA-256, checksum evidence and inventory | Many builds per release. Keep all verified packages. Recheck exact identity and trust at use. Local records need not contain the remote checksum asset ID. |
| Installed runtime | Existing schema-2 receipt, file inventory, archive hash, release and asset IDs, tag and original platform | Zero or one per storage context. Verify files and independent evidence before use. A matching tag alone cannot prove the correct build. |

Persist choice only on committed activation. Serialize writes with settings edits, preserve unrelated fields, and retain the prior committed choice on write failure. Surface the existing settings failure notice. Validate the pin independently of data folder reachability. Preserve it through ordinary settings saves and portable-to-installed migration, including destination read-back. Existing fresh portable exports keep their current preference policy. No new paths for player data or new archive schema.

## In-memory records

- **Context** identifies storage roots, mode, configured game folder, compatible platforms, explicit build preference, launch options and revision. A settings, storage, import or source change invalidates prior resolution.
- **Release candidate** groups a parsed numeric tag, official release ID, publication and update times, and one or more eligible builds. Reuse Release for each build. Distinguish release identity from notes revision.
- **Inventory** contains verified package references and an installed assessment with original identity, source fingerprint, ownership and repair state. Group by tag and build. Retain distinct verified digests separately. Block ambiguous online duplicates. Require explicit copy selection for a republished release.
- **Home state** carries context revision, catalog generation, selection generation, immutable choices, selected policy, resolved candidate, installed tag, availability, notes state, recovery action and permission to play. Store compact references to notes rather than copying all bodies into progress events.
- **Play attempt** owns a unique attempt ID, monotonic event sequence, frozen selection and context, tag, build, expected identities, available checksum and size evidence, offline consent, cancellation state and a single-use launch claim. A new attempt cannot share its claim.

## Transitions

| From | Event | Result and invariant |
| --- | --- | --- |
| Setup or settings | Complete, cancel, import or reopen | Refresh home. No launch claim. Recover incomplete transactions before assessing installation. |
| Checking | Complete list and local assessment | Resolve choice, then show ready, blocked or warning. Complete empty results differ from lookup failure. |
| Checking | Lookup fails | Show offline target or blocked state per [release contract](contracts/releases.md). |
| Browsing | Highlight or dismiss | Keep committed choice and notes. |
| Browsing | Commit choice | Advance selection generation, clear prior notes and publish the new target and availability together. |
| Any home state | Notes result | Accept only matching context, catalog, selection, tag and release identity. A notes error cannot revoke a playable target. |
| Ready | Play or Play offline | Capture target and lock incompatible controls. No target means no attempt. |
| Preparing | Acquire, verify, stage, commit, validate | Skip unnecessary phases. Only the matching attempt can progress. |
| Preparing | Cancel, close or failure | Revoke unclaimed launch, unwind pending transaction and reassess actual installed version. Preserve choice, archives and player data. |
| Starting | Claim and start child | Claim once. A failed start returns to an explicit retry state. A successful handoff ends the attempt. |

Only explicit operation Retry renews the same unchanged play intent with a new claim. Cancel, close or changed target clears it. See [interaction contract](contracts/home.md) for retry behavior.

## Identity and trust

The stored tag and the session’s selected archive revision are separate. A revision carries full digest, build, provenance IDs, optional publication date and verification status. Index states are pending, verified or rejected. A pending candidate cannot authorize installation or launch. Never store a verification decision in the disposable notes cache. Keep prior notes isolated by revision where known.

Use separate session and device evidence keys per filename and digest. Accept legacy filename-only evidence only when the independently derived proof matches that exact digest and inventory. Preserve verified legacy evidence while transitioning. Recheck after restart and cross-machine transfer. A copied package still requires independent trust on the new device.

Malformed saved tags are the exception to ordinary write failure handling. Keep Latest in memory if cleanup fails and show the existing save warning. A valid missing tag remains pinned. Whole-document corruption still uses the existing settings recovery flow.
