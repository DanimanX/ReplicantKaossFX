#!/bin/bash
# Build REPLICANT for NTS-3 kaoss pad kit.
# The project lives outside logue-sdk, so SDK paths are overridden here.
set -e
SDK=${LOGUE_SDK:-/Users/danimanx/code/logue-sdk}
cd "$(dirname "$0")"
make "$@" \
  TOOLSDIR=$SDK/tools \
  COMMON_INC_PATH=$SDK/platform/nts-3_kaoss/common \
  COMMON_SRC_PATH=$SDK/platform/nts-3_kaoss/common \
  LDDIR=$SDK/platform/nts-3_kaoss/ld \
  EXTDIR=$SDK/platform/ext