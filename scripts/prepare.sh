#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
if [[ ! -d firmware ]]; then bash scripts/bootstrap-upstream.sh; fi
test "$(git -C firmware rev-parse HEAD)" = 4754f86e8a3144b80407a1d1fce68129aedd44ab
git -C firmware diff --quiet HEAD
mkdir build-skydar
cd build-skydar
mkdir src
touch src/local.h
cp -R ../firmware/include .
cp ../firmware/{partitions_16MB.csv,LICENSE} .
cp -R ../firmware/src/boards src/
cp ../firmware/src/{*.h,display_st7701.cpp,tca9554.cpp,touch_cst820.cpp} src/
cp ../skydar/{*.h,main.cpp} src/
python3 - <<'PY'
from pathlib import Path
src = Path('../firmware/platformio.ini').read_text()
env = '[env:esp32-s3-lcd-21]'
section = src.split(env,1)[1].split('lib_deps =',1)[0]
section = section.replace('custom_sdkconfig =', 'custom_sdkconfig =\n    CONFIG_MBEDTLS_CERTIFICATE_BUNDLE=y\n    CONFIG_MBEDTLS_CERTIFICATE_BUNDLE_DEFAULT_FULL=y')
Path('platformio.ini').write_text(env+section+'lib_deps =\n    lvgl/lvgl @ 8.4.0\n    bblanchon/ArduinoJson @ 7.4.2\n')
PY
