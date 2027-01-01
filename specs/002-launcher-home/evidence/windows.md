# Launcher home review on Windows

Codex reviewed the [approved guide](../ui/review.html) and [state criteria](../spec.md#visual-review--revision-01)
on 2027-01-01. The test host ran Windows 11 Home 24H2 (10.0.26100.9711)
on an Intel Core i7-7700HQ. The x64 Release build used MSVC 19.41,
Qt 6.9.3, Ninja 1.13.2 and libarchive 3.8.9.

## Visual replay

Build the portable targets in the [quickstart](../quickstart.md) with tests enabled.
With Qt and the runtime DLLs on PATH, run the following in PowerShell from the
build directory. The replay supplies synthetic releases and installation states.
It requires no player files or live network access.

```powershell
$env:QT_QPA_PLATFORM = 'windows'
foreach ($scale in '1','1.5') {
    $env:QT_SCALE_FACTOR = $scale
    $env:SA_CAPTURE_DIR = Join-Path $PWD "final\$scale"
    .\tests\home_replay.exe
    if ($LASTEXITCODE) { throw "Replay failed at $scale" }
}
$env:QT_SCALE_FACTOR = "1"
.\tests\home_workflow.exe "$PWD\tests\child.exe"
```

Local review artifacts are `build/win-home-002/final/{1,1.5}/H01.png` through
`H34.png`. The contact sheets are `build/win-home-002/final/overview-{1,1.5}.jpg`.
Each directory contains 34 distinct captures. All 34 states held a
stable client size at each scale, 650 × 708 pixels at 100% and 971 × 726 pixels
at 150%. The Windows dark theme and Spanish regional date and decimal formats
differ from the guide. On the shorter logical desktop at 150% the artwork
shrinks proportionally with colored margins. The notes area scrolls while the
selector and actions stay visible.

| Revision and states | Observations at both scales |
| --- | --- |
| 01 · H01–H06 | Checking keeps Settings available and blocks Play. Ready, first install and installed states distinguish required transfers from reuse. Alt+Down shows the highlighted choice and availability. Selecting the older saved version names both tags. |
| 01 · H07–H12 | Loading, missing and failed notes clear the prior text. Notes retry leaves Play available. Cached offline play requires explicit consent. Missing versions keep the selection and block Play. Import and retry are visible for offline recovery. |
| 01 · H13–H17 | Known progress shows bytes and percentage. Verification and preparation use activity indicators. Competing actions remain locked through start. Cancellation restores Play without retrying. |
| 01 · H18–H23 | Errors describe file safety, the space shortfall or recovery. Retry and Settings remain readable. Modified assets offer Continue and Settings. |
| 02 · H24–H28 | Latest retains the newer installation. The copy buttons display dates, availability and short digests. Play waits for a choice. The selected copy has a check mark and matching notes. Preference reset remains visible. |
| 02 · H29–H31 | Offline downgrade identifies both tags. An unavailable pin permits recovery but blocks Play. Safe close disables competing actions and explains that no game will start. |
| 02 · H32–H34 | Cached notes keep focus. The Cached label appears without the guide’s additional sentence about checking for updated notes. Pending validation permits selection while blocking Play. The published downgrade identifies both tags and the download size. |

Keyboard replay passed at both scales. Alt+Down opened the menu, Escape left
the choice unchanged, and End and Return committed a new choice. Tab reached
the main controls and Space invoked Settings. Focus stayed on Play during notes
changes and on Cancel through progress updates. The narrow layout test kept
actions inside the window at 430 logical pixels. Long notes scrolled and embedded
HTML, image and link text stayed inert.

## Native workflow and deployment

The portable CTest run passed 39 of 39 tests. The standalone Windows platform
probe ran the real runner and widgets in two fresh processes against 100 synthetic
archives totaling 771,260 bytes. First and repeat process starts reached a
responsive Settings button in 362 and 93 ms. Each process committed 20 choices.
The maximum time through selection and matching cached notes was 32 ms in
each run. The separate workflow measurement reported its first event at 0 ms
and a maximum of 6 ms over 20 selections with zero game transfer. The Play
fixture transferred 7,708 bytes initially and zero on reuse, with two child
handoffs across those attempts. These timings use small archives and an
unflushed OS file cache.

The deployment run preceded the final workflow and replay edits. All three staged executables passed `--check-distribution` with PATH restricted
to System32 and Qt plugin path overrides removed. Installed and package-managed
builds each passed `storage` and `offline_start` with their staged portable
payload. The fixtures migrated three retained archives, exported to a different
directory without player files or preferences, started the exported executable,
changed simulated device identity and reimported the archives before offline
handoff with the original storage unavailable.

## Scope of review

The native Qt Windows plugin reported scale factors 1 and 1.5 over OpenSSH.
Qt warned that resetting process DPI awareness was denied and that an invisible
popup could not grab the mouse. H03 includes the actual Qt popup captured
separately and composited above the selector. The images cover the client area.
Windows owns the caption and its right-hand controls, which are outside the
captures. Physical monitor DPI, mouse grabs, caption placement, separate Windows
logins and interactive play with a real installation still need desktop review.
