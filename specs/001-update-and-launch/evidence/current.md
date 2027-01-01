# Current-copy checkpoint

Linux x86-64, 2026-12-31. The inspection harness identified disposable PC data
trees overlaid with the checksum-verified v0.4.0 and v0.5.0 Linux archives.
It matched 303 and 448 managed paths respectively. The workflow tests selected
direct launch for equal and newer versions without a download. The detached
test child recorded one handoff in a directory with spaces and the explicit
data path. The parent environment stayed unchanged. These are isolated checks.
Live game runtime and native desktop validation are tracked separately.

The live v0.5.0 repeat on NixOS x86-64 ran in Xvfb with a temporary home,
dummy audio and steam-run providing the compatibility environment. The test
observed one game process with the intended cwd and --data argument. It stopped
the process after startup. The no-download decision was checked independently
in the upgrade harness. No packet trace was collected.

Windows 11 24H2 x64, 2026-12-31. The second online launch of the updated
v0.5.0 copy exited successfully after 15.531 seconds. The harness observed one
gta_sa.exe, no extra arguments and unchanged hashes for the game executable,
neighbor.txt and models/gta3.img. By the time the process was sampled its
working directory was the game's TEXT subdirectory. The first run and the
isolated child fixture confirmed the initial root. The harness stopped the
test child after two seconds. No packet trace was collected.

The initial Windows install omitted archive.dll, liblzma.dll and zlib.dll.
After adding runtime dependency collection to CMake, the installed launcher
ran with no development directories added to PATH. It handed off once in
15.016 seconds with the expected cwd, executable and preserved file hashes.

On macOS 27.2.1 arm64 the installed launcher started one v0.5.0 process
in 2.840 s with the intended cwd and --data path. The game reported ready.
The launcher exited with status 0. The game executable hash was unchanged.
The harness stopped the game after two seconds. This tested the installed
app bundle directly, without adding the Qt development tree to PATH.

## Direct game folder regression checks on Linux, 2027-01-01

The core-only suite passed 5/5. The targeted desktop suite passed 20/20
(excluding progress and check_timeout). inspect_synthetic exercised both
portable and installed roots, derived a v8.9.0 inventory, inspected without
network or extraction on the intact path, repaired a missing runtime asset
and rejected a corrupted archive. The overlapping player file retained its
original hash. A separate child process test recorded one handoff with the
absolute runtime executable, game folder working directory and --data argument,
despite a manual decoy and conflicting inherited GTASA_DATA. This is synthetic
evidence. Native game and end-to-end startup checks remain separate.

## Direct game data revision, 2027-01-01

On Linux x86-64, a private PID namespace mounted the player-owned game folder read-only. The launcher used separate writable storage, a disposable home and Xvfb. It identified the source, installed the official v0.5.0 package and started its executable. The first child exited in the dynamic loader because SDL2 was missing. With the SDL2 compatibility library available, both the repeat launch and the direct control reported ready. The host supplied steam-run and dummy audio.

The openat and execve traces each showed one game exec with --data. After exec both processes opened the source data directory, data/default.dat and data/gta.dat. No different absolute game-data or runtime input paths were observed during this startup interval. This checks startup only. It does not cover later gameplay or establish the result for a different platform.

## Windows and macOS direct-launch controls, 2027-01-01

Both test hosts checked 405 real required assets. A fresh standalone launcher installed v0.5.0 in a separate writable tree. Each test then started the same executable directly with the same game data and observed open file handles for five seconds. The SHA-256 values of data/gta.dat, models/gta3.img and models/gta_int.img were unchanged after both runs.

| Host | First handoff | Working directory and arguments | Comparison |
| --- | ---: | --- | --- |
| Windows 11 x64 | 60.12 s | Selected manual game folder, no additional arguments | One child in each run. Both samples saw models/gta3.img. |
| macOS arm64 | 10.46 s | Selected PC data folder, separate --data argument | One child in each run. Both reported ready and the same nine open audio files. |

These observations sample open handles. Short-lived reads may be absent. The Windows test stopped the control after sampling. macOS used a sandbox that denied writes to the source. Its first isolated login context exposed a blocking Keychain creation prompt. Suppressing keychain interaction during credential access let the fresh run finish without a prompt. A first comparison also counted a terminating process twice. The reported rerun restricted the control to its own PID.

The game reported missing optional fonts, controller glyphs and prelit data on macOS. The launcher leaves file resolution to the game and did not add those files to the source.
