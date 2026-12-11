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
#
#   build/reference.sh os_ltdev   (on the host: make reference runs it
#                                  before this script's container step)
#
# puts the sample worlds of the 1998 developer setup (os_ltdev.zip of the
# LithTech FTP dump) in out/reference/os_ltdev/: demo and sample1, each its
# world (.ed, version 1245) and its Textures folder, the inputs of
# tests/tprocessor.sh. They are hard links to an installed copy of the dump
# (LITHTOOLS_FTPDUMP, or else ~/src/rez/installed/devtools/lithtech-ftp-dump),
# or copies where a hard link is not possible, and build/os_ltdev.sha256
# pins them. Without the dump, this step tells you and does nothing else.
set -euo pipefail
cd "$(dirname "$0")/.."
export TOOLS_PROJECT="$PWD"
OUT=out/reference

if [ "${1:-}" = os_ltdev ]; then
    src=${LITHTOOLS_FTPDUMP:-$HOME/src/rez/installed/devtools/lithtech-ftp-dump}/os_ltdev/image
    dst=$OUT/os_ltdev
    if (cd "$dst" 2>/dev/null && sha256sum --status -c ../../../build/os_ltdev.sha256); then
        exit 0
    fi
    if [ ! -d "$src" ]; then
        echo "note: no $src (the LithTech FTP dump's os_ltdev.zip, installed):" \
             "out/reference/os_ltdev/ is not made, and tests/tprocessor.sh cannot run" >&2
        exit 0
    fi
    rm -rf "$dst"
    mkdir -p "$dst"
    sed 's/^[0-9a-f]*  \.\///' build/os_ltdev.sha256 | while IFS= read -r f; do
        mkdir -p "$dst/$(dirname "$f")"
        ln "$src/$f" "$dst/$f" 2>/dev/null || cp "$src/$f" "$dst/$f"
    done
    if ! (cd "$dst" && sha256sum --status -c ../../../build/os_ltdev.sha256); then
        echo "error: $dst is not the files build/os_ltdev.sha256 names" >&2
        exit 1
    fi
    echo "out/reference/os_ltdev: $(wc -l <build/os_ltdev.sha256) files, as build/os_ltdev.sha256 pins them"
    exit 0
fi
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
