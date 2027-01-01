# Recovery and offline operation

The Linux Release checkpoint on 2027-01-01 passed all five home targets and offline_install, offline_synthetic and offline_start. Additional checks ran in check_timeout, transaction and upgrade_synthetic.

| Interruption | Verified outcome and next action |
| --- | --- |
| Offline setup or repair | Zero children on refresh. The clean host selected v8.10.0 over v8.9.0 and ignored the incompatible build. Missing executable remained missing until Play offline and Continue. The recorder observed one handoff after authorization. |
| No space | No transfer or start. An actionable shortfall was reported. Changing release identity before Retry required review and produced zero claims. |
| Cancel during download, staging or final verification | No claim or child. On a clean host the runtime stayed uninstalled and the journal cleared. On upgrade the prior receipt and playable inventory were restored. |
| Cancel at Starting | The committed v1.0.0 remained installed. The unclaimed handoff was revoked. Cancel cleared retry intent. |
| Close | The runner test closes at lookup, download, verification, installation and before and after the child claim. No new claim succeeded after close. The already claimed handoff was counted once. |
| Child creation fails | v1.0.0 stayed installed. Retry revalidated it and produced one child without a second transfer. |
| Source disappears or a managed file changes | No additional child. Restore the source via Settings or resolve the conflicting file before retrying. |
| Corrupt replacement | Zero starts from the rejected bytes. Original v1.3.0 was still usable. The independently verified replacement then started once on explicit retry. |

In the Linux replacement run the synthetic saved archive had SHA-256 `0df42298f9964e4a8fb72c10f40bcc218ee4fc0db19d17d2155ab503eb9909d4`. Its replacement had `75690ba1a2ea362aaff58342c010813ff13bdd52e5c65c6c819e5d8342617522`. These are test observations only. Fixtures derive their expectations from the generated archive bytes.
