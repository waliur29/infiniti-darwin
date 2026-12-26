#!/usr/bin/env python3
"""v160 GPU first: Spotlight unhide kept (never spawned in v159 logo boot, no evidence against), lsd trim reverted (nolsd) after v159 logo stuck swaps2 with SIGSTOP lsd x27 and SpringBoard wait; census 90 kept, SpringBoard hidden, archive gate open, memory-neutral. Bluetooth deferred to next version: kernel source/toolchain deleted, iceland sequence not binary-patchable safely. Private. Rebuilds small APFS from v159 image, replacing only two gate binaries same-size, ldid re-signed."""
import hashlib, os, shutil, stat, subprocess, sys, zipfile
BASE=os.path.expanduser("~/workspace/ios-oneplus15"); HERE=os.path.join(BASE,"v160")
APFS_DIR=os.path.join(BASE,"refs/hakios-sunfish-tools/tools/apfs")
sys.path.insert(0,APFS_DIR); import apfs
BOM=b"\xef\xbb\xbf"
def sha(b): return hashlib.sha256(b).hexdigest()
def sha_file(p): return sha(open(p,"rb").read())
SRC_APFS=os.path.join(BASE,"infiniti-ramboot-probe-v159-patch/patch/hakios-small.apfs")
KERNEL_SRC=os.path.join(HERE,"kernel-v160")
assert sha_file(KERNEL_SRC)=="308a676113f27d73b72262fe4a71aa043f1aa37b3d3d4fbafb3ad5b697894765"
def inventory(path):
    c=apfs.Container(path); v=apfs.pick_volume(c,None); inv={}
    r=v.inode(apfs.ROOT_DIR_INO_NUM); inv["/"]=(r.mode,r.owner,r.group,None,None)
    for p,_n,fid,_dt in apfs.walk(v,apfs.ROOT_DIR_INO_NUM):
        ino=v.inode(fid); rel=p.lstrip("/")
        if ino.is_dir: inv[rel]=(ino.mode,ino.owner,ino.group,None,None)
        elif ino.is_link: inv[rel]=(ino.mode,ino.owner,ino.group,None,ino.symlink_target_bytes())
        else: inv[rel]=(ino.mode,ino.owner,ino.group,sha(ino.contents()),None)
    name=v.volname; c.close(); return name,inv
ROOT="/tmp/hakios-v160-apfs-root"; MANIFEST=os.path.join(HERE,"hakios-small.manifest")
name,before=inventory(SRC_APFS); assert name=="hakios"
REPLACE={"lib/HakiosMetal.bundle/HakiosMetal":os.path.join(HERE,"HakiosMetal.bundle/HakiosMetal"),
"lib/libhakios-iconpool.dylib":os.path.join(HERE,"libhakios-iconpool-v160.dylib")}
for rel,src in REPLACE.items():
    data=open(src,"rb").read(); assert b"gate v160" in data and b"gate v159" not in data,rel
icon=open(REPLACE["lib/libhakios-iconpool.dylib"],"rb").read()
assert bytes.fromhex("40cf0391a17c00301f2003d5c2018052ee000094e0000034") in icon
assert b"fault caught attempt" in icon and b"gate v160 census" in icon and b"noaccount" in icon and b"accountsd" not in icon
assert b"\x00powerexceptionsd\x00" in icon and b"hybridsearchd" not in icon and b"itunesstored" not in icon
assert b"\x00searchd\x00" in icon and b"\x00noaccount\x00" in icon
assert b"\x00nolsd\x00" in icon and b"\x00lsd\x00" not in icon
import struct as _s2; assert _s2.unpack_from("<I",icon,0x697c)[0]==0x71016a9f
bundle=open(REPLACE["lib/HakiosMetal.bundle/HakiosMetal"],"rb").read()
assert b"v160 bsinit no-retry" in bundle and b"Spotlight,SpringBoard" not in bundle
assert b"SpringBoard\x00" in bundle and b"WidgetRenderer_Default,Spotlight\x00" in bundle and b"MediaRemoteUI" not in bundle
assert b"MediaRemoteUI,SpringBoard" not in bundle and b"WidgetRenderer_Default" in bundle
import struct as _st
for _off in (0x31c9c0,0x305358,0x305728):
    _ins,=_st.unpack_from("<I",bundle,_off); assert _ins==0x14000012,(hex(_off),hex(_ins))
