#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
if [ -e firmware ]; then echo 'firmware already exists; refusing overwrite' >&2; exit 1; fi
git clone --depth 1 --branch v1.10.0 https://github.com/socquique/capsule-radar.git firmware
printf 'Upstream commit: '; git -C firmware rev-parse HEAD
printf 'Review license and dependencies before importing or distributing.\n'
