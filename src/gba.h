#ifndef GBA_H
#define GBA_H
#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>
typedef uint8_t u8; typedef uint16_t u16; typedef uint32_t u32; typedef int16_t s16; typedef int32_t s32; typedef volatile u16 vu16; typedef volatile u32 vu32;
#define REG_DISPCNT (*(vu16*)0x04000000)
#define REG_VCOUNT  (*(vu16*)0x04000006)
#define REG_KEYINPUT (*(vu16*)0x04000130)
#define REG_WAITCNT (*(vu16*)0x04000204)
#define REG_IME (*(vu16*)0x04000208)
#define REG_IF (*(vu16*)0x04000202)
#define DCNT_MODE3 0x0003
#define DCNT_BG2_ENABLE 0x0400
#define VRAM ((u16*)0x06000000)
#define KEY_A (1u<<0)
#define KEY_B (1u<<1)
#define KEY_SELECT (1u<<2)
#define KEY_START (1u<<3)
#define KEY_RIGHT (1u<<4)
#define KEY_LEFT (1u<<5)
#define KEY_UP (1u<<6)
#define KEY_DOWN (1u<<7)
#define KEY_R (1u<<8)
#define KEY_L (1u<<9)
#define RGB15(r,g,b) ((u16)(((r)>>3)|(((g)>>3)<<5)|(((b)>>3)<<10)))
#define TRANSPARENT 0xFFFFu
void wait_vblank(void);
void dma_copy(const void *src, void *dst, u32 halfwords);
void *memset(void *s,int c,size_t n); void *memcpy(void *d,const void *s,size_t n); void *memmove(void*d,const void*s,size_t n);
#endif
