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

EFI_STATUS EFIAPI KingMarkInitialize(IN EFI_HANDLE ImageHandle,
                                     IN EFI_SYSTEM_TABLE *SystemTable)
{
#if KING_MARK >= 2
  PaintStripes();
#endif
  PaintBand();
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
