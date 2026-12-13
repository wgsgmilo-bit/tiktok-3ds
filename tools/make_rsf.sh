#!/bin/sh
# Build cia.rsf (makerom exheader description) from the standard homebrew
# template, filling in the values for TikTok 3DS. Run before `make cia`.
set -e

TEMPLATE=https://raw.githubusercontent.com/Steveice10/buildtools/master/3ds/template.rsf
OUT=${1:-cia.rsf}

curl -sSL "$TEMPLATE" -o /tmp/tiktok3ds-template.rsf

sed \
  -e 's|$(APP_TITLE)|TikTok 3DS|' \
  -e 's|$(APP_PRODUCT_CODE)|CTR-P-TTDS|' \
  -e 's|$(APP_CATEGORY)|Application|' \
  -e 's|$(APP_UNIQUE_ID)|0xFF3D5|' \
  -e 's|$(APP_USE_ON_SD)|true|' \
  -e 's|$(APP_ENCRYPTED)|false|' \
  -e 's|$(APP_MEMORY_TYPE)|Application|' \
  -e 's|$(APP_SYSTEM_MODE)|64MB|' \
  -e 's|$(APP_SYSTEM_MODE_EXT)|Legacy|' \
  -e 's|$(APP_CPU_SPEED)|268MHz|' \
  -e 's|$(APP_ENABLE_L2_CACHE)|false|' \
  -e 's|$(APP_VERSION_MAJOR)|1|' \
  /tmp/tiktok3ds-template.rsf > "$OUT"

# the app ships no RomFs, so drop that section
python3 - "$OUT" <<'PY'
import sys
path = sys.argv[1]
lines = open(path).read().split('\n')
out, skip = [], False
for line in lines:
    if line.startswith('RomFs:'):
        skip = True
        continue
    if skip and line.strip() == '':
        skip = False
        continue
    if skip:
        continue
    out.append(line)
open(path, 'w').write('\n'.join(out))
PY

echo "wrote $OUT"
