#!/usr/bin/env python3
"""v76 (dev-host only): v70 hakios-small image byte-identical except
libhakios-sb.dylib extent (block 4773): one instruction at
_flashlight_check entry (file offset 0xb514) changed to ret, so
flashlight_check never runs: its [SBUIFlashlightController
sharedInstance] call was triggering the controller async
[[AVFlashlight alloc] init] NSGenericException at 20 s in v70/v74
(symbolicated: SBUIFlashlightController _performAsyncDefaultInitalization). Then ldid -S re-sign; size
unchanged (132464). No AVFlashlight swizzle (v66/v71/v72/v75 all
regressed to logo blink/stuck), no libhakios rebuild, bootargs
unchanged 337 bytes. Nothing here runs on the device."""
import hashlib

SRC = "../v70-libhakios/hakios-small-v70.apfs"
SB = "libhakios-sb-v76.dylib"  # patched + re-signed, 132464 bytes
DST = "hakios-small-v76.apfs"
SB_EXTENT_BLOCK = 4773
PATCH_OFF = 0xB514
OLD = bytes.fromhex("7f2303d5")  # hint #27 (pacibsp), function entry
NEW = bytes.fromhex("c0035fd6")  # ret: flashlight_check is a no-op

img = bytearray(open(SRC, "rb").read())
assert hashlib.sha256(img).hexdigest() == (
    "dd7b0bc60a09e90fa623593a0e19940bfcf9da2de56b0095634deb7fb7dfe426")
off = SB_EXTENT_BLOCK * 4096
assert img[off + PATCH_OFF:off + PATCH_OFF + 4] == OLD
sb = open(SB, "rb").read()
assert len(sb) == 132464
assert sb[PATCH_OFF:PATCH_OFF + 4] == NEW
img[off:off + len(sb)] = sb
open(DST, "wb").write(img)
print(DST, len(img), hashlib.sha256(img).hexdigest())
