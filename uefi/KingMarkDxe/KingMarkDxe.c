/* KingMarkDxe v11: DXE dispatch checkpoint marker.
   KING_MARK (1..7) compiled per-instance. Paints a black band at
   the bottom of the splash framebuffer with KING_MARK white blocks,
   pets the APSS watchdog, returns. Mark 6 (after DisplayDxe +
   SimpleFbDxe) and mark 7 (end of APRIORI) repaint the full
   stripes first. Mark 7 also disarms the watchdog and installs a
   1s timer that repaints the bottom band, so a live BDS that
   cleared the screen is distinguishable from a hang. */
#include <PiDxe.h>
#include <Uefi.h>
#include <Library/BaseLib.h>
#include <Library/BaseMemoryLib.h>
#include <Library/CacheMaintenanceLib.h>
#include <Library/DebugLib.h>
#include <Library/IoLib.h>
#include <Library/UefiBootServicesTableLib.h>
#include <Library/UefiDriverEntryPoint.h>
#include <Protocol/FirmwareVolume2.h>
#include <Guid/EventGroup.h>

#ifndef KING_MARK
#define KING_MARK 1
#endif

#define FB_BASE   0xFC800000ULL
#define FB_WIDTH  1272
#define FB_HEIGHT 2772
#define FB_PIXELS (FB_WIDTH * FB_HEIGHT)
#define WDT_BASE  0x17600000ULL
#define BAND_Y    2580

STATIC VOID PaintBand(VOID)
{
  UINT32 *Fb = (UINT32 *)(UINTN)FB_BASE;
  UINTN x, y, b;
  for (y = BAND_Y; y < FB_HEIGHT; y++)
    for (x = 0; x < FB_WIDTH; x++)
      Fb[y * FB_WIDTH + x] = 0xFF000000;
  for (b = 0; b < KING_MARK; b++)
    for (y = BAND_Y + 40; y < BAND_Y + 140; y++)
      for (x = 20 + b * 150; x < 130 + b * 150 && x < FB_WIDTH; x++)
        Fb[y * FB_WIDTH + x] = 0xFFFFFFFF;
  WriteBackInvalidateDataCacheRange(
      (VOID *)(UINTN)(FB_BASE + BAND_Y * FB_WIDTH * sizeof(UINT32)),
      (FB_HEIGHT - BAND_Y) * FB_WIDTH * sizeof(UINT32));
}

#if KING_MARK >= 2
STATIC VOID PaintStripes(VOID)
{
  UINT32 *Fb = (UINT32 *)(UINTN)FB_BASE;
  UINTN i, x, y, b;
  UINT32 Colors[8] = {0xFFFF0000, 0xFFFF8000, 0xFFFFFF00, 0xFF00FF00,
                      0xFF00FFFF, 0xFF0000FF, 0xFFFF00FF, 0xFFFFFFFF};
  for (i = 0; i < FB_PIXELS; i++)
    Fb[i] = Colors[(i / (FB_WIDTH * 346)) % 8];
  for (y = 0; y < 120; y++)
    for (x = 0; x < FB_WIDTH; x++)
      Fb[y * FB_WIDTH + x] = 0xFF000000;
  for (b = 0; b < 5; b++)
    for (y = 20; y < 100; y++)
      for (x = 20 + b * 150; x < 130 + b * 150 && x < FB_WIDTH; x++)
        Fb[y * FB_WIDTH + x] = 0xFFFFFFFF;
  WriteBackInvalidateDataCacheRange((VOID *)(UINTN)FB_BASE,
                                    FB_PIXELS * sizeof(UINT32));
}

#endif


