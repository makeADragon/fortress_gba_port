#include "gfx.h"
/* 5x7 arcade pixel font, ASCII 0x20..0x5A (upper-case arcade display). */
static const u8 font5[59][5] = {
{0,0,0,0,0},{0,0,0x5F,0,0},{0,7,0,7,0},{0x14,0x7F,0x14,0x7F,0x14},{0x24,0x2A,0x7F,0x2A,0x12},
{0x23,0x13,8,0x64,0x62},{0x36,0x49,0x55,0x22,0x50},{0,5,3,0,0},{0,0x1C,0x22,0x41,0},{0,0x41,0x22,0x1C,0},
{0x14,8,0x3E,8,0x14},{8,8,0x3E,8,8},{0,0x50,0x30,0,0},{8,8,8,8,8},{0,0x60,0x60,0,0},{0x20,0x10,8,4,2},
{0x3E,0x51,0x49,0x45,0x3E},{0,0x42,0x7F,0x40,0},{0x42,0x61,0x51,0x49,0x46},{0x21,0x41,0x45,0x4B,0x31},
{0x18,0x14,0x12,0x7F,0x10},{0x27,0x45,0x45,0x45,0x39},{0x3C,0x4A,0x49,0x49,0x30},{1,0x71,9,5,3},
{0x36,0x49,0x49,0x49,0x36},{6,0x49,0x49,0x29,0x1E},{0,0x36,0x36,0,0},{0,0x56,0x36,0,0},{8,0x14,0x22,0x41,0},
{0x14,0x14,0x14,0x14,0x14},{0,0x41,0x22,0x14,8},{2,1,0x51,9,6},{0x32,0x49,0x79,0x41,0x3E},{0x7E,0x11,0x11,0x11,0x7E},
{0x7F,0x49,0x49,0x49,0x36},{0x3E,0x41,0x41,0x41,0x22},{0x7F,0x41,0x41,0x22,0x1C},{0x7F,0x49,0x49,0x49,0x41},
{0x7F,9,9,9,1},{0x3E,0x41,0x49,0x49,0x7A},{0x7F,8,8,8,0x7F},{0,0x41,0x7F,0x41,0},{0x20,0x40,0x41,0x3F,1},
{0x7F,8,0x14,0x22,0x41},{0x7F,0x40,0x40,0x40,0x40},{0x7F,2,0x0C,2,0x7F},{0x7F,4,8,0x10,0x7F},{0x3E,0x41,0x41,0x41,0x3E},
{0x7F,9,9,9,6},{0x3E,0x41,0x51,0x21,0x5E},{0x7F,9,0x19,0x29,0x46},{0x46,0x49,0x49,0x49,0x31},{1,1,0x7F,1,1},
{0x3F,0x40,0x40,0x40,0x3F},{0x1F,0x20,0x40,0x20,0x1F},{0x3F,0x40,0x38,0x40,0x3F},{0x63,0x14,8,0x14,0x63},
{7,8,0x70,8,7},{0x61,0x51,0x49,0x45,0x43}
};
/* GBA EWRAM is 256 KiB. Mode 3 needs 240*160*2 = 76,800 bytes per frame, so two
 * complete shadow frames fit easily. One is presented by DMA while the CPU paints the
 * other; the display therefore never sees a half-painted battlefield. */
