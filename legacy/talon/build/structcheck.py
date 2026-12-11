#!/usr/bin/env python3
"""Compare the structure of a shipped function with ours, when the compilers
differ, or where the bytes do not match yet (for example a TProcessor.exe
function that is written but not yet byte-identical).

    build/structcheck.py <target stem> <ship addr> <our symbol> [--size=N]
    build/structcheck.py <target stem> --pairs=<file>

The two sides are the linked images: the shipped image (progress/targets.py)
and ours, with our link map (<image>.map, /MAP) for our symbols. A pairs file
has one function on each line, "<ship addr> <our symbol> [<ship size>]" (a
'#' starts a comment; the size, where the function table's row is not the
whole function); the calls between paired functions then compare by name.

For each function these features are read from the instructions and compared:

  calls     the called functions, in order: an import by its name, a paired
            function by its symbol, another one as '?'
  fields    the displacements of the memory operands whose base is not esp
            or ebp (the field offsets the function uses), as a multiset
  consts    the immediates, as a multiset (not the stack adjustments, not
            addresses in the image)
  data      what the image addresses point at: a string by its text, a
            floating-point constant by its value, other data as 'data'
  branches  the conditional jumps, the backward jumps (the loops), the
            indirect jumps (the switch tables) and the returns, as counts

Each feature gets a score from 0 to 1 (1: the same); the function's score is
their mean. A score near 1 with different bytes is the compiler's work; a low
feature names what to read with build/fndiff.sh.
"""
import bisect
import csv
import difflib
import os
import re
import struct
import subprocess
import sys
import tempfile
from collections import Counter

TALON = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(TALON, 'progress'))
import targets                                   # noqa: E402


class Image:
    def __init__(self, path):
        self.d = open(path, 'rb').read()
        d = self.d
        pe = struct.unpack_from('<I', d, 0x3c)[0]
        ns = struct.unpack_from('<H', d, pe + 6)[0]
        opt = struct.unpack_from('<H', d, pe + 20)[0]
        self.base = struct.unpack_from('<I', d, pe + 52)[0]
        self.secs = []
        for i in range(ns):
            s = pe + 24 + opt + i * 40
            name = d[s:s + 8].rstrip(b'\0').decode('latin-1')
            vs, va, rs, rp = struct.unpack_from('<IIII', d, s + 8)
            self.secs.append((name, self.base + va, max(vs, rs), rp, rs))
        self.imports = self._imports(pe)

    def off(self, a):
        for name, va, size, rp, rs in self.secs:
            if va <= a < va + size:
                return rp + (a - va) if a - va < rs else None
        return None

    def sec(self, a):
        for name, va, size, rp, rs in self.secs:
            if va <= a < va + size:
                return name
        return None

    def read(self, a, n):
        o = self.off(a)
        return self.d[o:o + n] if o is not None else None

    def _imports(self, pe):
        out = {}
        rva = struct.unpack_from('<I', self.d, pe + 24 + 104)[0]
        if not rva:
            return out
        a = self.base + rva
        while True:
            ent = self.read(a, 20)
            if not ent or ent == b'\0' * 20:
                break
            oft, _, _, _, ft = struct.unpack('<IIIII', ent)
            t, i = (oft or ft), 0
            while True:
                v = struct.unpack('<I', self.read(self.base + t + i * 4, 4))[0]
                if not v:
                    break
                if not v & 0x80000000:
                    nm = self.read(self.base + v + 2, 64).split(b'\0')[0]
                    out[self.base + ft + i * 4] = nm.decode('latin-1')
                i += 1
            a += 20
        return out

    def cstr(self, a):
        b = self.read(a, 256)
        if not b or b'\0' not in b:
            return None
        s = b.split(b'\0')[0]
        if len(s) >= 2 and all(32 <= c < 127 or c in (9, 10, 13) for c in s):
            return s.decode('latin-1')
        return None


def disasm(img, start, end):
    with tempfile.NamedTemporaryFile(suffix='.bin') as f:
        f.write(img.read(start, end - start))
        f.flush()
        out = subprocess.run(['objdump', '-D', '-b', 'binary', '-m', 'i386',
                              '--adjust-vma=0x%x' % start, f.name],
                             capture_output=True, text=True).stdout
    ins = []
    for l in out.splitlines():
        m = re.match(r'\s+([0-9a-f]+):\t[0-9a-f ]+\t(.*)', l)
        if m:
            ins.append((int(m.group(1), 16), m.group(2).strip()))
    return ins


