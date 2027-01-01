# Archive sharing and portable export

On 2027-01-01, the Linux, Windows and macOS CTest runs exercised numeric stable selection, a foreign architecture, a manual executable decoy, missing packages and independent trust. The offline workflow used a closed loopback proxy. It installed v8.10.0 from the two compatible releases, ignored foreign v9.0.0 for play, retained all three and repaired a missing executable locally. There were zero successful network downloads. The synthetic child wrote one handoff only after Play. Migration retained the selected external data path without adding player files to the runtime.

The transfer tests rehashed shared bytes, rejected an incorrect independent digest and a conflicting tag, skipped the second import, checked locked evidence and preserved a corrupt package. A simulated interruption after quarantine was retried against the original proof. The damaged bytes remained separate.

## Real launcher payloads

| Host | Distribution | Storage and offline export checks |
| --- | --- | --- |
| Windows 11 x64 | Installed | 2/2 passed in 21.86 s |
| macOS arm64 | Installed | 2/2 passed in 1.53 s |
| macOS arm64 | Package-managed | 2/2 passed in 1.44 s |

The export test launched the deployed portable entry point with SDK search paths removed, checked its default mode and update owner, and made both installed runtime and archive roots unavailable. A fresh simulated device had zero trusted packages. The test supplied independent fixture checksums, verified all three retained packages, refused automatic offline play and observed one explicit launch from the exported runtime. The game data was synthetic and independent of the installed storage. The exported launcher was real. This isolates trust and storage on each machine. Physical transfer to a second clean computer of the same platform remains unverified.

Windows initially blocked publication when a temporary file retained its handle. An exclusively created file is now closed before guarded publication. The Windows deploy step also places Qt plugins beside the launcher so the exported tree can load them. The macOS standalone bundle passed deep signature verification. NixOS provides the development environment only. See the Debian deployment checks below for the separate Linux build.

## Clean Linux deployment, 2027-01-01

Built the three distribution variants with the Debian 13 system compiler, Qt 6.8.2 and libarchive 3.7.4. Each passed storage and offline_start, including actual export for both installed variants. The portable, installed and package-managed pairs completed in 0.30 s, 0.43 s and 0.44 s respectively.

A separate Debian 13 runtime-only filesystem contained the system runtime libraries and no toolchain, build directory, Nix store or source checkout. In isolated user and mount namespaces, two disposable Debian accounts (UID 1001 and 1002) started installed and package-managed variants from read-only application trees. Both used the same read-only external game folder. Each wrote its own preferences under ~/.config/sa_modern and its own v0.5.0 receipt, runtime and retained package under ~/.local/share/sa_modern. The launcher distribution probes reported the expected update owner.

With networking removed, a clean temporary home and no access to the build tree, the offline_start harness exported the standalone launcher, started its portable distribution probe, hid the old installation, required independent fixture digests and handed off once to the test child after Play. This validates clean userspace on the same Linux kernel. It does not simulate a different CPU or physical computer.
