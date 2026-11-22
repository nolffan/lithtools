#!/usr/bin/env python3
"""Install the shipped tools from your own disc images, and check them.

  build/discs.py install <outdir> [file ...]
  build/discs.py verify  <outdir>
  build/discs.py find    [file ...]

The shipped tools are the ground truth that `make progress` scores the
reconstruction against and that `make test` runs ours beside. They are:

  - the AvP2 Editing Tools v1.0 (2001-12-14) and its Updates 1
    (2002-01-31) and 2 (2002-05-06): the three InstallShield 6
    self-extractors in the Tools folder of the Aliens versus Predator 2:
    Primal Hunt disc (Europe, or USA);
  - the NOLF Tools 001 (January 2001): Game/NOLFTools001.exe on disc 2 of
    No One Lives Forever, Game of the Year Edition (a zip self-extractor).

No part of them is in this repository. build/retail-files.txt is the list
of their files: for each file, its size, its SHA-256, and where its bytes
are in which setup program, and where each setup program is on which disc.
This script uses that list and nothing else to install the tools, as
their setups do. It runs nothing from the discs.

The files are the ones you give on the command line. If you give no files,
the script looks in $LITHTOOLS_ISOS, or else in isos/ at the root of the
repository. Each file can be:

  .iso   a plain disc image, 2048-byte sectors (your own rip, for example)
  .bin   a raw disc image, 2352-byte sectors, MODE1 or MODE2 Form 1 (a
         redump dump, for example)
  .cue   a cue sheet: the .bin it names is used
  .zip   a zip that holds one such .bin or .iso (it is read in place;
         nothing is unpacked to the disk)
  .exe   one of the four setup programs itself, as it is on the disc

A disc is recognised by the volume label and the volume size in its file
system, and a setup program by its size and SHA-256. A disc image does not
have to be identical to a known image: every setup program read from it,
and every file that the install writes, is checked against the list (its
size and its SHA-256). Thus any correct copy of the discs works.

`install` writes every file of the list into <outdir> (the build uses
out/reference/). A file that is already correct stays, and when all of them
are, no disc image is read. Each file is written to <name>.part, checked,
and then renamed. `verify` checks every file of the list in <outdir>: exit
status 0 if all are there and correct, 1 if not. `find` shows which file is
which disc or setup program.

Exit status 3 if a disc image is missing: the message tells you what to
supply.
"""
import hashlib
import os
import struct
import sys
import zipfile
import zlib

TALON = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
REPO = os.path.dirname(os.path.dirname(TALON))
LIST = os.path.join(TALON, "build", "retail-files.txt")
SECTOR = 2048
RAW_SECTOR = 2352
RAW_HEAD = 16                               # sync (12) + header (4), MODE1
RAW_HEAD_XA = 24                            # and a subheader (8), MODE2 Form 1
SYNC = b"\x00" + b"\xff" * 10 + b"\x00"
CHUNK = 1 << 20
EXTS = (".iso", ".bin", ".cue", ".zip", ".exe")


class Disc:
    """One disc of the list ("D")."""
    def __init__(self, ident, label, blocks, size, sha, redump, name):
        self.id, self.label, self.blocks = ident, label, int(blocks)
        self.size, self.sha, self.redump, self.name = int(size), sha, redump, name


class Setup:
    """One setup program of the list ("E"), and where it is ("L")."""
    def __init__(self, ident, size, sha, path):
        self.id, self.size, self.sha, self.path = ident, int(size), sha, path
        self.at = {}                        # disc id -> offset


class File:
    """One file of the install ("F"), and how to read it ("W")."""
    def __init__(self, path, size, sha):
        self.path, self.size, self.sha = path, int(size), sha
        self.kind, self.ranges = None, []


