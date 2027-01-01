# Update checkpoint

## Separate runtime, 2027-01-01

The live offline_fixture check used a temporary runtime, in-memory trust and the existing PC data path. Linux x86-64 upgraded from v0.4.0 to v0.5.0, retained both verified archives, reached launch authorization twice with no repeat download, repaired a missing executable while disconnected and blocked a second repair after truncating the temporary archive. The older archive still matched its digest. The test declined both launch authorizations.

The first Apple Silicon run exposed a change from the v0.4.0 arm64 archive to the v0.5.0 universal archive. Automatic selection now prefers universal on Apple Silicon and falls back to arm64 when universal is absent. Explicit selections and the platform used to verify an installed archive stay unchanged. The Mac and Windows both reached launch authorization after upgrading. The shared GitHub API quota was exhausted during repeat checks. See [PR 1](https://github.com/Almamu/sa_modern_launcher/pull/1) for rerun results.

## Earlier in-place updater

On 2026-12-31 the Linux x86-64 launcher updated disposable v0.4.0 copies to
v0.5.0 from the official GitHub release. The asset-ID download test verified
11,358,056 bytes against SHA256SUMS. The final live run reached the game's
ready state and one child was observed with the correct working directory and
--data argument. The SHA-256 values of an unrelated neighbor.txt and the PC
models/gta3.img were unchanged. Only owner.json and receipt.json remained in
the launcher state directory. A second inspection selected direct launch.

The ten-second Qt progress fixture showed its first increment at 102 ms and
finished at 10,001 ms. This measures a controlled sequence of UI events.
The transfer tests separately covered known and unknown lengths, interruption,
short reads, invalid digests, duplicate sums and disallowed URL hosts.

Transaction tests reopened pending work after intent, backup, replacement and
commit, then repeated recovery. A changed destination blocked rollback and
retained the backup. A fabricated create without a matching receipt was rejected.
The neighboring test file survived. Full disk, every power-loss boundary and
physical media faults remain untested. Native host results follow below.

Additional synthetic coverage passed for wrapped Windows ZIP, Linux tar.xz
and unwrapped macOS ZIP layouts, traversal rejection and a one-byte disk
shortfall. Recovery also passed for a staged transaction, both moves before
the corresponding journal flush, each reverse move and a persisted commit
awaiting cleanup. These simulations do not reproduce physical disk failure.

## Windows 11 24H2 x64

The first online run on the laptop exceeded the check deadline and left the
game unchanged. After switching Windows file hashing to the system SHA-256
provider, the same v0.4.0 installation passed inspection in 16,701 ms with
319 managed paths. The controlled progress test displayed the first increment
at 100 ms and finished at 10,001 ms.

The Windows launcher downloaded the verified 50,496,861-byte v0.5.0 x64
ZIP from GitHub Releases. The launcher exited successfully after 58.36 s
including inspection, download, application and verification. The game
executable matched the v0.5.0 profile. One gta_sa.exe process started in
the disposable installation with no extra arguments. The harness ended
that child after two seconds. The neighbor.txt and models/gta3.img hashes
were unchanged. Only the owner marker and receipt remained in launcher state.

The platform tests exercised exclusive creation, no-replace movement,
handle-relative traversal, write flushing, identity verification, and
recovery. The Windows-specific test ran on both Windows and Wine. Physical
power loss and an actual full volume have not been tested.

A Windows directory junction to a second temporary folder was rejected
for both creation and rename. No output appeared in the second folder.
The corresponding Linux test rejected a directory symlink.

## macOS 27.2.1 arm64

On 2026-12-31 the Mac recognized 327 managed paths in an isolated v0.4.0
arm64 copy. The launcher fetched the official v0.5.0 universal ZIP
(55,513,448 bytes) and started exactly one game process after 11.882 s.
The game reported ready using Metal. The harness observed the working
directory and --data argument pointing to the same disposable folder,
then stopped the child after two seconds. The launcher exited with status 0.

The updated game bundle and installed launcher passed deep, strict codesign
verification. The neighbor.txt and models/gta3.img hashes matched their
pre-update values. Only owner.json and receipt.json remained in launcher
state. The ten-second progress fixture advanced after 103 ms and completed
in 10,003 ms.

The original inspection rejected APFS case differences and compared a
framework alias with its target's size. The regression tests now cover a
case-only lookup, a linked directory, the approved relative SDL alias and
an invalid absolute alias. Native Cocoa keyboard results are in [UI evidence](ui.md).

## Archive-driven activation, Linux synthetic checkpoint on 2027-01-01

After removing release resources, 23/23 desktop tests passed excluding the
old local deadline test. The ten-second progress run first advanced at 102 ms
and finished in 10001 ms. An earlier assertion ran after Qt closed the test
window. Moving the indeterminate-state check before event loop exit fixed it.
Synthetic base and manual layouts installed v8.9.0 and upgraded to v8.10.0.
Reinspection reused the runtime without download or extraction and the overlapping
source hash was unchanged. Four retained packages across two architectures
survived duplicate import and simulated low space. Transaction interruption
tests preserved the retained file. These are adapter tests, not live release runs.

## Live official release, 2027-01-01

The live_download harness retrieved latest stable metadata and SHA256SUMS directly from Almamu/sa_modern, verified v0.5.0, retained the archive, activated a disposable runtime and inspected it again using the inventory extracted from the package.

| Target | Archive bytes | Runtime entries | Transfer notifications |
| --- | ---: | ---: | ---: |
| Linux x86-64 | 11,358,056 | 182 | 6 |
| Windows x64 | 50,496,861 | 198 | 168 |
| macOS universal | 55,513,448 | 206 | 36 |

All three passed. This harness stops before starting the game and uses an isolated in-memory evidence store.
