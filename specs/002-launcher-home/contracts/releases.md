# Release discovery and play contract

Applies to FR-003 through FR-010. The source is always the **game** repository `Almamu/sa_modern`. Launcher release tags, branches, mirrors and the player asset catalog never contribute game versions.

## Refresh and notes

1. Request `GET https://api.github.com/repos/Almamu/sa_modern/releases?per_page=30&page=1`. Accept JSON arrays only. Follow the [next page relation](https://docs.github.com/en/rest/using-the-rest-api/using-pagination-in-the-rest-api) by extracting the increasing page number and rebuilding the same repository URL. Reject foreign, repeated or invalid continuations. Preserve existing HTTPS, redirect, cancellation and user-agent controls.
2. Keep the 2 MiB metadata response limit per page and one overall lookup deadline below the existing 30-second timeout. Bound aggregate metadata at 32 MiB and 100 pages. Exceeding any limit, rate limiting, malformed responses or failed pages make the refresh incomplete. Never label partial results as latest. Retry starts a new generation. No background retry loop.
3. Accept published, non-draft, non-prerelease records with positive IDs and canonical numeric `vMAJOR.MINOR.PATCH` tags. Reject numeric overflow and leading zeros. Require exactly one uploaded expected archive and one uploaded SHA256SUMS asset, each with a positive ID. Match existing assetName rules for ZIP and Linux tar.xz. Exclude malformed candidates. Collapse identical duplicates. Reject ambiguous duplicate rows in one online snapshot. Handle a single official record that differs from a trusted retained copy using the republication rule below.
4. Sort by numeric version descending, independent of publication date. Show Latest stable followed by each compatible tag once, including the resolved latest. Combine trusted local-only versions with online choices. Preserve an unavailable saved pin as a disabled target with an operable selector. An empty successful list means no compatible online release.
5. Use listing body and published_at where available. Treat null or empty notes as published without notes. For a notes retry request the exact release by ID, verify the returned ID and tag, and update notes only. Display matching cached notes immediately with a cached label during background refresh and on failure or offline. Compare updated_at for the same release and archive revision. Atomically replace changed content including an empty body. When timestamps are absent compare the returned body. Discard stale generations. Limit cache to 16 MiB total, evict least recently used notes only. A cache miss or corrupt entry cannot block Play. Do not fetch media or follow note links.

## Resolution rules

An explicit build preference restricts all choices. In automatic mode reuse compatibleBuilds and the platform’s normal priority. Prefer an intact compatible installed build for the same tag, then a verified compatible local build, then a compatible remote build. For an Apple Silicon remote candidate prefer universal, falling back to arm64 only when universal is absent. Windows x64 may use compatible x86. Resolve and show one concrete build before authorizing play. Preserve the existing build preference independently of the tag.

| Choice and lookup | Target |
| --- | --- |
| Latest, complete | Highest eligible online tag. If it is older than a validated installation, resolve Latest to the compatible installed tag for display, changelog and Play. Show the older published tag as a warning and require explicit selection to switch. If none qualify, offer eligible local choices without claiming currency. |
| Exact, complete | Only the selected tag. A trusted local-only copy can still be used. Use the explicit copy choice below when several revisions exist. |
| Latest, incomplete | Prefer the validated compatible installation, including an independently verified intact runtime missing its archive. Repair a damaged installation only from its exact trusted package. With no existing installation, use the newest verified compatible local candidate. |
| Exact, incomplete | Only a verified matching runtime or package. If unavailable, keep the pin and offer retry, explicit reselection or verified import. |

Offline launches always require Play offline. A different locally retained tag requires an explicit selection when an installation exists. Switching to an older version shows both tags before authorization. Never infer consent from a preference, refresh, import or reconnect.

## Frozen target and integrity

- On Play recheck context, source identity, installed fingerprint and storage lock. For acquisition use the existing exact-tag request under `/releases/tags/{tag}`. Require the resolved tag, build, release ID, archive ID and name, checksum asset ID and known digest and size to agree with the captured target. If they change, refresh and request a new Play. Never consult latest during preparation.
- Use only the selected release’s official asset endpoints. Check the unique exact filename entry in SHA256SUMS and any advertised digest. Revalidate a retained package against its independent evidence and known IDs, size and digest. A locally copied manifest alone never authorizes play. Do not require a live lookup to reuse an independently verified offline package.
- Recheck the installed inventory against its original build before replacing it. The target inventory comes from the verified archive. Reuse trusted intact files, stage deltas, protect unknown or modified files, and journal obsolete owned files and receipt together. Check free space on the affected volumes before writes. Do not evict prior packages.
- On interruption before commit restore the journal. After commit preserve the verified new installation and report its real tag even if startup fails. Check cancellation before commit and before launch. Revalidate runtime identity and selected game folder immediately before the single launch claim. Keep the current platform data arguments and child-only environment.

## Republished archives and progressive discovery

Index each archive by repository, tag, build, filename and full SHA-256. Keep release and asset IDs as provenance. A change to notes or an asset ID alone does not establish a new content revision. If asset identity changes, refresh the exact release and SHA256SUMS. A changed digest identifies a replacement. Equal content permits reuse only after the current evidence agrees. Discard pending launch intent on identity change even when content matches.

Show saved verified revisions separately from the available replacement. Use enough leading digest characters to distinguish all copies and label download requirements. A replacement becomes trusted only after its bytes match the new official checksums. Never revalidate an older saved archive against a newer file’s checksum. Use its original independently trusted evidence. Keep old proof on success and failure. When current metadata cannot be verified, block the replacement and allow explicit use of a separately trusted saved revision. An ambiguous online response never authorizes a remote download.

Read lightweight metadata progressively and schedule cancellable checks off the UI thread. Pending rows grant no authority. Prioritize the selected candidate, revalidate it at Play and avoid a second full inventory scan. Resolve offline Latest only after ruling out higher eligible candidates. A cached index can describe availability but cannot establish it.
