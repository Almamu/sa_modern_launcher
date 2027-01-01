# Launcher home review on Linux GNOME

Reviewed 2027-01-01 on NixOS 27.05 with Qt 6.12.0, the Wayland platform plugin
and GNOME Shell / Mutter 51.1 running headlessly on a 1920 × 1200 virtual display.
The reviewer was Codex. The visual references are the [approved state guide](../ui/review.html)
and the [specification matrices](../spec.md#visual-review--revision-01).

## Reproduction and evidence

Build the `home_replay` target using the [quickstart](../quickstart.md). Run the
executable directly in GNOME to use Wayland. The replay starts with synthetic
snapshots, an embedded banner and no user game files. From the repository root
with the desktop build in `build/ui-home`, use the following commands.

```bash
for scale in 1 1.5; do
  QT_QPA_PLATFORM=wayland QT_SCALE_FACTOR="$scale" \
    SA_CAPTURE_DIR="$PWD/build/ui-home/gnome/$scale" \
    "$PWD/build/ui-home/tests/home_replay"
done
```

Local captures are under `build/ui-home/gnome/{1,1.5}/H01.png` through `H34.png`.
The two contact sheets are `build/ui-home/gnome/overview-{1,1.5}.jpg`. Each scale
produced 34 distinct images. All states held the same client size at the tested
scale, 650 × 735 pixels at 100% and 975 × 1103 pixels at 150%.

## Visual and interaction results

| States | Expected and observed at both scales |
| --- | --- |
| 01–06 | The header places Settings left and Close right. The banner, storage and installation row, game version and Play remain visible. A saved downgrade names both versions. The open menu highlights the committed row and shows availability. |
| 07–09 | Loading, empty and failed notes clear the prior text. Notes retry is independent of Play. A long document scrolls inside the reading area. |
| 10–12 | Offline consent is explicit. Missing copies offer import or retry. A missing pin remains visible and blocks Play. |
| 13–17 | Transfer progress shows a percentage with a known total. An unknown total and verification use activity indicators. Competing actions are disabled. Cancelled preparation returns to the actual installed version. |
| 18–23 | Errors retain the game context and expose Retry or Settings. The space case reports the shortfall. Changed assets offer Continue and Settings. |
| 24–28 | Latest resolves to the newer installed version. Distinct checksums and dates identify both copies. Play stays disabled until choice. Saved and replacement states distinguish notes and download need. Reset is visible. |
| 29–34 | Offline downgrade and missing pin preserve context. Safe close locks actions. Cached notes are labeled. Pending validation blocks Play. Published downgrade names both versions and the transfer size. |

Keyboard replay exercised Alt+Down, Escape without commitment, End and Return
to commit, Tab traversal and Space for Settings. Focus stayed on Play during notes
changes and on Cancel during transfer updates. The action strip remained in bounds
when narrowed to 430 logical pixels. The replay also checked 20 alternating
selections for matching notes within one second and verified inert HTML and image
references. This replay measures UI behavior with supplied snapshots. It does
not measure real archive scanning or end-to-end startup latency.

## Limits

The captures show the running Qt client. For H03 the test composites the live Qt
popup above the selector because it occupies a separate surface. Wayland rejects
a compositor grab without a physical input serial. The synthetic events exercised
the widget's selection contract, but compositor-level placement and pointer grabs
remain unverified. Inactive windows have dimmer system colors. No physical input,
user comprehension study or maintainer acceptance is claimed here.