class List:
    def __init__(self, path=LIST):
        self.discs, self.setups, self.cabs, self.files = {}, {}, {}, []
        for line in open(path, encoding="utf-8"):
            line = line.rstrip("\n")
            if not line or line.startswith("#"):
                continue
            f = line.split("\t")
            if f[0] == "D":
                self.discs[f[1]] = Disc(*f[1:8])
            elif f[0] == "E":
                self.setups[f[1]] = Setup(*f[1:5])
            elif f[0] == "L":
                self.setups[f[1]].at[f[2]] = int(f[3])
            elif f[0] == "M":
                self.cabs[f[1]] = (f[2], int(f[3]), int(f[4]), int(f[5]), f[6])
            elif f[0] == "F":
                self.files.append(File(*f[1:4]))
            elif f[0] == "W":
                last = self.files[-1]
                last.kind = f[1]
                for r in f[2].split():
                    ident, off, n = r.split(":")
                    last.ranges.append((ident, int(off), int(n)))
            else:
                sys.exit(f"discs.py: {path}: an unknown line: {line[:60]}")


# --- disc images ------------------------------------------------------------

class Image:
    """The 2048-byte user data of one disc image, read from any of the
    accepted formats."""

    def __init__(self, path):
        self.path = path
        self.zip = self.f = None
        src = path
        if path.lower().endswith(".cue"):
            src = cue_target(path)
        if zipfile.is_zipfile(src):
            self.zip = zipfile.ZipFile(src)
            members = [i for i in self.zip.infolist()
                       if i.filename.lower().endswith((".bin", ".iso"))]
            if len(members) != 1:
                raise ValueError("not one .bin or .iso in the zip")
            self.member = members[0]
            self.f = self.zip.open(self.member)
            self.length = self.member.file_size
        else:
            self.f = open(src, "rb")
            self.length = os.path.getsize(src)
        head = self.f.read(len(SYNC))
        self.raw = head == SYNC and self.length % RAW_SECTOR == 0
        self._rewind()

    def _rewind(self):
        if self.zip:
            self.f.close()
            self.f = self.zip.open(self.member)
        else:
            self.f.seek(0)
        self.pos = 0

    def _seek(self, raw_off):
        if raw_off < self.pos:
            self._rewind()
        if self.zip:
            while self.pos < raw_off:      # forward: read and drop
                n = len(self.f.read(min(CHUNK, raw_off - self.pos)))
                if not n:
                    raise EOFError
                self.pos += n
        else:
            self.f.seek(raw_off)
            self.pos = raw_off

    def _read(self, n):
        b = self.f.read(n)
        self.pos += len(b)
        return b

    def read(self, off, n):
        """The user data bytes off .. off + n."""
        if not self.raw:
            self._seek(off)
            b = self._read(n)
            if len(b) != n:
                raise EOFError
            return b
        out = []
        sec, within = divmod(off, SECTOR)
        self._seek(sec * RAW_SECTOR)
        while n:
            s = self._read(RAW_SECTOR)
            if len(s) != RAW_SECTOR:
                raise EOFError
            head = RAW_HEAD if s[15] == 1 else RAW_HEAD_XA
            piece = s[head + within:head + SECTOR][:n]
            within = 0
            n -= len(piece)
            out.append(piece)
        return b"".join(out)

    def volume(self):
        """(volume label, volume size in blocks) of its ISO 9660 file system."""
        pvd = self.read(16 * SECTOR, SECTOR)
        if pvd[1:6] != b"CD001" or pvd[0] != 1:
            return None
        return pvd[40:72].decode("ascii", "replace").rstrip(), struct.unpack_from("<I", pvd, 80)[0]


def cue_target(path):
    import re
    text = open(path, encoding="latin-1").read()
    m = re.search(r'^\s*FILE\s+"([^"]+)"', text, re.M | re.I)
    if not m or not re.search(r"TRACK\s+01\s+MODE[12]/(2352|2048)", text, re.I):
        raise ValueError("not a cue sheet of one data track")
    return os.path.join(os.path.dirname(path), m.group(1))


def unpack_folder(cab):
    """The one folder of the Microsoft cabinet `cab`, unpacked (MSZIP:
    deflate blocks, each with the previous one's output as its
    dictionary)."""
    nfolders, _nfiles, flags = struct.unpack_from("<HHH", cab, 26)
    if cab[:4] != b"MSCF" or nfolders != 1 or flags & 4:
        raise ValueError("not the cabinet of the list")
    off, nblocks, kind = struct.unpack_from("<IHH", cab, 36)
    if kind & 0xF not in (0, 1):
        raise ValueError("the cabinet is neither MSZIP nor stored")
    p, out, window = off, bytearray(), b""
    for _ in range(nblocks):
        _csum, cb, cu = struct.unpack_from("<IHH", cab, p)
        block = cab[p + 8:p + 8 + cb]
        p += 8 + cb
        if kind & 0xF == 0:
            piece = block
        else:
            z = zlib.decompressobj(-15, zdict=window) if window else zlib.decompressobj(-15)
            piece = z.decompress(block[2:]) + z.flush()
        if len(piece) != cu:
            raise ValueError("an MSZIP block of the wrong size")
        out += piece
        window = bytes(piece[-32768:])
    return bytes(out)