#if KING_MARK == 6
/* v33: stub moved from KingMark5 to KingMark6. v32 video: bottom
   band white 2 -> white 5 (~8.5 s), then unchanged to the end of
   the 11.2 s video; KingMark6/7, diagnostic rows and loader never
   appeared, and the PC poll saw no fastboot/adb to t+90s. The
   stub was installed at KingMark5, before SPIDxe/HSUartDxe/
   DisplayDxe - all three binaries also reference the Clock
   protocol and previously took the LocateProtocol-failed path;
   a no-op stub returning EFI_SUCCESS with untouched
   out-parameters can hang the first consumer. v33 installs it
   at KingMark6 (after DisplayDxe/SimpleFbDxe) and dispatches
   UsbConfigDxe after KingMark6, so only the USB config chain
   sees the stub. CPRDxe (also a Clock consumer, not needed for
   RAM boot) dispatch is skipped for the same reason.
   v32: install a stub (no-op, always EFI_SUCCESS) Clock protocol
   (241afae6-885f-4f6c-a7ea-c28eab79c3e5) at KingMark5, i.e. after
   BdsDxe and before UsbPwrCtrlDxe/UsbfnDwc3Dxe/UsbConfigDxe.
   Evidence: v31 photo+log identical to v26/v30 (green+3, loader
   stage 6, cyan 2, magenta 16 cap, no yellow row, cyan 3 never,
   no fastboot to t+120s) even though the allow-all Security arch
   protocol was installed, so the Security depex was not (the only)
   blocker. Binary trace: UsbConfigDxe.efi references the Clock
   protocol GUID and installs the Qcom USB config protocol
   (e722b03f, UsbInitDxe's only depex; UsbfnDwc3Dxe also references
   e722b03f). Stock ClockDxe hangs or gates the display in both
   APRIORI positions tried (v27/v28) and no patched ClockDxe exists
   for PLK110, so nothing dispatched installs the Clock protocol.
   If UsbConfigDxe's entry fails without it, e722b03f never appears
   and UsbInitDxe never dispatches. ABL fastboot had USB enumerated
   before this image booted, so DWC3 clocks/power are likely still
   on; a no-op stub may be enough for the chain to proceed.
   Slot 0 is the Revision field; every other slot is the same
   no-op. Out-parameters are left untouched (known limitation). */
STATIC EFI_STATUS EFIAPI KingClockNoop(VOID) { return EFI_SUCCESS; }
STATIC UINT64 mKingClock[64];
STATIC VOID KingInstallClockStub(VOID)
{
  UINTN i;
  mKingClock[0] = 0x00010009; /* EFI_CLOCK_PROTOCOL_REVISION */
  for (i = 1; i < 64; i++)
    mKingClock[i] = (UINT64)(UINTN)KingClockNoop;
  { static EFI_GUID ClockGuid = {0x241afae6,0x885f,0x4f6c,{0xa7,0xea,0xc2,0x8e,0xab,0x79,0xc3,0xe5}};
    EFI_HANDLE Handle = NULL;
    gBS->InstallProtocolInterface(&Handle, &ClockGuid,
                                  EFI_NATIVE_INTERFACE, mKingClock); }
}
#endif

#if KING_MARK >= 7
STATIC BOOLEAN mLaunched;
STATIC EFI_GUID mLoaderGuid = {0x4b494e47,0x4c44,0x5231,{0x8a,0x01,0x4b,0x49,0x4e,0x47,0x4c,0x44}};
STATIC VOID PaintColor(UINT32 C){UINT32 *Fb=(UINT32*)(UINTN)FB_BASE;UINTN x,y;for(y=BAND_Y;y<FB_HEIGHT;y++)for(x=0;x<FB_WIDTH;x++)Fb[y*FB_WIDTH+x]=C;WriteBackInvalidateDataCacheRange((VOID*)(UINTN)(FB_BASE+BAND_Y*FB_WIDTH*4),(FB_HEIGHT-BAND_Y)*FB_WIDTH*4);}
/* v21: colour band + white stage blocks, held 3s so a phone video
   cannot miss a stage (v20's yellow was never seen). */
STATIC VOID PaintStage(UINT32 C,UINTN Blocks){UINT32 *Fb=(UINT32*)(UINTN)FB_BASE;UINTN x,y,b;PaintColor(C);for(b=0;b<Blocks;b++)for(y=BAND_Y+40;y<BAND_Y+140;y++)for(x=20+b*150;x<130+b*150&&x<FB_WIDTH;x++)Fb[y*FB_WIDTH+x]=0xFFFFFFFF;WriteBackInvalidateDataCacheRange((VOID*)(UINTN)(FB_BASE+BAND_Y*FB_WIDTH*4),(FB_HEIGHT-BAND_Y)*FB_WIDTH*4);gBS->Stall(3000000);}
/* v20: launch synchronously from the Mark7 entry point.
   v19 relied on ReadyToBoot + a 15s timer, but Mark7 is only the
   end of the APRIORI list: DXE core still dispatches the remaining
   non-APRIORI drivers afterwards, and if one of them hangs (or BDS
   never signals ReadyToBoot) neither event is ever serviced.
   v19 also had a 1s timer repainting the white7 band, which would
   erase a cyan/green/magenta result within a second. Both are gone:
   the band now stays on the launch result.
   Band (v21, +white stage blocks, 3s each): cyan+1 = searching FV, yellow+2 = loader found,
   LoadImage attempted, green+3 = StartImage entered,
   magenta+1 = no FV, magenta+4 = loader returned after green+3,
   magenta+5 = loader not in FV.
   v30: LoadImage failure encodes the EFI_STATUS error code, since
   v29 (SecurityStubDxe + AcpiTableDxe dispatch added) reached
   yellow+2 then magenta+4 with green+3 never sampled - LoadImage
   failed, but which error was unknown. magenta+6 =
   EFI_SECURITY_VIOLATION (26), magenta+7 = EFI_ACCESS_DENIED (15),
   magenta+8 = any other LoadImage error. */