#define FB_BYTES 0x12C00u
static u16 *restrict g_draw_target=(u16*)0x02000000u;
static int g_present_page=0;
void gfx_begin_frame(void){ g_draw_target=(u16*)(0x02000000u + (g_present_page?FB_BYTES:0u)); }
u16 *gfx_target(void){ return g_draw_target; }
static inline u16 *fb(void){ return g_draw_target; }
void gfx_present(void){
    /* 32-bit DMA3 from the finished EWRAM page to Mode-3 VRAM. We immediately start
     * drawing the next frame into the other page, so no completion spin is needed. */
    volatile u32 *sad=(vu32*)0x040000D4,*dad=(vu32*)0x040000D8,*dcnt=(vu32*)0x040000DC;
    *sad=(u32)g_draw_target; *dad=(u32)VRAM; *dcnt=(240u*160u/2u)|0x84000000u;
    g_present_page^=1;
}
void wait_vblank(void){
    /* Return at the beginning of VBlank, leaving the whole next frame for drawing. */
    while(REG_VCOUNT >= 160) { }
    while(REG_VCOUNT < 160) { }
}
void dma_copy(const void *src,void *dst,u32 halfwords){
    /* Ordered 32-bit CPU transfer. It is fast enough for the baked backdrops on GBA and,
       unlike an asynchronous DMA queue, guarantees overlays are drawn after the picture. */
    const u32 *s=(const u32*)src; volatile u32 *d=(volatile u32*)dst;
    u32 words=halfwords>>1;
    while(words--){*d++=*s++;}
    if(halfwords&1u){const u16 *ss=(const u16*)src;volatile u16 *dd=(volatile u16*)dst;dd[halfwords-1]=ss[halfwords-1];}
}
void *memset(void *s,int c,size_t n){u8*p=(u8*)s;while(n--)*p++=(u8)c;return s;}
void *memcpy(void *d,const void *s,size_t n){u8*a=(u8*)d;const u8*b=(const u8*)s;while(n--)*a++=*b++;return d;}
void *memmove(void *d,const void *s,size_t n){u8*a=(u8*)d;const u8*b=(const u8*)s;if(a<b){while(n--)*a++=*b++;}else{a+=n;b+=n;while(n--)*--a=*--b;}return d;}
void put_pixel(int x,int y,u16 color){ if((unsigned)x<240u&&(unsigned)y<160u) fb()[y*240+x]=color; }
void fill_rect(int x,int y,int w,int h,u16 color){
    if(w<=0||h<=0)return;
    int x0=x<0?0:x,y0=y<0?0:y,x1=x+w>240?240:x+w,y1=y+h>160?160:y+h;
    for(int yy=y0;yy<y1;yy++){u16 *p=fb()+yy*240;for(int xx=x0;xx<x1;xx++)p[xx]=color;}
}
void draw_rect(int x,int y,int w,int h,u16 color,int t){
    fill_rect(x,y,w,t,color);fill_rect(x,y+h-t,w,t,color);fill_rect(x,y,t,h,color);fill_rect(x+w-t,y,t,h,color);
}
void draw_line(int x0,int y0,int x1,int y1,u16 color){
    int dx=x1-x0; if(dx<0)dx=-dx; int sx=x0<x1?1:-1; int dy=y1-y0; if(dy>0)dy=-dy; int sy=y0<y1?1:-1; int err=dx+dy;
    for(;;){put_pixel(x0,y0,color);if(x0==x1&&y0==y1)break;int e2=err*2;if(e2>=dy){err+=dy;x0+=sx;}if(e2<=dx){err+=dx;y0+=sy;}}
}
void fill_circle(int cx,int cy,int r,u16 color){
    for(int dy=-r;dy<=r;dy++){int dx=0;while((dx+1)*(dx+1)+dy*dy<=r*r)dx++;fill_rect(cx-dx,cy+dy,dx*2+1,1,color);}
}
void blit_sprite(const u16 *src,int w,int h,int dx,int dy,bool flip){
    int sx0=0,sx1=w; if(dx<0)sx0=-dx; if(dx+w>240)sx1=240-dx; if(sx0>=sx1)return;
    int sy0=0,sy1=h; if(dy<0)sy0=-dy; if(dy+h>160)sy1=160-dy; if(sy0>=sy1)return;
    for(int y=sy0;y<sy1;y++){
        const u16 *s=src+y*w; u16*d=fb()+(dy+y)*240+dx;
        if(flip){for(int x=sx0;x<sx1;x++){u16 c=s[w-1-x];if(c!=TRANSPARENT)d[x]=c;}}
        else {for(int x=sx0;x<sx1;x++){u16 c=s[x];if(c!=TRANSPARENT)d[x]=c;}}
    }
}
__attribute__((noinline,optimize("O2"))) void draw_char(int x,int y,char c,u16 color,int scale){
    if(c>='a'&&c<='z') c=(char)(c-'a'+'A');
    int idx=(u8)c-32; if(idx<0||idx>=59||scale<=0)return;
    const u8 *g=font5[idx];
    volatile u16 *v=(volatile u16*)g_draw_target;
    for(int col=0;col<5;col++){
        u8 bits=g[col];
        for(int row=0;row<7;row++) if(bits&(1u<<row)){
            int px=x+col*scale,py=y+row*scale;
            for(int yy=0;yy<scale;yy++){int yp=py+yy;if((unsigned)yp>=160u)continue;for(int xx=0;xx<scale;xx++){int xp=px+xx;if((unsigned)xp<240u)v[yp*240+xp]=color;}}
        }
    }
}
__attribute__((noinline,optimize("O2"))) void draw_text(int x,int y,const char *s,u16 color,int scale){while(*s){draw_char(x,y,*s++,color,scale);x+=6*scale;}}
int text_width(const char*s,int scale){int n=0;while(*s++)n++;return n*6*scale-(n?scale:0);}
void draw_text_center(int y,const char *s,u16 color,int scale){int x=(240-text_width(s,scale))/2;draw_text(x,y,s,color,scale);}
void draw_text_shadow(int x,int y,const char*s,u16 color,int scale){draw_text(x+scale,y+scale,s,RGB15(8,10,20),scale);draw_text(x,y,s,color,scale);}
