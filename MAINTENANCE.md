# Maintaining the HTTP image frame

The public fork's default branch is `starter/http-image-retriever`. The `vendor/upstream` branch mirrors Waveshare's `master`. The archive and snapshot branches preserve older layouts.

## Firmware changes

Branch from the current starter, change the sketch, and open a pull request back to the starter. The Frame firmware check compiles both sketches with the board profile in the [README](README.md) and checks the vendor files. Local credentials belong in the ignored config header.

The HTTP client and wake/draw cycle live in `HttpImageRetrieverRunner`. The production sketch includes the 7.3-inch E driver directly so it opens in the IDE from a fresh checkout.

## Waveshare updates

The [sync workflow](.github/workflows/upstream-sync.yml) refreshes the mirror daily at 22:00 UTC and offers a PR when the mirror contains new commits. Use **Run workflow** on the starter for a manual check. If GitHub disables the schedule for inactivity, enable it in Actions and run it once.

1. Review the vendor PR. Run `scripts/check-frame-vendor.sh` on the proposed merge or inspect the Frame firmware check. The script compares exact driver copies and checks reviewed Git blob IDs for the customized files.
2. For an exact-copy difference, copy the listed file from `Arduino_R4/src` to the matching runner path. For a changed baseline, inspect the vendor diff, port applicable changes, and update the reviewed blob in the script. The adapted files are the runner's two `Config/DEV_Config` files and the diagnostic's reduced `Examples/EPD_Test.h`.
3. If edits or conflict resolution are needed, use an integration branch. This also runs PR checks if GitHub omitted them on a PR opened with the default workflow token.

```sh
git fetch origin
git switch -c sync/frame-vendor origin/starter/http-image-retriever
git merge --no-ff origin/vendor/upstream
# Resolve conflicts, refresh copies or review board adaptations here.
scripts/check-frame-vendor.sh
git push -u origin sync/frame-vendor
```

Open the integration PR into the starter. Compare a listed baseline with the current vendor file using `git diff OLD_BLOB "$(git hash-object Arduino_R4/src/Config/DEV_Config.cpp)"` for that path. Merge a passing sync PR with **Create a merge commit** so the next ancestry check recognizes the vendor commits. Close any superseded sync PR after the integration lands.

## Panel diagnostic and hardware verification

Assemble the Waveshare drawing demo as a standalone Arduino sketch. This uses the runner's board configuration and driver, plus the demo, fonts, and GUI from the current vendor tree.

```sh
diagnostic_dir=$(mktemp -d)
scripts/prepare-panel-diagnostic.sh "$diagnostic_dir"
arduino-cli compile --fqbn esp32:esp32:esp32s3:PSRAM=opi "$diagnostic_dir/PanelDiagnostic"
```

Open the generated `PanelDiagnostic.ino` to run it on the frame. It draws the test pattern once, clears the panel, then sleeps the display. Upload the production runner again to resume image retrieval.

For changes to the driver, pins, or memory settings, run the production firmware against the configured server. Check the serial log at 9600 baud for PSRAM detection, a changed version fetching 192,000 bytes, and a successful draw. Confirm the displayed image visually. Leave the version unchanged through the next timer wake and verify that the frame skips the redraw.