print("archive-miss gates patched: 3 sites b +0x48 verified")
if os.path.exists(ROOT): shutil.rmtree(ROOT)
os.makedirs(ROOT); lines=[]
c=apfs.Container(SRC_APFS); v=apfs.pick_volume(c,None)
for p,_n,fid,_dt in apfs.walk(v,apfs.ROOT_DIR_INO_NUM):
    ino=v.inode(fid); rel=p.lstrip("/"); dest=os.path.join(ROOT,rel)
    if ino.is_dir:
        os.makedirs(dest,exist_ok=True); lines.append("%o\t%d\t%d\t%s"%(ino.mode,ino.owner,ino.group,rel))
    elif ino.is_link:
        os.makedirs(os.path.dirname(dest),exist_ok=True); t=ino.symlink_target_bytes().decode()
        if os.path.lexists(dest): os.unlink(dest)
        os.symlink(t,dest); lines.append("%o\t%d\t%d\t%s\t%s"%(ino.mode,ino.owner,ino.group,rel,t))
    else:
        os.makedirs(os.path.dirname(dest),exist_ok=True)
        data=open(REPLACE[rel],"rb").read() if rel in REPLACE else ino.contents()
        open(dest,"wb").write(data); os.chmod(dest,stat.S_IMODE(ino.mode))
        lines.append("%o\t%d\t%d\t%s"%(ino.mode,ino.owner,ino.group,rel))
c.close(); open(MANIFEST,"w").write("\n".join(lines)+"\n"); os.chmod(ROOT,0o2705)
OUT_APFS=os.path.join(HERE,"hakios-small-v160.apfs")
subprocess.run([sys.executable,os.path.join(APFS_DIR,"mkapfs.py"),"-z","--plain","fw","-o",OUT_APFS,"hakios=%s,manifest=%s"%(ROOT,MANIFEST)],check=True)
name2,after=inventory(OUT_APFS); assert name2=="hakios"
assert set(after)==set(before),set(after)^set(before)
changed=[k for k in sorted(before) if after[k][3]!=before[k][3]]
assert changed==sorted(REPLACE),changed
for k in before: assert after[k][:3]==before[k][:3] and after[k][4]==before[k][4],k
size=os.path.getsize(OUT_APFS); print("apfs v160:",size,sha_file(OUT_APFS))
print("apfs v159 was 18219008; delta",size-18219008); assert size==18219008,size
shutil.rmtree(ROOT)
kernel=open(KERNEL_SRC,"rb").read(); assert b"gate v130" in kernel
VPREV=os.path.join(BASE,"infiniti-ramboot-probe-v159-patch")
OUTDIR=os.path.join(BASE,"infiniti-ramboot-probe-v160-patch")
ZIP=os.path.join(BASE,"infiniti-ramboot-probe-v160-patch-PRIVATE.zip")
if os.path.exists(OUTDIR): shutil.rmtree(OUTDIR)
os.makedirs(os.path.join(OUTDIR,"patch"))
open(os.path.join(OUTDIR,"patch/kernel"),"wb").write(kernel)
shutil.copyfile(OUT_APFS,os.path.join(OUTDIR,"patch/hakios-small.apfs"))
shutil.copyfile(os.path.join(VPREV,"0-apply-patch.cmd"),os.path.join(OUTDIR,"0-apply-patch.cmd"))
PROBE_HEADER="""# OnePlus 15 RAM boot probe v160 PRIVATE. Nothing flashed/wiped.
# GPU first: Spotlight unhide kept, lsd trim reverted (nolsd), census 90 kept; SpringBoard hidden, archive gate open, memory-neutral. Marker: no SIGSTOP lsd, HakiosMetal[Spotlight] device line after Search open.
# Screen Home, swipe down Search/Spotlight, Settings, FPS about 61, widgets white expected. Bluetooth/Wi-Fi/sound unchanged. Bootargs337 RAM-only.
"""
probe=open(os.path.join(VPREV,"patch/probe.ps1"),"rb").read(); assert probe.startswith(BOM)
text=probe[len(BOM):].decode("utf-8")
head,sep,rest=text.partition('$ErrorActionPreference = "Continue"'); assert sep
text=PROBE_HEADER+sep+rest; lines=text.split("\n")
for i,l in enumerate(lines):
    if l.startswith('Log "OnePlus 15 RAM boot probe v159'):
        lines[i]='Log "OnePlus 15 RAM boot probe v160 (RAM only, no flash, no wipe)"'
    elif l.startswith('Log "v159:'):
        lines[i]='Log "v160: lsd trim reverted, Spotlight GPU kept, census 90, refresh 60, widgets frozen/white. Check Home, swipe down Search, Settings opens, swipe FPS about 61, logo/spinner."'
text="\n".join(lines); assert "probe v160" in text and 'Log "v160:' in text
open(os.path.join(OUTDIR,"patch/probe.ps1"),"wb").write(BOM+text.encode("utf-8"))
sums=open(os.path.join(VPREV,"patch/SHA256SUMS.txt")).read().splitlines(); assert len(sums)==19
new_hash={n:sha_file(os.path.join(OUTDIR,"patch",n)) for n in ("kernel","probe.ps1","hakios-small.apfs")}
out=[]
for line in sums:
    h,nm=line.split(None,1); nm=nm.strip(); out.append("%s  %s"%(new_hash.get(nm,h),nm))