# the thunks and jumps of the import table: jmp *imp
def import_of(img, a):
    if a in img.imports:
        return img.imports[a]
    b = img.read(a, 6)
    if b and b[:2] == b'\xff\x25':
        return img.imports.get(struct.unpack('<I', b[2:])[0])
    return None


def features(img, start, end, names):
    f = {'calls': [], 'fields': Counter(), 'consts': Counter(),
         'data': Counter(), 'branches': Counter()}
    lo, hi = img.secs[0][1], img.secs[-1][1] + img.secs[-1][2]
    for a, t in disasm(img, start, end):
        op = t.split()[0] if t else ''
        if op == 'call':
            m = re.search(r'0x([0-9a-f]+)$', t)
            m2 = re.search(r'\*0x([0-9a-f]+)', t)
            if m2:
                f['calls'].append(import_of(img, int(m2.group(1), 16)) or '?')
            elif m:
                c = int(m.group(1), 16)
                f['calls'].append(import_of(img, c) or names.get(c, '?') if not isinstance(names, LibNames) else import_of(img, c) or names[c])
            else:
                f['calls'].append('*')
            continue
        if op.startswith('j'):
            m = re.search(r'0x([0-9a-f]+)$', t)
            if op == 'jmp' and '*' in t:
                f['branches']['switch'] += 1
            elif m and op != 'jmp':
                f['branches']['jcc'] += 1
                if int(m.group(1), 16) <= a:
                    f['branches']['loop'] += 1
            elif m and int(m.group(1), 16) <= a:
                f['branches']['loop'] += 1
            continue
        if op.startswith('ret'):
            f['branches']['ret'] += 1
            continue
        # field offsets: disp(%reg) with a base that is not esp/ebp
        for d, base in re.findall(r'(-?0x[0-9a-f]+)\(%(e[a-z]{2})', t):
            if base not in ('esp', 'ebp'):
                f['fields'][int(d, 16)] += 1
        for v in re.findall(r'\$0x([0-9a-f]+)', t):
            v = int(v, 16)
            if lo <= v < hi:
                s = img.cstr(v)
                f['data'][('s:' + s) if s else 'data'] += 1
            elif not re.search(r'%esp$', t):
                f['consts'][v] += 1
        # absolute memory operands (no register): floats or globals
        for v in re.findall(r'(?<![\$\w])0x([0-9a-f]{6,8})(?![\w(])', t):
            v = int(v, 16)
            if not lo <= v < hi or op.startswith('call'):
                continue
            if op.startswith('f') and img.sec(v) not in ('.text',):
                n = 8 if op.endswith('l') else 4
                b = img.read(v, n)
                if b:
                    x = struct.unpack('<d' if n == 8 else '<f', b)[0]
                    f['data']['f:%g' % x] += 1
                    continue
            s = img.cstr(v)
            f['data'][('s:' + s) if s else 'data'] += 1
    return f


def msim(a, b):
    na, nb = sum(a.values()), sum(b.values())
    if not na and not nb:
        return 1.0
    return 2 * sum((a & b).values()) / (na + nb)


def score(fs, fo):
    s = {}
    s['calls'] = difflib.SequenceMatcher(None, fs['calls'], fo['calls']).ratio() \
        if fs['calls'] or fo['calls'] else 1.0
    for k in ('fields', 'consts', 'data', 'branches'):
        s[k] = msim(fs[k], fo[k])
    return s


def load_map(path):
    syms, lib = [], set()
    for l in open(path, errors='replace'):
        m = re.match(r'\s*0001:[0-9a-f]{8}\s+(\S+)\s+([0-9a-f]{8})\s+f?\s*(\S+)', l)
        if m:
            syms.append((int(m.group(2), 16), m.group(1)))
            if ':' in m.group(3):
                lib.add(int(m.group(2), 16))
    # one name for each address: the first that the map gives (an alias
    # such as _kbhit/__kbhit names one function)
    seen, out = set(), []
    for a, n in syms:
        if a not in seen:
            seen.add(a)
            out.append((a, n))
    out.sort()
    return out, lib


