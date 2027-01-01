# Desktop validation

## Direct game data revision, 2027-01-01

See the [96 UI 05 captures](ui05.md). The extended replay produced 70 states at each scale on each host. It checks long path wrapping, Retry focus, keyboard traversal, close events and Return after offline installation. Full verification filenames now fit after correcting a clipped build suffix. The first Windows offscreen run lacked fonts. The linked captures use the Windows platform plugin. Cocoa replay at Retina ratios 2 and 3 passed after disabling native modal alerts in the test only. Production keeps native alerts.

Native dialog spacing and button order vary. The V07 migration dialog now shows the destination and a live count of verified archives, including those already copied on a previous attempt. Cancel provides the same safe interruption as closing the dialog. The Cocoa views show visible focus and contrasting text on the dark palette. System alert decorations remain outside the widget captures. The older evidence below describes the earlier launcher.

## Earlier desktop baseline

Compare the client-area images with the [approved guide](../ui/review.html).
Each link opens the running Qt widget at the indicated scale. These captures
exclude compositor title bars and do not establish native decoration approval.

| State | Windows 11 | GNOME Wayland | macOS |
| --- | --- | --- | --- |
| S01 | [100%](captures/windows/1/S01.png) · [150%](captures/windows/1.5/S01.png) | [100%](captures/gnome/1/S01.png) · [150%](captures/gnome/1.5/S01.png) | [100%](captures/macos/1/S01.png) · [150%](captures/macos/1.5/S01.png) |
| S02 | [100%](captures/windows/1/S02.png) · [150%](captures/windows/1.5/S02.png) | [100%](captures/gnome/1/S02.png) · [150%](captures/gnome/1.5/S02.png) | [100%](captures/macos/1/S02.png) · [150%](captures/macos/1.5/S02.png) |
| S03 | [100%](captures/windows/1/S03.png) · [150%](captures/windows/1.5/S03.png) | [100%](captures/gnome/1/S03.png) · [150%](captures/gnome/1.5/S03.png) | [100%](captures/macos/1/S03.png) · [150%](captures/macos/1.5/S03.png) |
| S04 | [100%](captures/windows/1/S04.png) · [150%](captures/windows/1.5/S04.png) | [100%](captures/gnome/1/S04.png) · [150%](captures/gnome/1.5/S04.png) | [100%](captures/macos/1/S04.png) · [150%](captures/macos/1.5/S04.png) |
| S05 | [100%](captures/windows/1/S05.png) · [150%](captures/windows/1.5/S05.png) | [100%](captures/gnome/1/S05.png) · [150%](captures/gnome/1.5/S05.png) | [100%](captures/macos/1/S05.png) · [150%](captures/macos/1.5/S05.png) |
| S06 | [100%](captures/windows/1/S06.png) · [150%](captures/windows/1.5/S06.png) | [100%](captures/gnome/1/S06.png) · [150%](captures/gnome/1.5/S06.png) | [100%](captures/macos/1/S06.png) · [150%](captures/macos/1.5/S06.png) |
| S07 | [100%](captures/windows/1/S07.png) · [150%](captures/windows/1.5/S07.png) | [100%](captures/gnome/1/S07.png) · [150%](captures/gnome/1.5/S07.png) | [100%](captures/macos/1/S07.png) · [150%](captures/macos/1.5/S07.png) |
| S08 | [100%](captures/windows/1/S08.png) · [150%](captures/windows/1.5/S08.png) | [100%](captures/gnome/1/S08.png) · [150%](captures/gnome/1.5/S08.png) | [100%](captures/macos/1/S08.png) · [150%](captures/macos/1.5/S08.png) |
| S09 | [100%](captures/windows/1/S09.png) · [150%](captures/windows/1.5/S09.png) | [100%](captures/gnome/1/S09.png) · [150%](captures/gnome/1.5/S09.png) | [100%](captures/macos/1/S09.png) · [150%](captures/macos/1.5/S09.png) |
| S09b | [100%](captures/windows/1/S09b.png) · [150%](captures/windows/1.5/S09b.png) | [100%](captures/gnome/1/S09b.png) · [150%](captures/gnome/1.5/S09b.png) | [100%](captures/macos/1/S09b.png) · [150%](captures/macos/1.5/S09b.png) |
| S10 | [100%](captures/windows/1/S10.png) · [150%](captures/windows/1.5/S10.png) | [100%](captures/gnome/1/S10.png) · [150%](captures/gnome/1.5/S10.png) | [100%](captures/macos/1/S10.png) · [150%](captures/macos/1.5/S10.png) |
| S11 | [100%](captures/windows/1/S11.png) · [150%](captures/windows/1.5/S11.png) | [100%](captures/gnome/1/S11.png) · [150%](captures/gnome/1.5/S11.png) | [100%](captures/macos/1/S11.png) · [150%](captures/macos/1.5/S11.png) |
| S12 | [100%](captures/windows/1/S12.png) · [150%](captures/windows/1.5/S12.png) | [100%](captures/gnome/1/S12.png) · [150%](captures/gnome/1.5/S12.png) | [100%](captures/macos/1/S12.png) · [150%](captures/macos/1.5/S12.png) |
| S13 | [100%](captures/windows/1/S13.png) · [150%](captures/windows/1.5/S13.png) | [100%](captures/gnome/1/S13.png) · [150%](captures/gnome/1.5/S13.png) | [100%](captures/macos/1/S13.png) · [150%](captures/macos/1.5/S13.png) |
| S14 | [100%](captures/windows/1/S14.png) · [150%](captures/windows/1.5/S14.png) | [100%](captures/gnome/1/S14.png) · [150%](captures/gnome/1.5/S14.png) | [100%](captures/macos/1/S14.png) · [150%](captures/macos/1.5/S14.png) |
| S15 | [100%](captures/windows/1/S15.png) · [150%](captures/windows/1.5/S15.png) | [100%](captures/gnome/1/S15.png) · [150%](captures/gnome/1.5/S15.png) | [100%](captures/macos/1/S15.png) · [150%](captures/macos/1.5/S15.png) |
| S16 | [100%](captures/windows/1/S16.png) · [150%](captures/windows/1.5/S16.png) | [100%](captures/gnome/1/S16.png) · [150%](captures/gnome/1.5/S16.png) | [100%](captures/macos/1/S16.png) · [150%](captures/macos/1.5/S16.png) |
| S17 | [100%](captures/windows/1/S17.png) · [150%](captures/windows/1.5/S17.png) | [100%](captures/gnome/1/S17.png) · [150%](captures/gnome/1.5/S17.png) | [100%](captures/macos/1/S17.png) · [150%](captures/macos/1.5/S17.png) |
| S18 | [100%](captures/windows/1/S18.png) · [150%](captures/windows/1.5/S18.png) | [100%](captures/gnome/1/S18.png) · [150%](captures/gnome/1.5/S18.png) | [100%](captures/macos/1/S18.png) · [150%](captures/macos/1.5/S18.png) |
| S19 | [100%](captures/windows/1/S19.png) · [150%](captures/windows/1.5/S19.png) | [100%](captures/gnome/1/S19.png) · [150%](captures/gnome/1.5/S19.png) | [100%](captures/macos/1/S19.png) · [150%](captures/macos/1.5/S19.png) |
| S20 | [100%](captures/windows/1/S20.png) · [150%](captures/windows/1.5/S20.png) | [100%](captures/gnome/1/S20.png) · [150%](captures/gnome/1.5/S20.png) | [100%](captures/macos/1/S20.png) · [150%](captures/macos/1.5/S20.png) |
| S21 | [100%](captures/windows/1/S21.png) · [150%](captures/windows/1.5/S21.png) | [100%](captures/gnome/1/S21.png) · [150%](captures/gnome/1.5/S21.png) | [100%](captures/macos/1/S21.png) · [150%](captures/macos/1.5/S21.png) |
| S21b | [100%](captures/windows/1/S21b.png) · [150%](captures/windows/1.5/S21b.png) | [100%](captures/gnome/1/S21b.png) · [150%](captures/gnome/1.5/S21b.png) | [100%](captures/macos/1/S21b.png) · [150%](captures/macos/1.5/S21b.png) |
| S21c | [100%](captures/windows/1/S21c.png) · [150%](captures/windows/1.5/S21c.png) | [100%](captures/gnome/1/S21c.png) · [150%](captures/gnome/1.5/S21c.png) | [100%](captures/macos/1/S21c.png) · [150%](captures/macos/1.5/S21c.png) |
| S22 | [100%](captures/windows/1/S22.png) · [150%](captures/windows/1.5/S22.png) | [100%](captures/gnome/1/S22.png) · [150%](captures/gnome/1.5/S22.png) | [100%](captures/macos/1/S22.png) · [150%](captures/macos/1.5/S22.png) |