STATIC VOID LaunchLoader(VOID){
  EFI_HANDLE *Handles=NULL; UINTN Count=0,i; EFI_STATUS St;
  if(mLaunched) return; mLaunched=TRUE; PaintStage(0xFF00FFFF,1);
  St=gBS->LocateHandleBuffer(ByProtocol,&gEfiFirmwareVolume2ProtocolGuid,NULL,&Count,&Handles);
  if(EFI_ERROR(St)){PaintStage(0xFFFF00FF,1);return;}
  for(i=0;i<Count;i++){
    EFI_FIRMWARE_VOLUME2_PROTOCOL *Fv=NULL; VOID *Buf=NULL; UINTN Size=0; UINT32 Auth=0;
    if(EFI_ERROR(gBS->HandleProtocol(Handles[i],&gEfiFirmwareVolume2ProtocolGuid,(VOID**)&Fv))) continue;
    /* FREEFORM file with UI+RAW sections: ReadSection(RAW) returns the
       bare loader.efi; ReadFile may return section-wrapped bytes. */
    if(EFI_ERROR(Fv->ReadSection(Fv,&mLoaderGuid,EFI_SECTION_RAW,0,&Buf,&Size,&Auth))) continue;
    { EFI_HANDLE Img=NULL;
      PaintStage(0xFFFFFF00,2);
      St=gBS->LoadImage(FALSE,gImageHandle,NULL,Buf,Size,&Img);
      if(EFI_ERROR(St)){
        UINTN Code=(UINTN)(St & ~((EFI_STATUS)1<<(sizeof(EFI_STATUS)*8-1)));
        PaintStage(0xFFFF00FF, Code==26?6:(Code==15?7:8)); return; }
      PaintStage(0xFF00FF00,3); gBS->StartImage(Img,NULL,NULL);
      PaintStage(0xFFFF00FF,4); return; }
  }
  PaintStage(0xFFFF00FF,5);
}
#endif

#if KING_MARK >= 7
/* v32 diagnostic rows in the middle stripes (the loader paints only
   the top rows and the bottom band is overwritten by green+3, so
   these stay visible in the final photo):
   y=1150 blue blocks   = handles bearing EFI_USBFN_IO (cap 16)
   y=1300 yellow blocks = handles bearing the Qcom USB device
                          protocol the loader uses (cap 16)
   y=1450 white blocks  = 1 if the Qcom USB config protocol
                          (e722b03f, installed by UsbConfigDxe,
                          UsbInitDxe's depex) is present, else 0
   y=1600 green blocks  = 1 if the Clock protocol (v32 stub) is
                          present, else 0
   The black strip itself proves the row was painted. */
STATIC VOID PaintDiagRow(UINTN Y, UINT32 Color, UINTN Count)
{
  UINT32 *Fb = (UINT32 *)(UINTN)FB_BASE;
  UINTN x, y, b;
  if (Count > 16) Count = 16;
  for (y = Y; y < Y + 110; y++)
    for (x = 0; x < FB_WIDTH; x++)
      Fb[y * FB_WIDTH + x] = 0xFF000000;
  for (b = 0; b < Count; b++)
    for (y = Y + 20; y < Y + 90; y++)
      for (x = 20 + b * 75; x < 80 + b * 75 && x < FB_WIDTH; x++)
        Fb[y * FB_WIDTH + x] = Color;
  WriteBackInvalidateDataCacheRange(
      (VOID *)(UINTN)(FB_BASE + Y * FB_WIDTH * sizeof(UINT32)),
      110 * FB_WIDTH * sizeof(UINT32));
}
STATIC UINTN KingHandleCount(EFI_GUID *Guid)
{
  EFI_HANDLE *Hs = NULL; UINTN Count = 0;
  if (EFI_ERROR(gBS->LocateHandleBuffer(ByProtocol, Guid, NULL,
                                        &Count, &Hs)))
    return 0;
  gBS->FreePool(Hs);
  return Count;
}
STATIC UINTN KingProtocolPresent(EFI_GUID *Guid)
{
  VOID *P = NULL;
  return EFI_ERROR(gBS->LocateProtocol(Guid, NULL, &P)) ? 0 : 1;
}
#endif

