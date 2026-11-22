#!/usr/bin/env bash
# The scoreboard: how much of the build is byte-identical to the shipped
# tools, held to what has already been recorded (progress/).
#
#   make progress           (on the host: `build/progress.sh check` in a
#                            container; COMPLETE=1, COVERED=1)
#   make progress-update    (`build/progress.sh update`; ACCEPT_LOSSES=1)
#   make progress-ci        (`build/progress.sh ci`: the check without the
#                            shipped tools)
#
#   check   tools/progress.py, then tools/ratchet.py check: fails if a
#           function recorded in progress/identical.txt no longer matches
#           (COMPLETE=1: also unless every function matches and nothing
#           is unwritten or unplaced; COVERED=1: the latter alone)
#   update  tools/progress.py, then tools/ratchet.py update. Each check
#           also records what it compared against as hashes (--hashes),
#           into progress/hashes/ when every check passes: what `ci`
#           checks against
#   ci      the same checks without the shipped tools (no disc images, no
#           out/reference/), against progress/hashes/ (tools/hashcheck.py,
#           `datacheck.py ci`, `fpconst.py --targets --ci`, `vtabcheck.py
#           --targets --ci`): fails if a function, a resource, a constant, a
#           string, a vtable or a call recorded there is no longer what it
#           was. It compiles nothing and finds no new match (only `update`
#           records one)
#   both    then tools/datacheck.py (the text in our images' data against
#           the shipped images'; progress/data-known.txt) and
#           tools/fpconst.py --targets (the float constants behind masked
#           relocations) and tools/vtabcheck.py --targets (vtables, and the
#           callees and globals placed functions reach;
#           progress/vtab-known.txt): each fails the run on a difference
#           not known
#
# Before anything is scored, out/reference/ is checked against
# progress/reference.sha256, the release files as pinned: a stale or
# altered cache would be scored as if it were the release.
set -e
cd "$(dirname "${BASH_SOURCE[0]}")/.."
# the tools are the repository's (ext/tools/layout.py: this is their project)
TOOLS=../../ext/tools
export TOOLS_PROJECT="$PWD"

mode="${1:-check}"
case "$mode" in
    check|update) ;;
    ci)
        rc=0
        echo "functions and resources (tools/hashcheck.py, progress/hashes/):"
        python3 $TOOLS/hashcheck.py check || rc=1
        echo
        python3 $TOOLS/datacheck.py ci || rc=1
        echo
        echo "float constants (fpconst.py --ci):"
        python3 $TOOLS/fpconst.py --targets --ci || rc=1
        echo
        echo "vtables and wiring (vtabcheck.py --ci):"
        python3 $TOOLS/vtabcheck.py --targets --ci || rc=1
        echo
        if [ $rc = 0 ]; then
            echo "PASS: everything recorded in progress/hashes/ is unchanged (new matches are found only by make progress-update)"
        else
            echo "FAIL: see above"
        fi
        exit $rc ;;
    *) echo "usage: build/progress.sh check|update|ci" >&2; exit 2 ;;
esac
H=
[ "$mode" = update ] && H=--hashes
rm -rf out/progress/hashes

if ! (cd out/reference 2>/dev/null && sha256sum --quiet -c ../../progress/reference.sha256) 2>/dev/null; then
    echo "error: out/reference/ is missing or not the release files progress/reference.sha256 names:" >&2
    echo "  run make reference (it needs your own disc images: build/discs.py)" >&2
    exit 3
fi

python3 $TOOLS/progress.py $H
echo
rc=0
if [ "$mode" = check ]; then
    python3 $TOOLS/ratchet.py check ${COMPLETE:+--complete} ${COVERED:+--covered} || rc=$?
else
    python3 $TOOLS/ratchet.py update ${ACCEPT_LOSSES:+--accept-losses} || rc=$?
fi
echo
python3 $TOOLS/datacheck.py "$mode" $H || rc=1
echo
echo "float constants (fpconst.py):"
python3 $TOOLS/fpconst.py --targets $H || rc=1
# ... and every vtable slot and every call and global our identically placed
# functions reach, against the shipped ones (progress/vtab-known.txt)
echo
echo "vtables and wiring (vtabcheck.py):"
python3 $TOOLS/vtabcheck.py --targets $H || rc=1
# ... and what all of it rested on (the toolchains' digests checked), kept
# with the baseline when one is recorded
echo
python3 $TOOLS/evidence.py || rc=1
[ "$mode" = update ] && cp out/progress/evidence.json progress/evidence.json
# ... and what the checks compared against, for `ci`, once all of them pass
if [ "$mode" = update ]; then
    if [ $rc = 0 ]; then
        mkdir -p progress/hashes
        cp out/progress/hashes/*.tsv progress/hashes/
        echo "recorded progress/hashes/ ($(du -sh progress/hashes | cut -f1)): what make progress-ci checks against"
    else
        echo "progress/hashes/ not recorded: a check failed"
    fi
fi
exit $rc
