#!/usr/bin/env python3
"""v65 (dev-host only): replace only /lib/libhakios.dylib in the 489-job
fix10 hakios-small image with libhakios-v65.dylib (129712 bytes (local symbols stripped, -Wl,-x), extent
allocates 135168). Same in-place method as make-fix10.py: dylib extent
(block 4946), its inode dstream size field (leaf 154 +3656) and that
leaf's Fletcher-64 change; nothing else. Job plist, inject.conf and
every other block are asserted byte-identical, and the job count is
re-read from the patched image."""
import hashlib
import os
import plistlib
import struct

HERE = os.path.dirname(os.path.abspath(__file__))
SRC = os.path.join(HERE, "..", "..", "ios-peridot", "peridot-ramboot-fix10",
                   "hakios-small-fix10.apfs")
DYLIB = os.path.join(HERE, "libhakios-v65.dylib")
DST = os.path.join(HERE, "hakios-small-v65.apfs")
SRC_SHA256 = "d38d8c5b910c3df9c193873f109a69b37dfb28fd685a0bf0303a0b0fef8d2207"
OLD_DYLIB_SHA256 = "350ff14eaf1e872566dee101d671282ff7a58ffa7c865c6863c6f7c5b99ca6a3"
BLOCK = 4096

DY_EXTENT_BLOCK = 4946
DY_EXTENT_ALLOC = 135168
DY_OLD_SIZE = 134640
DY_LEAF_BLOCK = 154
DY_SIZE_FIELD = 3656

# launchd job plist (fix7 coordinates; unchanged by fix10/v65)
PLIST_OFF = 0x1038000
PLIST_LEAF_BLOCK = 151
PLIST_SIZE_FIELD = 2283


def fletcher64(data):
    mod = 0xFFFFFFFF
    s1 = s2 = 0
    for i in range(0, len(data), 4):
        w = struct.unpack_from("<I", data, i)[0]
        s1 = (s1 + w) % mod
        s2 = (s2 + s1) % mod
    c1 = mod - ((s1 + s2) % mod)
    c2 = mod - ((s1 + c1) % mod)
    return (c2 << 32) | c1


def job_count(img):
    leaf = img[PLIST_LEAF_BLOCK * BLOCK:(PLIST_LEAF_BLOCK + 1) * BLOCK]
    assert struct.unpack_from("<Q", leaf, 0)[0] == fletcher64(leaf[8:])
    size = struct.unpack_from("<Q", leaf, PLIST_SIZE_FIELD)[0]
    cache = plistlib.loads(img[PLIST_OFF:PLIST_OFF + size])
    return len(cache["LaunchDaemons"])


def main():
    img = open(SRC, "rb").read()
    assert hashlib.sha256(img).hexdigest() == SRC_SHA256, "fix10 hash mismatch"
    dylib = open(DYLIB, "rb").read()
    print("dylib: %d bytes, sha256 %s" % (len(dylib), hashlib.sha256(dylib).hexdigest()))
    assert len(dylib) <= DY_EXTENT_ALLOC, (len(dylib), DY_EXTENT_ALLOC)
    print("extent: allocates %d, free after patch %d" % (DY_EXTENT_ALLOC,
                                                         DY_EXTENT_ALLOC - len(dylib)))
    off = DY_EXTENT_BLOCK * BLOCK
    assert hashlib.sha256(img[off:off + DY_OLD_SIZE]).hexdigest() == OLD_DYLIB_SHA256
    jobs_before = job_count(img)
    print("jobs before: %d" % jobs_before)
    assert jobs_before == 489

    out = bytearray(img)
    leaf = bytearray(out[DY_LEAF_BLOCK * BLOCK:(DY_LEAF_BLOCK + 1) * BLOCK])
    assert struct.unpack_from("<Q", leaf, 0)[0] == fletcher64(bytes(leaf[8:]))
    assert struct.unpack_from("<Q", leaf, DY_SIZE_FIELD)[0] == DY_OLD_SIZE
    assert struct.unpack_from("<Q", leaf, DY_SIZE_FIELD + 8)[0] == DY_EXTENT_ALLOC
    out[off:off + DY_EXTENT_ALLOC] = dylib + b"\0" * (DY_EXTENT_ALLOC - len(dylib))
    struct.pack_into("<Q", leaf, DY_SIZE_FIELD, len(dylib))
    struct.pack_into("<Q", leaf, 0, fletcher64(bytes(leaf[8:])))
    assert struct.unpack_from("<Q", leaf, 0)[0] == fletcher64(bytes(leaf[8:]))
    out[DY_LEAF_BLOCK * BLOCK:(DY_LEAF_BLOCK + 1) * BLOCK] = leaf

    diff = sorted({i // BLOCK for i in range(len(img)) if img[i] != out[i]})
    allowed = set(range(DY_EXTENT_BLOCK,
                        DY_EXTENT_BLOCK + DY_EXTENT_ALLOC // BLOCK)) | {DY_LEAF_BLOCK}
    assert set(diff) <= allowed, diff
    print("diff blocks: %d (dylib extent + leaf %d only)" % (len(diff), DY_LEAF_BLOCK))

    with open(DST, "wb") as f:
        f.write(out)
    print("v65 image: %d bytes, sha256 %s" % (len(out),
                                              hashlib.sha256(bytes(out)).hexdigest()))

    img2 = open(DST, "rb").read()
    assert img2[off:off + len(dylib)] == dylib
    leaf2 = img2[DY_LEAF_BLOCK * BLOCK:(DY_LEAF_BLOCK + 1) * BLOCK]
    assert struct.unpack_from("<Q", leaf2, DY_SIZE_FIELD)[0] == len(dylib)
    assert struct.unpack_from("<Q", leaf2, 0)[0] == fletcher64(leaf2[8:])
    jobs_after = job_count(img2)
    print("jobs after: %d" % jobs_after)
    assert jobs_after == 489
    print("verified: dylib bytes, size field, leaf Fletcher-64, 489 jobs")


if __name__ == "__main__":
    main()