EFI_STATUS EFIAPI KingMarkInitialize(IN EFI_HANDLE ImageHandle,
                                     IN EFI_SYSTEM_TABLE *SystemTable)
{
#if KING_MARK >= 2
  PaintStripes();
#endif
  PaintBand();
#if KING_MARK == 6
  KingInstallClockStub();
#endif
#if KING_MARK >= 7
  /* APRIORI complete (Display/SimpleFb/USB/console already up):
     disarm watchdog and launch the loader right now, synchronously,
     instead of waiting for ReadyToBoot/timer events that a later
     hanging driver or a silent BDS may never service. If the loader
     returns, magenta stays painted and dispatch continues. */
  MmioWrite32(WDT_BASE + 0x08, 0);
  MmioWrite32(WDT_BASE + 0x04, 1);
  /* v24 connected EVERY handle before launching; the v24 photo
     regressed (stage 6, cyan row gone, red exception line, no
     fastboot to t+165s) versus v23 (cyan 2). Connecting everything
     also starts host-side/display/console drivers that can claim
     the DWC3 or fault asynchronously. v25: connect only handles
     bearing the USB function/device protocols (EFI_USBFN_IO and
     the Qcom USB device protocol the loader uses).
     White band+7 = connecting USB handles. */
  /* v32: diagnostic rows (see PaintDiagRow) before connecting. */
  { static EFI_GUID UsbFnGuid2 = {0x32d2963a,0xfe5d,0x4f30,{0xb6,0x33,0x6e,0x5d,0xc5,0x58,0x03,0xcc}};
    static EFI_GUID QcomUsbGuid2 = {0xd9d9ce48,0x44b8,0x4f49,{0x8e,0x3e,0x2a,0x3b,0x92,0x7d,0xc6,0xc1}};
    static EFI_GUID UsbCfgGuid = {0xe722b03f,0xb250,0x42ce,{0x8e,0xbd,0x5b,0xd5,0x18,0x12,0xd0,0x37}};
    static EFI_GUID ClockGuid2 = {0x241afae6,0x885f,0x4f6c,{0xa7,0xea,0xc2,0x8e,0xab,0x79,0xc3,0xe5}};
    PaintDiagRow(1150, 0xFF0000FF, KingHandleCount(&UsbFnGuid2));
    PaintDiagRow(1300, 0xFFFFFF00, KingHandleCount(&QcomUsbGuid2));
    PaintDiagRow(1450, 0xFFFFFFFF, KingProtocolPresent(&UsbCfgGuid));
    PaintDiagRow(1600, 0xFF00FF00, KingProtocolPresent(&ClockGuid2)); }
  /* v31: white+8 if the Security arch protocol KingDiag installs
     is present (UsbfnDwc3Dxe depex), white+7 if it is missing. */
  { static EFI_GUID SecGuid = {0xa46423e3,0x4617,0x49f1,{0xb9,0xff,0xd1,0xbf,0xa9,0x11,0x58,0x39}};
    VOID *Sec = NULL;
    PaintStage(0xFFFFFFFF,
               EFI_ERROR(gBS->LocateProtocol(&SecGuid, NULL, &Sec)) ? 7 : 8); }
  { static EFI_GUID UsbFnGuid = {0x32d2963a,0xfe5d,0x4f30,{0xb6,0x33,0x6e,0x5d,0xc5,0x58,0x03,0xcc}};
    static EFI_GUID QcomUsbGuid = {0xd9d9ce48,0x44b8,0x4f49,{0x8e,0x3e,0x2a,0x3b,0x92,0x7d,0xc6,0xc1}};
    EFI_GUID *Guids[2] = {&UsbFnGuid,&QcomUsbGuid};
    UINTN g;
    for(g=0;g<2;g++){
      EFI_HANDLE *Hs=NULL; UINTN Count=0,i;
      if(!EFI_ERROR(gBS->LocateHandleBuffer(ByProtocol,Guids[g],NULL,&Count,&Hs))){
        /* v26: Recursive=FALSE. v25 used TRUE, which also connects
           child handles (host-side Xhci/UsbBus children of the DWC3),
           and the v25 photo showed handle_event spinning >=128 times
           with no host-connected event. Connect only the USB
           function/device handles themselves. */
        for(i=0;i<Count;i++) gBS->ConnectController(Hs[i],NULL,NULL,FALSE);
        gBS->FreePool(Hs);
      }
    }
  }
  LaunchLoader();
#else
  MmioWrite32(WDT_BASE + 0x04, 1); /* pet */
#endif
  return EFI_SUCCESS;
}
