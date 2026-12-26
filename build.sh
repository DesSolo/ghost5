#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
if [[ ! -x .venv/bin/pio ]]; then
  python3 -m venv .venv
  .venv/bin/python -m pip install platformio==6.2.0
fi
.venv/bin/pio run -d firmware -j 8 -e mks_robin_nano_v1v2
sha256sum firmware/.pio/build/mks_robin_nano_v1v2/Robin_nano35.bin