open(os.path.join(OUTDIR,"patch/SHA256SUMS.txt"),"w").write("\n".join(out)+"\n")
APPLY_HEADER="# v160 patch apply PRIVATE inside v76-full/v135-full/v144-full now v159 hash verifies RAM-only banner v160 bootargs337.\n"
applyb=open(os.path.join(VPREV,"apply-patch.ps1"),"rb").read(); assert applyb.startswith(BOM)
atext=applyb[len(BOM):].decode("utf-8")
ahead,sep,arest=atext.partition('$ErrorActionPreference = "Continue"'); assert sep
atext=APPLY_HEADER+sep+arest
v159_hash={n:sha_file(os.path.join(VPREV,"patch",n)) for n in ("kernel","probe.ps1","SHA256SUMS.txt","hakios-small.apfs")}
for n,h in v159_hash.items():
    pat='"%s" = @("'%n; assert atext.count(pat)==1,n
    atext=atext.replace(pat,'"%s" = @("%s", "'%(n,h))
repl=[('Log "v159 patch apply (v76-full/v135-full/v144-full folder, now v158 -> v159). Nothing flashed/wiped."',
'Log "v160 patch apply (v76-full/v135-full/v144-full folder, now v159 -> v160). Nothing flashed/wiped."'),
("is neither v76-v158 version","is neither v76-v159 version")]
for old,new in repl:
    assert atext.count(old)==1,old; atext=atext.replace(old,new)
alines=atext.split("\n")
for i,l in enumerate(alines):
    if l.startswith('Log "Patch applied OK: folder is now v159'):
        alines[i]='Log "Patch applied OK: folder is now v160 (lsd trim reverted, Spotlight GPU kept, census 90, refresh 60; banner v160 bootargs337 RAM-only no auto reboot)."'
    elif l.startswith('Log "Next:'):
        alines[i]='Log "Next: fastboot 1-probe.cmd capture20/20 check Home, swipe down Search/Spotlight, Settings opens, FPS, send logs photo/video. Proof banner v160 + no SIGSTOP lsd + swaps baseline + HakiosMetal[Spotlight] device line."'
atext="\n".join(alines); assert "Patch applied OK: folder is now v160" in atext
open(os.path.join(OUTDIR,"apply-patch.ps1"),"wb").write(BOM+atext.encode("utf-8"))
PATCH_TXT="""OnePlus 15 iOS RAM boot v160 patch PRIVATE
RAM-only flash/wipe nei auto reboot nei banner v160 bootargs 337.
Extract inside v76-full/v135-full/v144-full now v159 (any v76-v159). 0-apply-patch.cmd, folder v160 ele fastboot 1-probe.cmd capture 20/20.
GPU: Spotlight unhide rakha, lsd freeze ferot. Check Home, swipe down Search, Settings opens, swipe FPS about 61 (widget sada expected). Bluetooth porer version. Logs+photo/video pathan. Recovery Power force restart.
"""
open(os.path.join(OUTDIR,"PATCH-নির্দেশ.txt"),"wb").write(BOM+PATCH_TXT.encode("utf-8"))
FULL=os.path.join(BASE,"infiniti-ramboot-probe-v76-full"); ok=0
for line in out:
    h,nm=line.split(None,1); nm=nm.strip(); cand=os.path.join(OUTDIR,"patch",nm)
    if nm=="board/board.dts": cand=os.path.join(BASE,"infiniti-ramboot-probe-v77-patch/patch",nm)
    elif not os.path.exists(cand): cand=os.path.join(FULL,nm)
    assert os.path.exists(cand),nm; assert sha_file(cand)==h,nm; ok+=1
assert ok==19; print("SHA256SUMS verified 19/19")
for n,h in v159_hash.items(): assert h in atext,n
print("replaceable v159 hashes dry-checked")
entries=["0-apply-patch.cmd","PATCH-নির্দেশ.txt","apply-patch.ps1","patch/kernel","patch/hakios-small.apfs","patch/probe.ps1","patch/SHA256SUMS.txt"]
if os.path.exists(ZIP): os.remove(ZIP)
with zipfile.ZipFile(ZIP,"w",zipfile.ZIP_DEFLATED) as z:
    for e in entries:
        if e=="patch/kernel": z.writestr(zipfile.ZipInfo("patch/"),"")
        z.write(os.path.join(OUTDIR,e),e)
with zipfile.ZipFile(ZIP) as z:
    assert z.testzip() is None
    for info in z.infolist():
        if info.is_dir(): continue
        assert sha(z.read(info.filename))==sha_file(os.path.join(OUTDIR,info.filename))
print("zip integrity + extraction hashes verified")
for e in entries:
    p=os.path.join(OUTDIR,e); print(" ",e,os.path.getsize(p),sha_file(p))
print("zip:",ZIP,os.path.getsize(ZIP),sha_file(ZIP))
