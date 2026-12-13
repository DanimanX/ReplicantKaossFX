#!/bin/bash
# Builds all 15 acid FX units. SDK path overridable via LOGUE_SDK.
set -e
SDK=${LOGUE_SDK:-/Users/danimanx/code/logue-sdk}
cd "$(dirname "$0")"
for d in fx/fx[0-9][0-9]_*/; do
  echo "=== building $d ==="
  make -C "$d" clean >/dev/null 2>&1 || true
  make -C "$d" install \
    TOOLSDIR=$SDK/tools \
    COMMON_INC_PATH=$SDK/platform/nts-3_kaoss/common \
    COMMON_SRC_PATH=$SDK/platform/nts-3_kaoss/common \
    LDDIR=$SDK/platform/nts-3_kaoss/ld \
    EXTDIR=$SDK/platform/ext
done
echo "ALL DONE"