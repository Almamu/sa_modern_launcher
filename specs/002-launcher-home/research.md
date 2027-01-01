# Research decision record · Launcher home

The starting point is the v0.1.0 code on develop. The [specification](spec.md) changes who authorizes installation and launch. The research below resolves the open design decisions without changing UI revision 01.

## 1. Find every compatible release

**Decision.** Read the official [GitHub releases list](https://docs.github.com/en/rest/releases/releases#list-releases), following [pagination](https://docs.github.com/en/rest/using-the-rest-api/using-pagination-in-the-rest-api). Reuse the network and asset validation in `src/adapters/github.cpp`. Store the selected release’s published body and date separately from its package evidence. See [release contract](contracts/releases.md).

**Rationale.** The current single latest response cannot supply a historical list or skip a newer incompatible release. A valid tag alone does not guarantee that discover found the archive or checksum asset. Compare parsed numbers using the core version parser. A complete list and a failed lookup have distinct meanings.

**Alternatives considered.** One request per tag wastes the lookup budget. A checked-in catalog would make each game release depend on a launcher update. Partial results cannot establish Latest stable.

## 2. Separate selection from installation

**Decision.** Keep Latest and Exact as distinct choices. Use a pure core resolver, a read-only home refresh and one explicit play operation. An older exact choice plus the visible downgrade warning and Play constitutes consent. Never convert Latest into an implicit downgrade.

**Rationale.** In `src/core/session.cpp`, the existing comparison starts an equal or newer installation. In `src/runtime/workflow.cpp`, Play skips lookup and assumes the previous runtime fingerprint. Neither behavior can launch a deliberate older selection reliably. Existing Start and settings completion can mutate files and start the game.

**Alternatives considered.** Reversing the comparison would permit unexpected downgrades. Saving only a resolved tag would turn Latest into a pin.

## 3. Preserve trust across offline play and switches

**Decision.** Inspect the installed receipt against its original build independently of the chosen target. Keep the existing single managed runtime, device evidence, retained archives and journal. Resolve local candidates off the UI thread, once per inventory generation. Revalidate only the selected evidence on Play. Treat lookup failure as unknown currency.

**Rationale.** Library::find calls verified, which unpacks every archive. Doing so on each selection would couple notes latency to the size of the library. Existing activation already journals replaced and obsolete owned files, handles the macOS bundle and verifies before commit. Imported metadata and copied checksums alone cannot establish trust.

**Alternatives considered.** One runtime per tag expands storage and migration scope. Trusting receipts or the notes cache would bypass independent evidence. Reusing the newest offline package regardless of installation could silently replace a working game.

## 4. Keep interaction responsive and content inert

**Decision.** Keep the presenter and platform policy. Use committed [Qt combo box activation](https://doc.qt.io/qt-6/qcombobox.html#activated), a persistent home layout and a scrollable read-only text document. Insert text explicitly, formatting only headings, list markers and paragraph breaks. Keep requests cancellable and discard obsolete events by identity and generation.

**Rationale.** The current runner waits for its previous worker and the status view can resize or refocus on updates. Rapid changes, including A → B → A, require generation checks even when the final tag matches. The [Qt text view](https://doc.qt.io/qt-6/qtextedit.html) supports formatted content, so auto-detecting markup is inappropriate for untrusted release notes.

**Alternatives considered.** A browser or unrestricted Markdown renderer can load resources. A native implementation per OS would duplicate eligibility and launch rules. A blocking GUI-thread join would freeze selection.

## 5. Persist only the user’s intent

**Decision.** Extend schema 1 with an optional exact tag. Use an atomic choice-only preference update and a bounded disposable notes cache in existing storage. Keep the old source, build and launch settings intact. Validate the choice during migration.

**Rationale.** Current savePreferences validates a connected data source and reconstructs the document. Selection must survive a disconnected drive and subsequent settings edits. The existing migration verification only compares source.

**Alternatives considered.** A second preferences file would complicate transfer and reset. Treating cached metadata as an offline release index would misrepresent playable versions.

The behavior decisions are resolved. Almamu approved the additional visual states on 2027-01-01. The defaults and boundary cases are testable in [quickstart.md](quickstart.md).

## 6. Reconcile replaced release assets

**Decision.** Keep independent evidence for each distinct archive digest and require explicit selection when a publisher changes the bytes under a tag. Preserve a safe route to the prior copy. Present cached notes by revision and refresh them asynchronously.

**Rationale.** The current library stores evidence by filename. Two different archives with the same name could lose independent verification history. Listing metadata first also prevents a large collection from delaying the home window.

**Alternatives considered.** Replacing the saved archive breaks retention. Using a cached index as proof breaks verification. Blocking all local copies when a replacement fails would prevent safe offline use.
