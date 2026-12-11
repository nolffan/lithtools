# TProcessor.exe (NOLF Tools 001, 1998-05-31): the two sample worlds of the
# 1998 developer setup (os_ltdev.zip of the LithTech FTP dump), processed by
# the shipped exe and by ours with four option sets, must give
# byte-identical .dat files.
#
# TProcessor reads .ed files of version 1245 only (CEditRegion's load,
# 0x4126a5, compares the first DWORD with 0x455188). Of the worlds that we
# have, only os_ltdev's demo.ed and sample1.ed are 1245: the LithTech SDK
# 2.4.2's samples are 1247, the NOLF and AvP2 tools' are 1249.
#
# The command line is "TProcessor <world without .ed> [options]". An option
# starts with - or +, and its name is not case-sensitive (InitProcessOptions,
# 0x42f090). With no option, TProcessor only copies the objects of the .ed
# to the .dat. -bsp makes the BSP, -light lights it, -optimize makes the
# full visibility (PVS). -ProjectDir <dir> gives the folder that the
# texture names start from (the texture lights; without it, -light logs
# "Unable to get texture lights"). -logfile writes <world>_0.log.
#
# TProcessor never exits by itself: at the end it waits for a key
# ("Press a key to exit", a kbhit loop), and its stdout is buffered while
# it runs. Thus each run is stopped when the log has its last line
# ("Number of objects"), which comes after the .dat is closed. The shipped
# exe takes less than 2 seconds for each case; a run that has not finished
# in a minute has failed. The shipped .dat does not change from run to run,
# or with the length of the paths.
#
# The .dat files are compared by tests/datcmp98.py: byte for byte, but for
# the two DWORDs of each poly that the processor never sets (RETAIL_BUGS.md,
# "TProcessor saves two uninitialised DWORDs in each poly"). They hold heap
# garbage, which follows the image layout and the heap.
#
# That exception is itself tested against the shipped exe: a control run of
# it with a larger environment (TPROCESSOR_CONTROL_PAD, 30,000 bytes) must
# agree with the shipped run under the same comparison. The two DWORDs
# follow the heap, and what moves the heap moves them:
# - the environment's size: with the pad, 42 of demo.dat's polies have
#   other values there (45 with -optimize when CONTROL is set); and a
#   CONTROL variable in the environment alone changes 465 of them in the
#   shipped exe's -optimize run, but none in ours;
# - the path, but only past some length and not in each option set: from
#   a directory name 15 characters longer, -optimize gave other values in
#   465 polies, and 7 characters longer gave none; with -bsp, 48 characters
#   longer gave none.
# With the same environment and path the shipped exe gives the same file
# from run to run (six runs of -optimize: identical). The two DWORDs thus
# do not vary by themselves, only with the heap's layout; the image layout
# (the vtable addresses there) differs between the shipped exe and ours in
# any case. The environment moves the heap in each option set, so the
# control uses it. demo is controlled always, in each option set;
# CONTROL=1 controls sample1 too.

SHIPPED="$REFERENCE/nolftools001/Tools/TProcessor.exe"
OURS=${TPROCESSOR_OURS:-$TALON/src/DE/built/Release/TProcessor/TProcessor.exe}
OS_LTDEV="$REFERENCE/os_ltdev"
need "$SHIPPED" "make reference"
need "$OS_LTDEV/demo/Worlds/demo.ed" "make reference (it needs the LithTech FTP dump: build/reference.sh)"
need "$OURS" "make"

suite_tprocessor() {
    local dir="$WORK/tprocessor" w side opts case wd
    rm -rf "$dir"
    for side in ship ours ctl; do
        mkdir -p "$dir/$side/bin"
    done
    cp "$SHIPPED" "$dir/ship/bin/TProcessor.exe"
    cp "$OURS" "$dir/ours/bin/TProcessor.exe"
    cp "$SHIPPED" "$dir/ctl/bin/TProcessor.exe"

    for case in objects bsp light full; do
        case $case in
            objects) opts="" ;;                           # no option: the objects only
            bsp)     opts="-bsp" ;;
            light)   opts="-bsp -light" ;;
            full)    opts="-bsp -light -optimize" ;;       # with lighting and full visibility
        esac
        for w in demo sample1; do
            for side in ship ours; do
                wd="$dir/$side/$case/$w"
                mkdir -p "$wd"
                cp "$OS_LTDEV/$w/Worlds/$w.ed" "$wd/$w.ed"
                # shellcheck disable=SC2086
                if ! run_tool_until 60 "$wd" "${w}_0.log" '^Number of objects' \
                        "$(winpath "$dir/$side/bin/TProcessor.exe")" "$w" -logfile $opts \
                        -ProjectDir "$(winpath "$OS_LTDEV/$w")"; then
                    fail "$case/$w: the $side exe did not finish"; wine_tail "$wd"
                    continue 2
                fi
                [ -f "$wd/$w.dat" ] || { fail "$case/$w: the $side exe wrote no .dat"; wine_tail "$wd"; continue 2; }
            done
            if verdict=$(python3 -I "$TALON/tests/datcmp98.py" "$dir/ship/$case/$w/$w.dat" "$dir/ours/$case/$w/$w.dat"); then
                pass "$case/$w.dat ($(stat -c %s "$dir/ours/$case/$w/$w.dat") bytes): $verdict"
            else
                fail "$case/$w.dat differs: $verdict"
            fi
            if [ "$w" = demo ] || [ -n "${CONTROL:-}" ]; then
                wd="$dir/ctl/$case/$w"
                mkdir -p "$wd"
                cp "$OS_LTDEV/$w/Worlds/$w.ed" "$wd/$w.ed"
                # shellcheck disable=SC2086
                if ! TPROCESSOR_CONTROL_PAD=$(printf '%30000s' '') run_tool_until 60 "$wd" "${w}_0.log" \
                        '^Number of objects' "$(winpath "$dir/ctl/bin/TProcessor.exe")" "$w" -logfile $opts \
                        -ProjectDir "$(winpath "$OS_LTDEV/$w")"; then
                    fail "$case/$w: the control run did not finish"; wine_tail "$wd"
                    continue
                fi
                if verdict=$(python3 -I "$TALON/tests/datcmp98.py" "$dir/ship/$case/$w/$w.dat" "$wd/$w.dat"); then
                    pass "$case/$w.dat, the shipped exe against itself with a larger environment: $verdict"
                else
                    fail "$case/$w.dat, the shipped exe against itself with a larger environment (datcmp98.py's exception is too narrow): $verdict"
                fi
            fi
        done
    done
}