## Reproduction and observations

On 2026-12-31 the replay and warnings executables ran on Windows 11 24H2
x64 with Qt 6.8.3 using the Windows plugin in an SSH session, and on NixOS
x86-64 with Qt 6.12 and GNOME Shell 51.1 on a virtual Wayland monitor.
Windows reported a DPI awareness warning. The captured 420 and 630 pixel
widths confirm that both scale factors applied. GNOME captures show the
inactive window palette. Check foreground contrast and focus with a player.

On macOS 27.2.1 arm64, Qt 6.12.1 used the native Cocoa plugin. The
Retina screen reported pixel ratios of 2 and 3. The 100% and 150% images
are 840 and 1,260 pixels wide. The original Cocoa run skipped buttons
during Tab navigation. Explicit keyboard focus on the actions fixed this.
The replay and warning tests then passed at both scales.

The replay checks button availability, Retry focus, Tab traversal, close
dispatch, plain text, progress semantics and a long path with spaces. The
warnings test checks Return on each focused button. Windows and GNOME use
the focused action. On macOS Return defaults to Retry.

Run the binaries directly in a desktop session so the platform plugin is
selected by the host. CTest forces offscreen rendering for automated runs.

```sh
for scale in 1 1.5; do
  export QT_SCALE_FACTOR=$scale SA_CAPTURE_DIR="$PWD/build/native/host/$scale"
  build/desktop/tests/replay
  build/desktop/tests/warnings
done
```

