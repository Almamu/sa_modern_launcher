# macOS launcher home review

Reviewed on 2027-01-01 by Codex using Apple Silicon, macOS 27.2.1, Apple clang 21, CMake 4.5.1, Qt 6.12.1 Cocoa and libarchive 3.8.7. The replay supplied synthetic state to the running desktop window. The [approved guide](../ui/review.html) and both matrices in the [specification](../spec.md) were the references.

The core suite passed 8/8 and desktop passed 38/38. The staged portable app passed deep strict code signature verification and the packaged banner smoke check. Installed and package-managed apps passed their distribution probes and both storage and portable export / offline start tests in each mode. These runs used temporary profiles and a simulated destination device.

| States | Observations at 100% and 150% |
| --- | --- |
| 01–06 | Native dark appearance, banner, installation and version controls remained legible. The menu distinguished the saved downgrade and the installed tag. Keyboard activation committed once. Escape preserved selection. |
| 07–12 | Notes changes kept focus and the action strip stable. The offline action was explicit. Blocked selections retained recovery controls. |
| 13–17 | Progress and changing text did not resize the window. Known and unknown totals, verification, staging, launch and cancellation kept the correct target. |
| 18–23 | Shortfall, retry and folder correction were readable. Modified assets exposed Continue. |
| 24–28 | Both versions appeared for a newer installation. The copy buttons exposed date and distinct hash prefixes. Play stayed disabled until a choice. Cached notes and version reset were visible. |
| 29–34 | Offline downgrade retained both warnings. Missing pin blocked Play. Closing disabled competing actions. Cached notes and checking were distinguishable. H34 named the installed v1.4.0 and selected v1.3.0 download. |

The 68 Cocoa client captures in `build/h-mac-shots/{1,1.5}` measured 1300 × 1470 and 1950 × 2205 pixels on the Retina display. Reproduce with the [native replay instructions](../quickstart.md) and QT_QPA_PLATFORM=cocoa. The OS title bar is external to the client grab. H03 includes the Qt popup surface composited with the client. The replay exercises keyboard actions with Qt events. It does not measure physical input or user comprehension.

The native 100-package run used 388,292 bytes of synthetic archives. First and repeat process starts responded to Settings in 194 and 193 ms. Maximum selection time with matching cached notes was 6 and 7 ms over 20 changes each. Reuse transferred zero game archive bytes.
