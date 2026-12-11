#!/usr/bin/env python3
"""Compare two 1998 world .dat files (version 50, TProcessor.exe of NOLF
Tools 001) as tests/tprocessor.sh needs: byte for byte, except the two
DWORDs of each poly that the processor never sets.

    datcmp98.py <shipped.dat> <ours.dat>

The poly record of the .dat (CPreWorld::SaveWorld, 0x00427cf0) has two
DWORDs after the light map size: CPrePoly +0x54 and +0x58. Only the .dat
load sets them (0x004262a0). The constructor does not, and malloc does not
clear the memory, so a poly that the processor makes (BrushToWorld,
BspGen's splits, JoinPolies) saves what the heap held there: 0 in new
memory, otherwise pointers into the heap or a vtable address of a freed
poly (RETAIL_BUGS.md, "TProcessor saves two uninitialised DWORDs in each
poly"). Those values follow the image's layout and the heap's, so they
are equal only when the two images are the same.

So the exception is exactly that: the 8 bytes of these two DWORDs in each
poly record may differ; every other byte must be equal. The two files are
read on their own, and their poly records must be at the same offsets.

Prints "identical" (raw, byte for byte) or "equal but for the uninitialised
DWORDs of N polies (RETAIL_BUGS.md)", or where the first real difference
is. Exits 0 if the files agree as above, 1 if not, 2 on a file it can't
read.
"""
import struct
import sys

DAT_VERSION = 50


class R:
    def __init__(self, d, o):
        self.d, self.o = d, o

    def u(self, f):
        n = struct.calcsize(f)
        v = struct.unpack_from('<' + f, self.d, self.o)
        self.o += n
        return v[0] if len(v) == 1 else v

    def skip(self, n):
        self.o += n

    def string(self):
        self.skip(self.u('H'))


def world_poly_fields(d, r):
    """The offsets of the two uninitialised DWORDs of each poly record of
    one world (SaveWorld's order), from r at the world's marker."""
    end = r.u('I')
    r.u('I')                                    # the tree depth
    r.string()                                  # the world name
    r.u('I')                                    # the end of the world data
    (nPoints, nPlanes, nSurfaces, nUsers, nPolies, nLeaves, nPolyVerts,
     visMem, visCount, nNodes, nLeafPolies) = r.u('11I')
    r.skip(9 * 4)                               # box min, max, translation
    nameLen, nTextures = r.u('2I')
    r.skip(nameLen)
    nVerts = [r.u('I') for _ in range(nPolies)]
    for _ in range(nLeaves):
        n = r.u('H')
        if n == 0xFFFF:
            r.u('H')
        else:
            for _ in range(n):
                r.u('H')
                r.skip(r.u('H'))
        r.skip(r.u('H') * 4)
    r.skip(nPlanes * 16)
    for _ in range(nSurfaces):
        r.skip(12 * 4 + 2 + 4 + 2 + 1 + 3)
        if r.u('B'):
            r.string()
            r.string()
        r.skip(2)
    fields = []
    for i in range(nPolies):
        r.skip(4)                               # the light map size
        fields.append(r.o)
        r.skip(8 + 4 + nVerts[i] * 5)
    if r.o > end or end > len(d):
        raise ValueError('world at %#x: the polies end past the world' % r.o)
    r.o = end
    return fields


def poly_fields(d):
    r = R(d, 0)
    version, objectPos, worldPos, nModels = r.u('4I')
    if version != DAT_VERSION:
        raise ValueError('version %d, not %d' % (version, DAT_VERSION))
    r.o = worldPos
    fields = world_poly_fields(d, r)
    for _ in range(r.u('I')):
        fields += world_poly_fields(d, r)
    if r.o + 6 * 4 != len(d):                   # the box of the objects, the end
        raise ValueError('the worlds end at %#x, the file at %#x' % (r.o, len(d)))
    return fields


def main():
    if len(sys.argv) != 3:
        print(__doc__.split('\n\n')[1].strip(), file=sys.stderr)
        return 2
    try:
        a, b = (open(p, 'rb').read() for p in sys.argv[1:])
        if a == b:
            print('identical')
            return 0
        fa, fb = poly_fields(a), poly_fields(b)
    except (OSError, ValueError, struct.error) as e:
        print('cannot read: %s' % e)
        return 2
    if len(a) != len(b):
        print('sizes differ: %d, %d' % (len(a), len(b)))
        return 1
    if fa != fb:
        print('the poly records are at other offsets')
        return 1
    ma, mb = bytearray(a), bytearray(b)
    polies = 0
    for o in fa:
        if a[o:o + 8] != b[o:o + 8]:
            polies += 1
        ma[o:o + 8] = mb[o:o + 8] = bytes(8)
    if ma != mb:
        o = next(i for i in range(len(ma)) if ma[i] != mb[i])
        print('differs at offset %d (%#x)' % (o, o))
        return 1
    print('equal but for the uninitialised DWORDs of %d polies (RETAIL_BUGS.md)' % polies)
    return 0


if __name__ == '__main__':
    sys.exit(main())
