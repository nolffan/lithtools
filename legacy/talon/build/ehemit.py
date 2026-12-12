#!/usr/bin/env python3
"""ehemit.py: compile a source again so that it emits its inlines out of line.

    EHEMIT_CMD=<compile command> ehemit.py <need.txt> <source as spelled> <dir>

Part of the EH split stand-in (ehsplit.py). The code of an EH-framed
function comes from the /Ob0 compile, which calls the inline functions
it uses out of line. ehsplit.py brings those out-of-line copies from the
/Ob0 compile too, so they are /Ob0 code. But Monolith's compiler inlined
as usual into a function with no EH frame, an out-of-line copy of an
inline included (NOLF's CPrePoly::GetPlane, 0x42ec20, has GetSurface
inlined). This makes such copies with inlining on:

  - <need.txt> (ehsplit.py --need) names the COMDAT functions that
    ehsplit.py brings from the /Ob0 compile;
  - this writes <dir>/<stem>.cpp, which includes the source and then
    makes the compiler emit each of them: an explicit instantiation for a
    member of a class template, and a global pointer to it for any other
    function; a constructor or destructor of another class, which can't
    be named so, is called from a function compiled without optimization,
    in a second file of its own (<stem>.<1000 + height>.cpp: the copies
    that file emits otherwise have nothing inlined). Virtual functions of
    other classes are left as they are;
  - it compiles that file with EHEMIT_CMD (the normal compile of the
    source) into <dir>/<stem>.obj. A line that doesn't compile (a private
    member, a type the undecorated name doesn't spell as C++) is removed
    and the file compiled again.

ehsplit.py --emit <dir>/<stem>.obj then takes each such function from
there instead of from the /Ob0 compile. The names are undecorated with
Visual C++ .NET 2003's undname.exe (its undecorated names are full; VC6's
give only the name).
"""

import os
import re
import subprocess
import sys

UNDNAME = "/ext/toolchains/msvc-7.10-3077/bin/undname.exe"


def undecorate(names, env):
    out = {}
    for i in range(0, len(names), 50):
        chunk = names[i:i + 50]
        r = subprocess.run(["wine", UNDNAME] + chunk, capture_output=True, text=True,
                           env=env, errors="replace")
        und = re.findall(r'is :- "(.*)"', r.stdout)
        if len(und) != len(chunk):
            raise SystemExit("ehemit: undname gave %d names for %d" % (len(und), len(chunk)))
        out.update(zip(chunk, und))
    return out


def split_top(s, sep):
    """s split at the last sep outside <> and ()."""
    depth = 0
    for i in range(len(s) - 1, -1, -1):
        c = s[i]
        if c in ">)":
            depth += 1
        elif c in "<(":
            depth -= 1
        elif depth == 0 and s.startswith(sep, i):
            return s[:i], s[i + len(sep):]
    return None, s


def clean(t):
    t = re.sub(r"\b(class|struct|union|enum) ", "", t)
    while ">>" in t:
        t = t.replace(">>", "> >")
    return t.strip()


def emit_line(n, und):
    """One line of C++ that makes the compiler emit und, or None."""
    m = re.match(r"^(?:(?:public|protected|private): )?((?:virtual |static )*)(.*?) ?"
                 r"(__thiscall|__cdecl|__stdcall) (.*)\((.*)\)( ?const)? ?$", und)
    if not m:
        return None
    storage, ret, _conv, qual, args, const = m.groups()
    cls, name = split_top(qual, "::")
    args = "" if args == "void" else clean(args)
    ret = clean(ret)
    const = " const" if const else ""
    if cls is not None and "<" in cls:
        # a member of a class template: an explicit instantiation of it
        # (a constructor or destructor is named without its arguments)
        if name.lstrip("~").split("<")[0] == cls.split("::")[-1].split("<")[0]:
            name = name.split("<")[0]
        return "template %s%s::%s(%s)%s;" % (ret + " " if ret else "", clean(cls), name, args, const)
    if not ret or "virtual" in storage or "(" in ret:
        return None
    if cls is None:
        return "%s (*zz_emit_%d)(%s) = &%s;" % (ret, n, args, name)
    if cls.split("::")[-1] == name or name.startswith("~"):
        return None
    if "static" in storage:
        return "%s (*zz_emit_%d)(%s) = &%s::%s;" % (ret, n, args, clean(cls), name)
    return "%s (%s::*zz_emit_%d)(%s)%s = &%s::%s;" % (
        ret, clean(cls), n, args, const, clean(cls), name)


def split_args(args):
    """args split at the top-level commas."""
    out, depth, cur = [], 0, ""
    for c in args:
        if c in "<(":
            depth += 1
        elif c in ">)":
            depth -= 1
        if c == "," and depth == 0:
            out.append(cur.strip())
            cur = ""
        else:
            cur += c
    if cur.strip():
        out.append(cur.strip())
    return out


