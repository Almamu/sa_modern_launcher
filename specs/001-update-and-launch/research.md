# Research — current-folder update and launch

## One portable core

**Decision** — C++20 with a standard-library-only domain target, a shared Qt 6 Widgets
presenter and view, Qt Core/Network adapters, and libarchive for ZIP and tar.xz.
Use CMake, CTest and Qt Test. These are proposed choices for this empty launcher project.

**Rationale** — One deterministic workflow and one set of decision tests work without
a display, network or Qt. The game already uses C++ and CMake on Unix. Qt supplies
[dialog roles](https://doc.qt.io/qt-6/qdialogbuttonbox.html),
[queued delivery](https://doc.qt.io/qt-6/threads-qobject.html) and
[keyboard testing](https://doc.qt.io/qt-6/qtest.html). Validate actual button order
against the reviewed UI guides because the host style can vary. Keep widgets on the GUI thread.
[libarchive](https://github.com/libarchive/libarchive) supports streaming both formats.
Enable only the required readers, with XZ support tested in the shipped build.

**Alternatives considered** — Three native applications duplicate presentation and
test work. A widget-owned updater couples retry and safety decisions to window lifetime.
A web shell adds a second runtime and bridge for a small status dialog.

## Release discovery and existing copies

**Decision** — Use the official [latest release endpoint](https://docs.github.com/en/rest/releases/releases#get-the-latest-release)
and strict stable tags. Ship a read-only fingerprint catalog generated offline before launcher
packaging from verified official player archives. Start with v0.4.0 and v0.5.0 where compatible.
Record verified per-file receipts for subsequent successful updates. Keep only metadata
in the catalog, never game files. Test catalog generation independently of normal builds.

**Rationale** — Checked [v0.5.0](https://github.com/Almamu/sa_modern/releases/tag/v0.5.0)
and the [tagged packaging workflow](https://github.com/Almamu/sa_modern/blob/v0.5.0/.github/workflows/release.yml).
SHA256SUMS covers archives. The [Mac bundle version](https://github.com/Almamu/sa_modern/blob/v0.5.0/port/macos/bundle.cmake)
is fixed at 1.0, and the [Linux build ID](https://github.com/Almamu/sa_modern/blob/v0.5.0/port/linux/CMakeLists.txt)
comes from Git. No common installed release marker can be assumed. Match executable
hash and required release fingerprints locally. A mismatch never authorizes replacement.
A newly installed manual release outside the catalog can remain unidentified until
catalog refresh. Preserve S08 for independently playable copies.

**Alternatives considered** — Parsing arbitrary binary strings or trusting a directory
name can misidentify versions. Downloading candidate archives at startup breaks the
no-download path. A receipt alone misses manual installations.

## Original game assets

**Decision** — Keep [PC and PS2 edition catalogs](contracts/catalog.md) separate
from release inventories and receipts. Hash reviewed reference files offline.

**Rationale** — The [upstream disc rules](https://github.com/Almamu/sa_modern/blob/main/docs/ps2-files.md)
allow independent replacements alongside a tightly coupled map group. Archive checksums
cover distribution bytes. They cannot prove the identity of loose base files.

**Alternatives considered** — A directory-presence check accepts broken mixes. One
whole-folder digest rejects valid combinations and unrelated user files.

## Delivery, safety and launch

**Decision** — Use asynchronous [Qt Network](https://doc.qt.io/qt-6/qnetworkaccessmanager.html)
with an independent wall-clock deadline, streamed file hashing, root-confined staging,
a durable replacement journal and platform-specific safe file operations. Use
[QProcess](https://doc.qt.io/qt-6/qprocess.html) with an absolute executable and argument
list, explicit working directory and child-only environment. Follow the
[game quickstart](https://github.com/Almamu/sa_modern/blob/v0.5.0/docs/quickstart.md).

**Rationale** — The tested packaging rules differ across platforms. PC data is overlaid
in place and cannot be replaced as one directory. A transaction can restore a mixed tree
after a crash. A detached child survives successful launcher exit. Preserve OS security
checks and report refused starts. Platform-specific runtime prompts belong to the game.

**Alternatives considered** — In-place extraction risks partial installs. A global temp
directory breaks folder confinement. Shell commands and remembered data locations make
paths with spaces and multiple installations unreliable. No new UI or fallback source
is needed for any of these decisions.
