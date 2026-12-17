/* KingSubD v33: sub-checkpoint mark5->mark6. Repaint stripes, white5 band,
   orange KING_SUBD blocks row y2200, pet watchdog. */
#include <PiDxe.h>
#include <Uefi.h>
#include <Library/BaseLib.h>
#include <Library/CacheMaintenanceLib.h>
#include <Library/IoLib.h>
#include <Library/UefiDriverEntryPoint.h>
#ifndef KING_SUBD
#define KING_SUBD 1
#endif
#define FB_BASE 0xFC800000ULL
#define FB_WIDTH 1272
#define FB_HEIGHT 2772
#define WDT_BASE 0x17600000ULL
STATIC VOID Row(UINTN Y, UINTN N, UINT32 Col){UINT32*Fb=(UINT32*)(UINTN)FB_BASE;UINTN x,y,b;
 for(y=Y;y<Y+180;y++)for(x=0;x<FB_WIDTH;x++)Fb[y*FB_WIDTH+x]=0xFF000000;
 for(b=0;b<N;b++)for(y=Y+40;y<Y+140;y++)for(x=20+b*150;x<130+b*150&&x<FB_WIDTH;x++)Fb[y*FB_WIDTH+x]=Col;}
EFI_STATUS EFIAPI KingSubDInitialize(IN EFI_HANDLE I,IN EFI_SYSTEM_TABLE*S){
 UINT32*Fb=(UINT32*)(UINTN)FB_BASE;UINTN i,x,y,b;
 UINT32 C[8]={0xFFFF0000,0xFFFF8000,0xFFFFFF00,0xFF00FF00,0xFF00FFFF,0xFF0000FF,0xFFFF00FF,0xFFFFFFFF};
 for(i=0;i<(UINTN)FB_WIDTH*FB_HEIGHT;i++)Fb[i]=C[(i/(FB_WIDTH*346))%8];
 for(y=0;y<120;y++)for(x=0;x<FB_WIDTH;x++)Fb[y*FB_WIDTH+x]=0xFF000000;
 for(b=0;b<5;b++)for(y=20;y<100;y++)for(x=20+b*150;x<130+b*150;x++)Fb[y*FB_WIDTH+x]=0xFFFFFFFF;
 Row(2200,KING_SUBD,0xFFFF8000); Row(2580,5,0xFFFFFFFF);
 WriteBackInvalidateDataCacheRange((VOID*)(UINTN)FB_BASE,(UINTN)FB_WIDTH*FB_HEIGHT*4);
 MmioWrite32(WDT_BASE+0x04,1); return EFI_SUCCESS;}
