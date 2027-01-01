# Research — portable and installed operation

## One portable core

**Decision** — C++20 with a standard-library-only domain target, a shared Qt 6 Widgets
presenter and view, Qt Core/Network adapters, and libarchive for ZIP and tar.xz.
Use CMake, CTest and Qt Test. Keep the existing target boundaries and test harnesses.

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

## Release identity without a launcher release

**Decision** — When online, select the latest stable official release for initial installation
and updates. Pin release and asset IDs, tag, platform, filename and the matching
SHA256SUMS digest. Keep the verified package locally. On subsequent checks,
recheck the package digest and compare the runtime with its contents using a
streaming reader. Enumerating entries does not unpack files onto disk.

**Rationale** — The [tagged release workflow](https://github.com/Almamu/sa_modern/blob/v0.5.0/.github/workflows/release.yml)
publishes package checksums. The [Mac bundle version](https://github.com/Almamu/sa_modern/blob/v0.5.0/port/macos/bundle.cmake)
and [Linux build ID](https://github.com/Almamu/sa_modern/blob/v0.5.0/port/linux/CMakeLists.txt)
do not establish a common release identity. A verified package supplies both a
local repair source and the expected runtime bytes for a previously unseen tag.
Offline checks require independent evidence as described below. Keep all verified
packages even if installation fails. Package retention and runtime activation
have separate commit points.

**Alternatives considered** — Embedded tag inventories require coordinated
launcher releases. Loose executable matching misses companion files. Downloading
or extracting every run breaks repeat-launch and offline requirements.

## Original game assets

**Decision** — Keep [PC and PS2 edition catalogs](contracts/catalog.md) separate
from the package. Treat a clean digest as positive identification. Accept
modified required files when present, readable and nonempty unless independent
evidence establishes an incompatible group. Validate in place and pass the selected game folder directly. Mods stay under player control.

**Rationale** — The [upstream disc rules](https://github.com/Almamu/sa_modern/blob/main/docs/ps2-files.md)
allow independent replacements alongside a tightly coupled map group. Archive checksums
cover distribution bytes. They cannot prove the identity of loose base files.

**Alternatives considered** — A directory-presence check accepts broken mixes. One
whole-folder digest rejects valid combinations and unrelated user files.

## Delivery, safety and launch

**Decision** — Use asynchronous [Qt Network](https://doc.qt.io/qt-6/qnetworkaccessmanager.html)
with separate monotonic lookup and transfer inactivity timers, streamed file hashing, root-confined staging,
a durable replacement journal and platform-specific safe file operations. Use
[QProcess](https://doc.qt.io/qt-6/qprocess.html) with an absolute executable and argument
list, explicit working directory and child-only environment. Follow the
[game quickstart](https://github.com/Almamu/sa_modern/blob/v0.5.0/docs/quickstart.md).

**Rationale** — The [v0.5.0 data resolver](https://github.com/Almamu/sa_modern/blob/v0.5.0/port/linux/platform/paths.cpp)
uses the explicit data argument before environment or remembered paths on Linux
and macOS. Windows uses the initial working directory. Checked the same behavior
in the local upstream snapshot at 59cf7b69e. In both cases the executable lives
in the extracted runtime. A data-directory selector alone does not guarantee
that the game reads every fix beside the executable. Verify behavior against
a direct launch with identical directories and report upstream limitations.

**Alternatives considered** — A merged tree makes the launcher choose between
mods and release data. Links allow writes through to player originals. Copying assets consumes space and leaves stale mods after source changes.
Restrict transaction and recovery logic to launcher-owned content.

## Storage and discovery

**Decision** — Bind a stable application identity before resolving per-user roots
with [QStandardPaths](https://doc.qt.io/qt-6/qstandardpaths.html). Use the host
adapter to distinguish durable local storage, preferences and disposable files.
Use [XDG defaults and absolute overrides](https://specifications.freedesktop.org/basedir/latest/)
on Linux. Locate portable storage beside the distribution, outside app bundles.
A working directory is one discovery candidate. Preserve explicit choices.

**Rationale** — Only the input game path needs a picker in installed mode. A
relocated portable copy must find its own runtime even when launched by a shortcut.
Fixing a mode to writable permissions would change installations unexpectedly.

**Alternatives considered** — CWD-relative state and a shared writable application
directory both risk selecting another user's installation. A single cache path
would allow normal cache cleanup to destroy the offline library.

## Independent trust on another machine

**Decision** — The release workflow supplies SHA256SUMS. No publisher-signed file
inventory is assumed. Require official online verification or a separately obtained
official digest for the displayed release and exact asset in V13. After verifying
the archive, record a digest of its canonical identity and derived runtime inventory
in a separate, local user credential store. Use a protected record per identity,
with a non-roaming device binding. Recompute the digest before trusting local files.
Do not export those records or rely on an imported trusted flag.

**Rationale** — The untrusted transfer can contain a substitute package, inventory
and checksum file. A protected reference lets the original host independently
recognize a verified runtime if the user later removes its archive. Account-local
credentials are distinct from portable preferences. The portable copy remains
usable with a fresh independent verification. Never store secrets on removable
media. The threat model assumes a trusted launcher, OS and user session.

**Alternatives considered** — A receipt beside the package has no independent
authority. Do not invent a signature format or depend on an unavailable upstream
service. If the host cannot establish local binding, reverify each session from
independent evidence. See [Windows credential persistence](https://learn.microsoft.com/en-us/windows/win32/api/wincred/ns-wincred-credentialw),
[Apple Keychain](https://developer.apple.com/documentation/security/keychain-services)
and [Secret Service](https://specifications.freedesktop.org/secret-service/latest/).

## Relocatable delivery and independent export

**Decision** — At packaging time produce a redistributable standalone launcher
payload and a trusted list of its paths, types, sizes, modes and digests for each
supported host. Export that payload and verified official game content only.
Prepare a private sibling directory on the destination volume, verify the result
and publish the completed export without replacing an occupied destination.

**Rationale** — The current Windows deployment needs Qt plugins and DLLs. macOS
needs its complete signed bundle. The local Linux build references the Nix store.
Prove a relocatable distribution on a separate supported system without the
original paths. Package-managed builds must supply a standalone payload too.

**Alternatives considered** — Copying only the executable omits dependencies.
Recursively copying a live installation risks exposing private data or distributing
unverified files. Switching modes on export changes the source against user intent.

## Time and cancellation

**Decision** — Run local verification independently of the lookup deadline and
transfer inactivity timer. Publish operation-scoped progress and ignore stale results.

**Rationale** — Local inspection and repair may exceed 30 seconds. V17 must show
network uncertainty while they continue. A slow active transfer must still finish.

**Alternatives considered** — One deadline for the entire check makes offline
repair unreliable on slow disks and can discard successful local validation.
