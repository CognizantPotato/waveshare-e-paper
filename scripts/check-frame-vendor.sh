#!/usr/bin/env bash
set -eu
cd "$(dirname "$0")/.."
vendor=Arduino_R4/src
runner=HttpImageRetrieverRunner/src
status=0
for file in Config/Debug.h e-Paper/EPD_7in3e.{cpp,h}; do
    if ! cmp "$vendor/$file" "$runner/$file"; then
        echo "Refresh $runner/$file from $vendor/$file." >&2
        status=1
    fi
done

# Git blob IDs of vendor files reviewed when adapting the board and demo.
while read -r baseline file; do
    actual=$(git hash-object -- "$vendor/$file")
    if [[ "$actual" != "$baseline" ]]; then
        echo "Review $vendor/$file against $baseline and record the reviewed blob ($actual)." >&2
        status=1
    fi
done <<'BASELINES'
af844d14b152ef921d74acdca951e45f270561d1 Config/DEV_Config.cpp
819e3691f819f46e08bcc949515cd6b6c9f6472f Config/DEV_Config.h
29f66041e0b1f67d797e761737058cbb7db3cd28 Examples/EPD_Test.h
BASELINES
exit "$status"