def inflate_chunks(data):
    """An InstallShield 6 compressed file: chunks of a 16-bit length and a
    raw deflate stream."""
    out, i = [], 0
    while i < len(data):
        if i + 2 > len(data):
            raise EOFError
        n, = struct.unpack_from("<H", data, i)
        if i + 2 + n > len(data):
            raise EOFError
        z = zlib.decompressobj(-15)
        out.append(z.decompress(data[i + 2:i + 2 + n]))
        if not z.eof:
            raise ValueError("a chunk is not a whole deflate stream")
        i += 2 + n
    return b"".join(out)


def file_data(blobs, f):
    raw = b"".join(blobs[i][o:o + n] for i, o, n in f.ranges)
    if sum(n for _i, _o, n in f.ranges) != len(raw):
        raise EOFError
    if f.kind == "copy":
        return raw
    if f.kind == "is":
        return inflate_chunks(raw)
    if f.kind == "deflate":
        z = zlib.decompressobj(-15)
        out = z.decompress(raw) + z.flush()
        if not z.eof:
            raise EOFError
        return out
    raise ValueError(f"unknown kind {f.kind}")


# --- finding the files ----------------------------------------------------------

def candidates(args):
    """The files to look at: the arguments, or the files in $LITHTOOLS_ISOS
    or isos/ (and the directories given)."""
    if args:
        out = []
        for a in args:
            out += candidates_in(a) if os.path.isdir(a) else [a]
        return out
    return candidates_in(os.environ.get("LITHTOOLS_ISOS") or os.path.join(REPO, "isos"))


def candidates_in(d):
    if not os.path.isdir(d):
        return []
    names = [n for n in os.listdir(d) if n.lower().endswith(EXTS)]
    # .exe and .iso first (no conversion), and a .bin before the .cue that names it
    order = {e: i for i, e in enumerate((".exe",) + EXTS[:-1])}
    names.sort(key=lambda n: (order[os.path.splitext(n)[1].lower()], n))
    return [os.path.join(d, n) for n in names]


def sha256_bytes(b):
    return hashlib.sha256(b).hexdigest()


def sha256_file(path):
    h = hashlib.sha256()
    with open(path, "rb") as f:
        for b in iter(lambda: f.read(CHUNK), b""):
            h.update(b)
    return h.hexdigest()


def identify(lst, paths, quiet=False):
    """{setup id: its bytes} for each setup program found among `paths`:
    the program itself, or read from a disc of the list."""
    say = (lambda s: None) if quiet else print
    found, seen = {}, set()
    for p in paths:
        if len(found) == len(lst.setups):
            break
        name = os.path.basename(p)
        try:
            real = os.path.realpath(cue_target(p) if p.lower().endswith(".cue") else p)
        except (OSError, ValueError):
            real = p
        if real in seen:
            continue
        seen.add(real)
        if p.lower().endswith(".exe"):
            size = os.path.getsize(p)
            for s in lst.setups.values():
                if s.id not in found and size == s.size and sha256_file(p) == s.sha:
                    found[s.id] = open(p, "rb").read()
                    say(f"   {name}: {s.path}")
                    break
            else:
                say(f"   {name}: not a setup program of the list")
            continue
        try:
            img = Image(p)
            vol = img.volume()
        except (OSError, ValueError, EOFError, zipfile.BadZipFile) as e:
            say(f"   {name}: not read ({e})")
            continue
        disc = next((d for d in lst.discs.values() if vol == (d.label, d.blocks)), None)
        if disc is None:
            say(f"   {name}: not a disc of the list")
            continue
        say(f"   {name}: {disc.name}")
        for s in lst.setups.values():
            if s.id in found or disc.id not in s.at:
                continue
            try:
                data = img.read(s.at[disc.id], s.size)
            except EOFError:
                data = b""
            if sha256_bytes(data) != s.sha:
                say(f"error: {s.path} on {name} is not the shipped file: the image is not a correct copy")
                continue
            found[s.id] = data
    return found