class LibNames(dict):
    """Names the shipped image's calls into the libraries (StdLith, the C
    runtime): the same code as ours, at other addresses. A shipped target
    gets the name of our library function whose first 48 bytes are nearest
    to its own, if at most 10 of them differ (a call's or jump's
    offset left out) (the addresses in them)."""
    def __init__(self, ship, ours, syms, lib, pairs):
        super().__init__(pairs)
        self.ship = ship
        self.sigs = [(n, ours.read(a, 48)) for a, n in syms if a in lib]

    def __missing__(self, a):
        b = self.ship.read(a, 48)
        best, name = 11, '?'
        if b:
            for n, o in self.sigs:
                if o:
                    # the rel32 of a call or jmp differs by the placement
                    skip = set()
                    for i, x in enumerate(o[:-4]):
                        if x in (0xe8, 0xe9) and b[i] == x:
                            skip.update(range(i + 1, i + 5))
                    d = sum(x != y for i, (x, y) in enumerate(zip(b, o))
                            if i not in skip)
                    if d < best:
                        best, name = d, n
        self[a] = name
        return name


def main():
    args = [a for a in sys.argv[1:] if not a.startswith('--')]
    opts = dict(a.split('=', 1) if '=' in a else (a, True)
                for a in sys.argv[1:] if a.startswith('--'))
    if not args:
        sys.exit(__doc__)
    t = next(t for t in targets.TARGETS if t['stem'] == args[0])
    os.chdir(TALON)
    ship = Image(t['shipped'])
    ours = Image(t['built'])
    syms, lib = load_map(os.path.splitext(t['built'])[0] + '.map')
    addr_of = {n: a for a, n in syms}
    starts = [a for a, _ in syms]
    rows = {int(r['addr'], 16): int(r['size'])
            for r in csv.DictReader(open('out/reference/%s-functions.csv' % t['stem']))}

    pairs, sizes = [], {}
    if '--pairs' in opts:
        for l in open(opts['--pairs']):
            l = l.split('#')[0].split()
            if len(l) >= 2:
                pairs.append((int(l[0], 16), l[1]))
                if len(l) >= 3:
                    sizes[int(l[0], 16)] = int(l[2], 0)
    else:
        pairs.append((int(args[1], 16), args[2]))
        if '--size' in opts:
            sizes[pairs[0][0]] = int(opts['--size'], 0)
    ship_names = LibNames(ship, ours, syms, lib, {a: n for a, n in pairs})
    our_names = {a: n for a, n in syms}

    total = []
    for sa, sym in pairs:
        if sym not in addr_of:
            print('%08x %-40s not in our map' % (sa, sym))
            continue
        oa = addr_of[sym]
        se = sa + sizes.get(sa, rows.get(sa, 0))
        i = bisect.bisect_right(starts, oa)
        oe = starts[i] if i < len(starts) else oa + 0x1000
        fs = features(ship, sa, se, ship_names)
        fo = features(ours, oa, oe, our_names)
        s = score(fs, fo)
        mean = sum(s.values()) / len(s)
        total.append(mean)
        print('%08x %-40s %.2f  ' % (sa, sym[:40], mean) +
              ' '.join('%s=%.2f' % kv for kv in s.items()))
        if len(pairs) == 1:
            for k in ('calls',):
                print('  ship %s: %s' % (k, ' '.join(fs[k])))
                print('  ours %s: %s' % (k, ' '.join(fo[k])))
            for k in ('fields', 'consts', 'data', 'branches'):
                only_s, only_o = fs[k] - fo[k], fo[k] - fs[k]
                if only_s or only_o:
                    fmt = (lambda c: ' '.join('%s%s' % (hex(x) if isinstance(x, int) else x,
                                                         '' if n == 1 else '*%d' % n)
                                              for x, n in sorted(c.items(), key=str)))
                    print('  %s only shipped: %s' % (k, fmt(only_s)))
                    print('  %s only ours:    %s' % (k, fmt(only_o)))
    if len(total) > 1:
        print('%d functions, mean score %.3f' % (len(total), sum(total) / len(total)))


if __name__ == '__main__':
    main()
