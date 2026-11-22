#!/bin/bash
# The shipped tool binaries in out/reference/: the ground truth the
# scoreboard and the reconstruction tools compare against. Nothing in the
# build reads it, and nothing in it is ever run but by the tests.
#
#   make reference    (build/discs.py install out/reference on the host,
#                      then this script in the build container)
#
# build/discs.py installs the files from your own disc images
# (build/retail-files.txt lists them): out/reference/<release>/ for
# avp2tools, avp2tools_update, avp2tools_update2 and nolftools001, each the
# release's files as its installer lays them out. This script checks them
# against progress/reference.sha256, writes SHA256SUMS over all of them,
# and writes each target's function table.
set -euo pipefail
cd "$(dirname "$0")/.."
export TOOLS_PROJECT="$PWD"
OUT=out/reference
RELEASES="avp2tools avp2tools_update avp2tools_update2 nolftools001"

for n in $RELEASES; do
    [ -d "$OUT/$n" ] || { echo "error: no $OUT/$n: run make reference (build/discs.py)" >&2; exit 3; }
done
# (written beside the tree and moved in, so it does not list itself; it
# must equal progress/reference.sha256, the release files as pinned)
# shellcheck disable=SC2086
(cd "$OUT" && find $RELEASES -type f -print0 | sed -z 's|^|./|' | LC_ALL=C sort -z | xargs -0 sha256sum) >"$OUT.SHA256SUMS"
mv "$OUT.SHA256SUMS" "$OUT/SHA256SUMS"
if ! cmp -s "$OUT/SHA256SUMS" progress/reference.sha256; then
    echo "error: out/reference/ is not the release files progress/reference.sha256 names" >&2
    exit 1
fi
echo "out/reference: $(wc -l <"$OUT/SHA256SUMS") files, as progress/reference.sha256 pins them"

# Each target's function table (tools/enumfuncs.py), as progress/targets.py
# names them: out/reference/<stem>-functions.csv
python3 -I - <<'PY'
import os, subprocess, sys
sys.path.insert(0, 'progress')
import targets
for t in targets.TARGETS:
    if t.get('kind') != 'image':
        continue
    csv = os.path.join(targets.REFERENCE, t['stem'] + '-functions.csv')
    subprocess.run([sys.executable, '-I', '../../ext/tools/enumfuncs.py', t['shipped'], '--csv', csv],
                   check=True, stdout=subprocess.DEVNULL)
    print('wrote', csv)
PY