def missing_message(lst, found):
    lines = ["error: the disc images with the shipped tools are missing. Bring your own discs:"]
    for d in lst.discs.values():
        if not all(s.id in found for s in lst.setups.values() if d.id in s.at):
            rid = f"redump ID {d.redump}; " if d.redump != "-" else ""
            lines.append(f"  {d.name} ({rid}volume label \"{d.label}\")")
    lines += [
        "The Primal Hunt disc can be the European or the USA one: one of them is enough.",
        "Put the disc images in isos/ at the root of the repository (a hard link is",
        "good: ln <file> isos/), or set LITHTOOLS_ISOS=<directory>. A disc image can be",
        "a .iso, a .bin with its .cue, or a .zip that holds one of them; or give the",
        "setup programs themselves:",
    ]
    for s in lst.setups.values():
        if s.id not in found:
            lines.append(f"  {s.path} ({s.size} bytes, SHA-256 {s.sha})")
    lines.append("See legacy/talon/README.md, \"Your own disc images\".")
    return "\n".join(lines)


# --- install and verify -------------------------------------------------------

def correct(path, f):
    return os.path.isfile(path) and os.path.getsize(path) == f.size and \
        sha256_file(path) == f.sha


def install(outdir, args):
    lst = List()
    todo = [f for f in lst.files if not correct(os.path.join(outdir, f.path), f)]
    if not todo:
        print(f"   all {len(lst.files)} files already correct in {outdir}")
        return 0
    found = identify(lst, candidates(args))
    if len(found) != len(lst.setups):
        sys.stdout.flush()
        print(missing_message(lst, found), file=sys.stderr)
        return 3
    blobs = dict(found)
    for ident, (of, off, size, usize, sha) in lst.cabs.items():
        try:
            folder = unpack_folder(found[of][off:off + size])
        except (ValueError, struct.error, zlib.error) as e:
            print(f"error: {lst.setups[of].path}: its cabinet is not read ({e})", file=sys.stderr)
            return 1
        if len(folder) != usize or sha256_bytes(folder) != sha:
            print(f"error: {lst.setups[of].path}: its cabinet is not the list's", file=sys.stderr)
            return 1
        blobs[ident] = folder
    for f in todo:
        dest = os.path.join(outdir, f.path)
        os.makedirs(os.path.dirname(dest), exist_ok=True)
        try:
            data = file_data(blobs, f)
        except (EOFError, ValueError, zlib.error, KeyError) as e:
            print(f"error: {f.path}: cannot read it ({e or 'it ends too soon'})", file=sys.stderr)
            return 1
        if len(data) != f.size or sha256_bytes(data) != f.sha:
            print(f"error: {f.path} is not the shipped file (SHA-256 {sha256_bytes(data)}, "
                  f"the list has {f.sha})", file=sys.stderr)
            return 1
        with open(dest + ".part", "wb") as out:
            out.write(data)
        os.replace(dest + ".part", dest)
    print(f"   {len(todo)} files written, {len(lst.files) - len(todo)} already correct -> {outdir}")
    return 0


def verify(outdir):
    lst = List()
    bad = []
    for f in lst.files:
        p = os.path.join(outdir, f.path)
        if not os.path.isfile(p):
            bad.append(f"missing  {f.path}")
        elif not correct(p, f):
            bad.append(f"changed  {f.path}")
    for line in bad:
        print(f"   {line}")
    if bad:
        return 1
    print(f"   all {len(lst.files)} files match build/retail-files.txt")
    return 0


def main():
    a = sys.argv[1:]
    if a[:1] == ["install"] and len(a) >= 2:
        return install(a[1], a[2:])
    if a[:1] == ["verify"] and len(a) == 2:
        return verify(a[1])
    if a[:1] == ["find"]:
        lst = List()
        found = identify(lst, candidates(a[1:]))
        if len(found) != len(lst.setups):
            sys.stdout.flush()
            print(missing_message(lst, found), file=sys.stderr)
            return 3
        return 0
    sys.exit(__doc__)


if __name__ == "__main__":
    sys.exit(main())