def call_line(n, und):
    """For a constructor or destructor of a class that is not a template
    (which can't be named any other way): a function that calls it, to be
    compiled without optimization (so the call stays a call and the
    compiler emits the out-of-line copy, compiled as usual), or None."""
    m = re.match(r"^(?:(?:public|protected|private): )?((?:virtual )*)"
                 r"(__thiscall|__cdecl|__stdcall) (.*)\((.*)\) ?$", und)
    if not m:
        return None
    _storage, _conv, qual, args = m.groups()
    cls, name = split_top(qual, "::")
    if cls is None or "<" in cls:
        return None
    cls = clean(cls)
    leaf = cls.split("::")[-1]
    if name == "~" + leaf:
        return "void zz_call_%d(%s *p) { p->%s::~%s(); }" % (n, cls, cls, leaf)
    if name != leaf:
        return None
    vals = []
    for a in split_args("" if args == "void" else clean(args)):
        if a.endswith("&"):
            vals.append("*(%s*)0" % a[:-1].strip())
        else:
            vals.append("(%s)0" % a)
    return "void zz_call_%d() { new %s(%s); }" % (n, cls, ", ".join(vals))


def compile_tu(cmd, fo, spelled, win, src, cpp, obj, lines):
    """Compile lines (name, C++) after an include of the source; returns
    the names of the lines that compile."""
    ecmd = cmd.replace(fo, "'/Fo%s\\'" % win(os.path.dirname(obj))).replace(
        "'%s'" % spelled, "'%s'" % win(cpp))
    head = ['#include "%s"' % src, ""]
    stem = os.path.splitext(os.path.basename(cpp))[0]
    for _ in range(12):
        open(cpp, "w").write("\n".join(head + [l for _, l in lines]) + "\n")
        if os.path.exists(obj):
            os.remove(obj)
        r = subprocess.run(["bash", "-c", ecmd], capture_output=True, text=True, errors="replace")
        if r.returncode == 0 and os.path.exists(obj):
            return [name for name, _ in lines]
        bad = set()
        base = re.escape(stem + ".cpp")
        for l in (r.stdout + r.stderr).splitlines():
            for pat in (base + r"\((\d+)\)", r'at line (\d+) of "[^"]*' + base + '"'):
                for x in re.findall(pat, l, re.I):
                    bad.add(int(x) - len(head) - 1)
        bad = {b for b in bad if 0 <= b < len(lines)}
        if not bad:
            sys.stderr.write(r.stdout + r.stderr)
            raise SystemExit("ehemit: %s does not compile" % cpp)
        lines = [l for i, l in enumerate(lines) if i not in bad]
    raise SystemExit("ehemit: %s does not compile" % cpp)


def main():
    if len(sys.argv) != 4 or "EHEMIT_CMD" not in os.environ:
        sys.exit(__doc__)
    need, spelled, outdir = sys.argv[1:]
    cmd = os.environ["EHEMIT_CMD"]
    root = os.getcwd()
    stem = os.path.splitext(os.path.basename(spelled.replace("\\", "/")))[0]
    m = re.match(r"cd (\S+) && ", cmd)
    projdir = m.group(1)
    pfx = re.search(r"WINEPREFIX=(\S+)", cmd).group(1)
    env = dict(os.environ, WINEPREFIX=pfx)

    def win(path):
        rel = os.path.relpath(os.path.abspath(path), os.path.join(root, "src"))
        return "s:\\" + rel.replace("/", "\\")

    src = win(os.path.join(root, projdir, spelled.replace("\\", "/")))
    os.makedirs(outdir, exist_ok=True)

    need = [l.split() for l in open(need) if l.strip()]
    need = [(int(h), name) for h, name in need if name.startswith("?")]
    und = undecorate([name for _, name in need], env) if need else {}
    fo = "'/Fo..\\..\\built\\Release\\tools\\ProcessorNOLF\\'"
    if fo not in cmd or ("'%s'" % spelled) not in cmd:
        raise SystemExit("ehemit: can't place the emit compile in the command")
    manifest = []
    for h in sorted({h for h, _ in need}):
        lines, calls = [], []
        for n, (h2, name) in enumerate(need):
            if h2 != h:
                continue
            line = emit_line(n, und[name])
            if line:
                lines.append((name, line))
            else:
                line = call_line(n, und[name])
                if line:
                    calls.append((name, line))
        # the calls in a compile of their own (numbered 1000 + height), in
        # functions compiled without optimization (#pragma optimize applies
        # to the functions defined after it): the copies the other lines
        # emit there would come out without inlining
        tus = [(h, lines)]
        if calls:
            tus.append((1000 + h, [("", '#pragma optimize("", off)')] + calls))
        for k, tlines in tus:
            if not tlines:
                continue
            cpp = os.path.join(outdir, "%s.%d.cpp" % (stem, k))
            obj = os.path.join(outdir, "%s.%d.obj" % (stem, k))
            for name in compile_tu(cmd, fo, spelled, win, src, cpp, obj, tlines):
                if name:
                    manifest.append("%d %s\n" % (k, name))
    open(os.path.join(outdir, stem + ".txt"), "w").write("".join(manifest))


if __name__ == "__main__":
    main()
