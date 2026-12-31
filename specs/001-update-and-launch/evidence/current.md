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