On Windows use the corresponding .exe files and PowerShell environment
variables. Use the Release subdirectory for multi-configuration generators.
Confirm native window controls, Alt+F4 or Command+Q, physical keyboard focus,
and the actual monitor scale during manual review.

## Client-area comparison on 2026-12-31

I compared the 25 states in the table at both scales on each platform with
the UI 01 and UI 02 guides. The contact sheets showed no obvious clipping,
overlap or missing actions. I also inspected individual warning and error
captures at full size. This review covers the layout visible in the captures.

| States | Observations across Windows, GNOME and macOS at both scales |
| --- | --- |
| S01–S06, S20 | Busy states have no decision buttons. S02 shows a percentage and byte totals. S03 shows only received bytes and an indeterminate bar. |
| S07–S08 | Only these warnings offer Play installed. Windows puts Retry first and Exit last. GNOME and macOS put Quit first and Retry last. |
| S09, S09b | Both block play. S09 names the executable to check and asks for file restoration. The guide describes the executable as missing. |
| S10–S19, S21–S22, S21b, S21c | Error indicators, recovery instructions and two actions remain visible. S10 names the executable and omits the guide's suggestion to run from another folder. |

Almamu approved the appearance of the implemented UI on 2026-12-31 after
the S09 and S10 wording differences were reported. Windows and
macOS used dark palettes. Check foreground GNOME text and control contrast,
native decorations and physical keyboard behavior before signing off.

## Stable download window, 2027-01-01

Before the fix, the progress test observed a hide or resize during transfer updates on Cocoa and Linux. Each tick now updates the existing progress bar and a single-line byte counter. The window recalculates its layout when entering or leaving the transfer. No intermediate window resize or progress-bar hide was observed as bytes crossed unit boundaries and the stream acquired a total. The ten-second test first advanced after 106 ms and 104 ms on macOS, and 87 ms and 92 ms on Windows, at 100% and 150% respectively. Both scales passed on Linux.

| Cocoa scale | Known size | Streaming | Client area |
| --- | --- | --- | --- |
| 100% | [S02](progress-macos/1/S02.png) | [S03](progress-macos/1/S03.png) | 840 × 300 physical pixels |
| 150% | [S02](progress-macos/1.5/S02.png) | [S03](progress-macos/1.5/S03.png) | 1260 × 450 physical pixels |

Both states occupied 420 × 150 logical pixels. The focused Retry button, keyboard traversal, long paths, close handling and Return after offline installation were exercised by replay. Windows used its native dark style, macOS used Cocoa dark appearance and GNOME used Wayland. The screenshots support visual comparison. They do not measure display calibration or certify a contrast ratio.
