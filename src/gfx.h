#ifndef GFX_H
#define GFX_H
#include "gba.h"
extern const u16 title_bin[],select_bin[],challenger_bin[],gameover_bin[],victory_bin[],hud_bin[];
extern const u16 stage0_bg_bin[],stage1_bg_bin[],stage2_bg_bin[],stage3_bg_bin[];
extern const u16 stage0_fg_bin[],stage1_fg_bin[],stage2_fg_bin[],stage3_fg_bin[];
extern const u16 stage0_frame_bin[],stage1_frame_bin[],stage2_frame_bin[],stage3_frame_bin[];
extern const u16 icons_bin[],rocket_bin[],explosion_bin[];
#define SCREEN_W 240
#define SCREEN_H 160
#define ICON_W 38
#define ICON_H 35
#define ROCKET_W 50
#define ROCKET_H 19
#define BOOM_W 49
#define BOOM_H 49
#define HUD_Y 118
#define HUD_H 42
void fill_rect(int x,int y,int w,int h,u16 color);
void draw_rect(int x,int y,int w,int h,u16 color,int thickness);
void put_pixel(int x,int y,u16 color);
void draw_line(int x0,int y0,int x1,int y1,u16 color);
void fill_circle(int cx,int cy,int r,u16 color);
void blit_sprite(const u16 *src,int w,int h,int dx,int dy,bool flip);
void draw_char(int x,int y,char c,u16 color,int scale);
void draw_text(int x,int y,const char *s,u16 color,int scale);
int text_width(const char *s,int scale);
void draw_text_center(int y,const char *s,u16 color,int scale);
void draw_text_shadow(int x,int y,const char *s,u16 color,int scale);
/* Off-screen Mode-3 renderer: draw a whole frame into EWRAM, present it atomically at VBlank. */
void gfx_begin_frame(void);
u16 *gfx_target(void);
void gfx_present(void);
#endif
