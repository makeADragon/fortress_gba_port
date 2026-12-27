/* Fortress2 Blue Arcade - Game Boy Advance fan port / playable demake.
 * Original game (c) Chun Sejin / EOLITH et al.; this local port uses decoded artwork
 * from the user-supplied bundle and a new bare-metal GBA runtime.
 */
#include "gba.h"
#include "gfx.h"
#include "stage_meta.h"
#include "fx_meta.h"

typedef struct {
    const char *name;
    u8 defence, movep, p1, p2, anglep, rangep;
} RosterDef;
/* Names and six measured stat bars recovered from the original character-select UI. */
static const RosterDef roster[12] = {
    {"CATAPULT",     64,32,48,24,72,28},
    {"CROSS BOW",    61,34,52,16,64,28},
    {"CANNON",       56,31,25,62,39,27},
    {"CARROT TANK",  72,39,35,29,32,28},
    {"DUKE TANK",    78,38,38,24,32,29},
    {"MISSILE",      75,36,21,15,32,36},
    {"MULTI MISSLE", 73,35,27,10,36,34},
    {"LASER TANK",   60,49,34,15,27,32},
    {"MINE LANDER",  72,36,35,47,35,31},
    {"ION ATTACKER", 59,44,32,43,43,38},
    {"POSEIDON",     66,35,36,31,40,37},
    {"SECWIND",      59,49,35,26,32,36},
};
typedef struct {
    const RosterDef *def;
    int x,y,hp,maxhp,fuel,maxfuel,angle,power,ammo,dmg1,dmg2,maxangle;
} Fighter;
enum { ST_TITLE, ST_SELECT, ST_INTRO, ST_BATTLE, ST_RESULT };
enum { PH_AIM, PH_CPU_WAIT, PH_FLY, PH_EXPLODE };
static int state=ST_TITLE, selected=0, stage_pref=0, battle_no=0, enemy_idx=1, player_idx=0;
static int state_ticks=0, paused=0, wins=0, result_win=0;
static Fighter me,com;
static int turn=0, wind=0, phase=PH_AIM, phase_timer=0, anim_tick=0;
static int aim_repeat=0, move_delay=0, power_repeat=0, notice_timer=0;
static const char *notice_text=0;
static u32 rng_state=0x71A2C3E5u;
static u16 held=0, prev_held=0;
static s32 proj_xq,proj_yq,vel_xq,vel_yq;
static int shot_owner=0, shot_special=0;
static int boom_x=0,boom_y=0,boom_r=30,boom_age=0,boom_active=0;
static int pop_dmg[2]={0,0}, pop_age[2]={-1,-1};
static int intro_timer=0, result_ticks=0, random_preview=0;
static int select_drawn=0, intro_drawn=0, result_drawn=0;

/* ---- small helpers ---- */
static u32 rng_next(void){ u32 x=rng_state; x^=x<<13; x^=x>>17; x^=x<<5; rng_state=x; return x; }
static int rng_range(int lo,int hi){ if(hi<=lo)return lo; return lo+(int)(rng_next()%(u32)(hi-lo+1)); }
static int min_i(int a,int b){return a<b?a:b;} static int max_i(int a,int b){return a>b?a:b;}
static int clamp_i(int v,int lo,int hi){return v<lo?lo:(v>hi?hi:v);}
static int abs_i(int v){return v<0?-v:v;}
/* stage_meta stores bytes; fetch by selected stage. */
static inline int ground(int x){ if(x<0)x=0; if(x>239)x=239; return (int)stage_surface[clamp_i(stage_pref,0,NUM_STAGES-1)][x]; }
static const u16 *stage_bg(int i){ switch(i){case 0:return stage0_frame_bin;case 1:return stage1_frame_bin;case 2:return stage2_frame_bin;default:return stage3_frame_bin;} }
static const u16 *stage_fg(int i){ switch(i){case 0:return stage0_fg_bin;case 1:return stage1_fg_bin;case 2:return stage2_fg_bin;default:return stage3_fg_bin;} }
static void poll_keys(void){ prev_held=held; held=(u16)((~REG_KEYINPUT)&0x03FF); }
static int pressed(u16 mask){ return (held&mask)&&!(prev_held&mask); }

/* Generated 12-bit sine/cosine constants, resolution 4096. */
static const s16 sin_tab[91] = {
0, 71, 143, 214, 286, 357, 428, 499, 570, 641, 711, 782, 852, 921, 991, 1060, 1129, 1198, 1266, 1334, 1401, 1468, 1534, 1600, 1666, 1731, 1796, 1860, 1923, 1986, 2048, 2110, 2171, 2231, 2290, 2349, 2408, 2465, 2522, 2578, 2633, 2687, 2741, 2793, 2845, 2896, 2946, 2996, 3044, 3091, 3138, 3183, 3228, 3271, 3314, 3355, 3396, 3435, 3474, 3511, 3547, 3582, 3617, 3650, 3681, 3712, 3742, 3770, 3798, 3824, 3849, 3873, 3896, 3917, 3937, 3956, 3974, 3991, 4006, 4021, 4034, 4046, 4056, 4065, 4074, 4080, 4086, 4090, 4094, 4095, 4096
};
static int sin_q(int deg){ if(deg<0)deg=0;if(deg>90)deg=90; return sin_tab[deg]; }
static int cos_q(int deg){ return sin_q(90-deg); }

/* ---- setup ---- */
static void prepare_fighter(Fighter *f,int idx){
    f->def=&roster[idx]; f->maxhp=96+((int)f->def->defence-60); f->hp=f->maxhp;
    f->maxfuel=f->def->movep; f->fuel=f->maxfuel; f->dmg1=12+(int)f->def->p1/2; f->dmg2=12+(int)f->def->p2/2;
    f->maxangle=45+(int)f->def->anglep/2; if(f->maxangle>85)f->maxangle=85;
    f->angle=min_i(45,f->maxangle); f->power=65; f->ammo=2;
}
static void place_fighters(void){ me.x=44; com.x=196; me.y=ground(me.x); com.y=ground(com.x); }
static void setup_battle(void){
    prepare_fighter(&me,player_idx); prepare_fighter(&com,enemy_idx); place_fighters();
    turn=0; phase=PH_AIM; phase_timer=0; anim_tick=0; boom_active=0; paused=0; notice_timer=0;
    pop_age[0]=pop_age[1]=-1; pop_dmg[0]=pop_dmg[1]=0;
    wind=rng_range(-9,9); if(wind==0)wind=(rng_next()&1)?3:-3;
    aim_repeat=move_delay=power_repeat=0;
}
static int choose_enemy(int player,int no){ int e=(player+2+no*5)%12; if(e==player)e=(e+1)%12; return e; }

/* ---- ballistics ---- */
static void launch_shot(int shooter,int special){
    Fighter *f=shooter?&com:&me; int facing=shooter?-1:1;
    s32 speed=78643+(s32)((int)f->def->rangep-28)*600+(s32)f->power*1442;
    int co=cos_q(f->angle),si=sin_q(f->angle);
    vel_xq=(s32)((facing*(s32)((speed*co)>>12)));
    vel_yq=-(s32)((speed*si)>>12);
    proj_xq=(s32)((f->x+facing*10)<<16); proj_yq=(s32)((f->y-19)<<16);
    shot_owner=shooter; shot_special=special; if(special)f->ammo--;
    anim_tick=0; phase=PH_FLY; notice_timer=0;
}
static int simulate_shot(int sx,int sy,int facing,int angle,int power,int windv,int tx,int ty,int *ox,int *oy){
    s32 speed=78643+(s32)((int)com.def->rangep-28)*600+(s32)power*1442;
    s32 vx=-((speed*cos_q(angle))>>12),vy=-((speed*sin_q(angle))>>12);
    s32 px=(s32)(sx+facing*10)<<16, py=(s32)(sy-19)<<16;
    for(int step=0;step<500;step++){
        vx+=(s32)windv*60; vy+=2621; px+=vx; py+=vy;
        int ix=px>>16,iy=py>>16;
        if((uint32_t)ix<240u && (uint32_t)iy<200u){
            int dx=ix-tx,dy=iy-ty; if(dx*dx+dy*dy<=17*17){*ox=ix;*oy=iy;return 1;}
        }
        if(ix<-8||ix>=248||iy>148)return 0;
        if(iy>=0&&ix>=0&&ix<240&&iy>=ground(ix)){*ox=ix;*oy=iy;return 1;}
    }
    return 0;
}
static void cpu_plan(void){
    int bestscore=1000000,bang=45,bpow=70; int ma=min_i(com.maxangle,82);
    int tx=me.x,ty=me.y-18;
    for(int a=15;a<=ma;a+=5){
        for(int p=45;p<=100;p+=5){
            int ox=0,oy=0; int hit=simulate_shot(com.x,com.y,-1,a,p,wind,tx,ty,&ox,&oy);
            int score=hit?(abs_i(ox-tx)+abs_i(oy-ty)):50000+abs_i(ox-tx);
            /* Prefer reasonably efficient arcs when scores tie. */
            if(score<bestscore){bestscore=score;bang=a;bpow=p;}
        }
    }
    int err=rng_range(-5,5); bpow=clamp_i(bpow+err,30,100);
    if((rng_next()%3)==0) bang=clamp_i(bang+(int)(rng_next()%5)-2,12,com.maxangle);
    com.angle=bang; com.power=bpow;
    int spec=0;
    if(com.ammo>0 && com.dmg2>com.dmg1 && ((rng_next()%100)<48 || me.hp<38)) spec=1;
    launch_shot(1,spec);
}
static int damage_roll(Fighter *att,Fighter *tgt,int special,int dist){
    int base=special?att->dmg2:att->dmg1;
    int raw=(base*(55+att->power*3/4))/100;
    if(dist<=9)raw=(raw*115)/100;
    int fall=(100-(dist*75)/boom_r); if(fall<0)fall=0;
    int defmod=132-(int)tgt->def->defence/2;
    int dmg=(raw*fall*defmod)/10000;
    if(dmg<1)dmg=1;
    return dmg;
}
static void apply_blast(int bx,int by,int radius){
    Fighter *fs[2]={&me,&com};
    for(int i=0;i<2;i++){
        int dx=bx-fs[i]->x,dy=by-(fs[i]->y-18); int sumsq=dx*dx+dy*dy; int dist=0; while((dist+1)*(dist+1)<=sumsq)dist++;
        if(dist<radius){
            int d=damage_roll(shot_owner?&com:&me,fs[i],shot_special,dist);
            if(dist<=9)d+=3;
            fs[i]->hp-=d; if(fs[i]->hp<0)fs[i]->hp=0;
            pop_dmg[i]=d; pop_age[i]=0;
        }
    }
}
static void detonate(int x,int y){
    boom_x=x;boom_y=y;boom_active=1;boom_age=0;boom_r=shot_special?40:30;
    phase=PH_EXPLODE; phase_timer=0; apply_blast(x,y,boom_r);
}
static void end_of_attack(void){
    boom_active=0;
    if(me.hp<=0||com.hp<=0){ result_win=(com.hp<=0&&me.hp>0); result_ticks=0; if(result_win)wins++; state=ST_RESULT; return; }
    turn^=1; wind=rng_range(-9,9); if(wind==0)wind=(rng_next()&1)?2:-2;
    notice_timer=0;
    if(turn==0){ phase=PH_AIM; me.fuel=me.maxfuel; me.angle=min_i(45,me.maxangle); me.power=65; aim_repeat=move_delay=power_repeat=0; }
    else { phase=PH_CPU_WAIT; phase_timer=34; com.fuel=com.maxfuel; com.angle=min_i(45,com.maxangle); com.power=65; }
}

/* ---- strings without libc printf ---- */
static void put_int(char **p,int v){ char t[12];int n=0;if(v<0){*(*p)++='-';v=-v;}do{t[n++]=(char)('0'+v%10);v/=10;}while(v);while(n)*(*p)++=t[--n]; }
static void status_text(int which){
    char buf[24]; char *p=buf; int val=0;
    if(which==0){ int w=wind; const char* s="WIND "; while(*s)*p++=*s++; if(w>0)*p++='+'; put_int(&p,w); }
    else if(which==1){ Fighter*f=turn?&com:&me; const char*s="ANGLE ";while(*s)*p++=*s++;val=f->angle;put_int(&p,val); }
    else { Fighter*f=turn?&com:&me; const char*s="POWER ";while(*s)*p++=*s++;val=f->power;put_int(&p,val); }
    *p=0;
    u16 col=which==0?RGB15(95,230,255):(which==1?RGB15(255,255,235):RGB15(255,180,55));
    int x=which==0?4:(which==1?88:166);
    draw_text(x,2,buf,col,1);
}

/* ---- drawing ---- */
static void draw_select(void){
    dma_copy(select_bin,gfx_target(),240*160);
    int shown=(selected==12)?random_preview:selected; const RosterDef *d=&roster[shown];
    static const int raw[6]={0}; (void)raw;
    u8 stats[6]={d->defence,d->movep,d->p1,d->p2,d->anglep,d->rangep};
    static const int ys[6]={120,127,134,141,148,155};
    u16 gold=RGB15(255,233,96),hot=RGB15(255,246,170);
    for(int i=0;i<6;i++){ int len=((int)stats[i]*3)/4; fill_rect(45,ys[i],len,2,gold); if(len>4)fill_rect(45,ys[i],len-2,1,hot); }
    draw_text_shadow(45,108,d->name,RGB15(255,245,90),1);
    /* roster index / random in the empty centre timer plate */
    char num[10]; char*p=num; if(selected==12){const char*s="RANDOM";while(*s)*p++=*s++;}else{put_int(&p,shown+1);*p++='/';put_int(&p,12);} *p=0;
    int nx=120-text_width(num,1)/2; draw_text(nx+1,125,num,RGB15(8,24,60),1); draw_text(nx,124,num,RGB15(235,248,255),1);
    /* selection frame, sized over the original template's roster cells */
    u16 cyan=RGB15(40,220,255),yellow=RGB15(255,240,70);
    if(selected<12){int c=selected%6,r=selected/6;int x=5+34*c,y=31+32*r;draw_rect(x,y,35,29,yellow,2);draw_rect(x+1,y+1,33,27,cyan,1);}
    else draw_rect(208,31,28,61,yellow,2);
    /* map preference plate, overlaying only unused second-player labels */
    fill_rect(146,142,92,17,RGB15(10,18,46)); draw_rect(146,142,92,17,RGB15(70,140,220),1);
    draw_text(150,145,"MAP L/R:",RGB15(120,230,255),1); draw_text(150,152,stage_names[clamp_i(stage_pref,0,NUM_STAGES-1)],RGB15(255,235,120),1);
}
static void draw_intro(void){
    dma_copy(challenger_bin,gfx_target(),240*160);
    fill_rect(0,140,240,20,RGB15(6,10,28)); draw_rect(0,140,240,20,RGB15(220,110,50),1);
    char buf[48];char*p=buf;const char*s="RIVAL: ";while(*s)*p++=*s++;s=roster[enemy_idx].name;while(*s)*p++=*s++;*p=0;
    draw_text_center(146,buf,RGB15(255,226,105),1);
}
static void draw_popups(void){
    static const int xs[2]={0,0};
    (void)xs;
    for(int i=0;i<2;i++)if(pop_age[i]>=0&&pop_age[i]<48){
        Fighter*f=i?&com:&me; char buf[12];char*p=buf;*p++='-';put_int(&p,pop_dmg[i]);*p=0;
        int yy=f->y-42-pop_age[i]/4; if(yy<11)yy=11;
        int xx=clamp_i(f->x-text_width(buf,1)/2,2,220);
        draw_text(xx+1,yy+1,buf,RGB15(20,10,10),1); draw_text(xx,yy,buf,pop_age[i]>36?RGB15(255,255,180):RGB15(255,120,80),1);
    }
    if(notice_timer>0&&notice_text){draw_text_shadow((240-text_width(notice_text,1))/2,16,notice_text,RGB15(255,230,90),1);}
}
static void draw_pause_overlay(void){
    fill_rect(22,20,196,116,RGB15(6,10,26)); draw_rect(22,20,196,116,RGB15(255,220,95),2); draw_rect(25,23,190,110,RGB15(80,160,240),1);
    draw_text_center(29,"PAUSED",RGB15(255,222,95),1);
    static const char *const lines[]={"UP/DOWN  AIM ANGLE","LEFT/RIGHT  MOVE","L/R  SET POWER","A  FIRE NORMAL","B  FIRE SPECIAL","START  RESUME","SELECT  TITLE"};
    for(int i=0;i<7;i++)draw_text_center(42+i*10,lines[i],i==4?RGB15(255,185,85):RGB15(220,238,255),1);
    char buf[24];char*p=buf;const char*s="SPECIAL AMMO: ";while(*s)*p++=*s++;put_int(&p,me.ammo);*p=0;draw_text_center(114,buf,RGB15(100,235,130),1);
}
static void draw_battle(void){
    dma_copy(stage_bg(stage_pref),gfx_target(),240*WORLD_H);
    /* dark instrument ribbon */
    fill_rect(0,0,240,10,RGB15(7,12,30)); fill_rect(0,10,240,1,RGB15(55,105,180));
    status_text(0);status_text(1);status_text(2);
    if(turn==1&&phase==PH_CPU_WAIT){ int blink=((anim_tick>>4)&1); draw_text_center(28,blink?"COM IS AIMING...":"COM TURN",RGB15(255,140,80),1); }
    else if(turn==0&&phase==PH_AIM){ draw_text_center(26,"YOUR TURN",RGB15(170,235,255),1); }
    /* labels */
    int py=me.y-45;if(py<14)py=14; draw_text_shadow(me.x-8,py,"1P",RGB15(90,220,255),1); draw_line(me.x,py+9,me.x-3,py+13,RGB15(255,70,70));draw_line(me.x,py+9,me.x+3,py+13,RGB15(255,70,70));
    int cy=com.y-45;if(cy<14)cy=14; draw_text_shadow(com.x-10,cy,"COM",RGB15(255,150,90),1); draw_line(com.x,cy+9,com.x-3,cy+13,RGB15(255,70,70));draw_line(com.x,cy+9,com.x+3,cy+13,RGB15(255,70,70));
    /* tanks are the original transparent character-select vehicle graphics */
    const u16 *atlas=icons_bin;
    blit_sprite(atlas+((player_idx) * ICON_W * ICON_H),ICON_W,ICON_H,me.x-ICON_W/2,me.y-ICON_H+1,false);
    blit_sprite(atlas+((enemy_idx) * ICON_W * ICON_H),ICON_W,ICON_H,com.x-ICON_W/2,com.y-ICON_H+1,true);
    /* aiming vector on the field */
    if(turn==0&&phase==PH_AIM){ int co=cos_q(me.angle),si=sin_q(me.angle); int x0=me.x+12,y0=me.y-19; int x1=x0+((co*17)>>12),y1=y0-((si*17)>>12); draw_line(x0,y0,x1,y1,RGB15(255,240,80)); put_pixel(x1,y1,RGB15(255,255,220)); }
    /* authentic rocket animation */
    if(phase==PH_FLY){ int ix=proj_xq>>16,iy=proj_yq>>16; int bob=((anim_tick>>2)&1); int rdx=shot_owner?(ix-12):(ix-38); blit_sprite(rocket_bin,ROCKET_W,ROCKET_H,rdx,iy-9+bob,shot_owner!=1); }
    /* authentic fireball */
    if(boom_active&&boom_age>=0&&boom_age<36){int fr=boom_age/2;if(fr>17)fr=17;int fw=fx_w[fr],fh=fx_h[fr];blit_sprite(explosion_bin+fx_off[fr],fw,fh,boom_x-fw/2,boom_y-fh/2,false);}
    draw_popups();
    /* authentic HUD skin */
    dma_copy(hud_bin,gfx_target()+HUD_Y*240,240*HUD_H);
    Fighter *active=(turn==0)?&me:&com;
    /* energy / power / move fills inside the skin's black gauge wells */
    u16 eg=(me.hp*4<me.maxhp && ((anim_tick>>3)&1))?RGB15(255,110,50):RGB15(35,245,55);
    fill_rect(106,HUD_Y+22,(me.hp*104)/me.maxhp,5,eg);
    fill_rect(106,HUD_Y+29,(active->power*104)/100,5,RGB15(255,130,30));
    fill_rect(106,HUD_Y+36,(me.fuel*104)/me.maxfuel,5,RGB15(255,220,45));
    /* wind bar inside its authentic well */
    int wc=195+17; int ww=(abs_i(wind)*17)/9; if(ww<1)ww=1; if(wind>=0)fill_rect(wc,HUD_Y+7,ww,4,RGB15(255,190,50));else fill_rect(wc-ww,HUD_Y+7,ww,4,RGB15(80,210,255));
    /* special rockets in item slots */
    for(int i=0;i<me.ammo&&i<4;i++){int sx=82+i*16,sy=HUD_Y+8;fill_rect(sx+4,sy+1,3,6,RGB15(255,110,35));fill_rect(sx+3,sy+7,5,2,RGB15(255,225,90));fill_rect(sx+2,sy+8,1,1,RGB15(255,245,200));fill_rect(sx+8,sy+8,1,1,RGB15(255,245,200));}
    /* live turn / player badge */
    fill_rect(219,HUD_Y+22,11,11,RGB15(8,14,30));
    if(turn==0)draw_text(222,HUD_Y+24,"1P",RGB15(110,215,255),1); else draw_text(219,HUD_Y+24,"COM",RGB15(255,140,85),1);
    /* HUD analogue angle needle */
    int co=cos_q(active->angle),si=sin_q(active->angle); int facing=turn?-1:1; int dcx=29,dcy=HUD_Y+22;
    int nx=dcx+(facing*co*17>>12),ny=dcy-(si*17>>12); draw_line(dcx,dcy,nx,ny,RGB15(255,65,70)); draw_line(dcx,dcy+1,nx,ny+1,RGB15(255,150,85)); put_pixel(dcx,dcy,RGB15(255,245,210));
    if(paused)draw_pause_overlay();
}
static void draw_result(void){
    dma_copy(result_win?victory_bin:gameover_bin,gfx_target(),240*160);
    if(result_win){
        fill_rect(0,2,240,25,RGB15(6,10,28)); draw_rect(0,2,240,25,RGB15(255,206,82),1);
        draw_text_center(8,"VICTORY!",RGB15(255,224,90),2);
    }
    fill_rect(0,137,240,23,RGB15(6,10,28)); draw_rect(0,137,240,23,RGB15(255,196,80),1);
    if(result_win){
        char buf[42];char*p=buf;const char*s="A: NEXT RIVAL   B: TITLE";while(*s)*p++=*s++;*p=0;
        draw_text_center(140,buf,RGB15(240,245,255),1);
        p=buf;s="ARCADE WINS ";while(*s)*p++=*s++;put_int(&p,wins);*p=0;draw_text_center(149,buf,RGB15(255,215,95),1);
    } else {
        draw_text_center(140,"A: RETRY      B: TITLE",RGB15(240,245,255),1);
        draw_text_center(149,"THE FORTRESS STANDS",RGB15(255,145,100),1);
    }
}
static void draw_title(void){
    dma_copy(title_bin,gfx_target(),240*160);
    fill_rect(40,142,160,14,RGB15(8,14,34)); draw_rect(40,142,160,14,RGB15(80,160,240),1);
    if((state_ticks&31)<24)draw_text_center(146,"PRESS START OR A",RGB15(255,235,115),1);
}

/* ---- updates ---- */
static void navigate_select(int dir){
    if(selected==12){
        if(dir==0)selected=11; else if(dir==1)selected=6; else if(dir==2)selected=5; else selected=7;
        return;
    }
    int c=selected%6,r=selected/6;
    if(dir==2){ if(c>0)selected--; else selected+=5; }
    else if(dir==3){ if(c<5)selected++; else selected+=6; }
    else if(dir==0){ if(r==1)selected-=6; }
    else if(dir==1){ if(r==0)selected+=6; }
    if(selected==12)random_preview=rng_range(0,11);
}
static void update_battle(void){
    anim_tick++;
    for(int i=0;i<2;i++)if(pop_age[i]>=0){pop_age[i]++;if(pop_age[i]>=55)pop_age[i]=-1;}
    if(notice_timer>0)notice_timer--;
    if(phase==PH_FLY){
        vel_xq+=(s32)wind*60; vel_yq+=2621; proj_xq+=vel_xq; proj_yq+=vel_yq;
        int ix=proj_xq>>16,iy=proj_yq>>16;
        if(ix<-8||ix>=248||iy>148){ phase=PH_EXPLODE; boom_active=0; phase_timer=38; }
        else if(ix>=0&&ix<240){
            int tx=shot_owner?me.x:com.x,ty=(shot_owner?me.y:com.y)-18; int dx=ix-tx,dy=iy-ty;
            if(dx*dx+dy*dy<=17*17){ detonate(tx,ty); }
            else if(iy>=0&&iy<WORLD_H&&iy>=ground(ix)){ detonate(ix,iy); }
        }
    } else if(phase==PH_EXPLODE){
        if(boom_active){ boom_age++; if(boom_age>=36){ end_of_attack(); } }
        else { if(phase_timer>0)phase_timer--; else end_of_attack(); }
    } else if(phase==PH_CPU_WAIT){
        if(phase_timer>0)phase_timer--;
        if(phase_timer==0){ cpu_plan(); }
    } else if(phase==PH_AIM){
        if(pressed(KEY_A)){ launch_shot(0,0); return; }
        if(pressed(KEY_B)){
            if(me.ammo>0){ launch_shot(0,1); return; }
            else {notice_text="NO SPECIAL AMMO";notice_timer=45;}
        }
        if(held&(KEY_UP|KEY_DOWN)){
            if(aim_repeat==0){ if(held&KEY_UP)me.angle++; if(held&KEY_DOWN)me.angle--; me.angle=clamp_i(me.angle,5,me.maxangle); aim_repeat=5; }
            else aim_repeat--;
        } else aim_repeat=0;
        if(held&(KEY_L|KEY_R)){
            if(power_repeat==0){ if(held&KEY_R)me.power+=5; if(held&KEY_L)me.power-=5; me.power=clamp_i(me.power,20,100); power_repeat=3; }
            else power_repeat--;
        } else power_repeat=0;
        if(held&(KEY_LEFT|KEY_RIGHT)){
            if(move_delay==0&&me.fuel>0){
                int nx=me.x+((held&KEY_RIGHT)?1:-1);
                if(nx>=28&&nx<=212&&abs_i(nx-com.x)>38){ me.x=nx;me.fuel--;me.y=ground(nx); }
                move_delay=1;
            } else if(move_delay>0)move_delay--;
        } else move_delay=0;
    }
}

int main(void){
    REG_IME=0; REG_WAITCNT=0x4317;
    REG_DISPCNT=DCNT_MODE3|DCNT_BG2_ENABLE;
    for(;;){
        /* Every iteration paints one complete frame into an EWRAM shadow page. */
        gfx_begin_frame();
        poll_keys();
        state_ticks++;
        switch(state){
        case ST_TITLE:
            draw_title();
            if(pressed(KEY_A|KEY_START)){ state=ST_SELECT; state_ticks=0; selected=0; battle_no=0; wins=0; select_drawn=0; }
            break;
        case ST_SELECT: {
            int dirty=!select_drawn;
            if(pressed(KEY_LEFT)){navigate_select(2);dirty=1;}
            if(pressed(KEY_RIGHT)){navigate_select(3);dirty=1;}
            if(pressed(KEY_UP)){navigate_select(0);dirty=1;}
            if(pressed(KEY_DOWN)){navigate_select(1);dirty=1;}
            if(pressed(KEY_L)){stage_pref=(stage_pref+NUM_STAGES-1)%NUM_STAGES;dirty=1;}
            if(pressed(KEY_R)){stage_pref=(stage_pref+1)%NUM_STAGES;dirty=1;}
            (void)dirty;
            draw_select(); select_drawn=1; /* both shadow pages must hold current UI */
            if(pressed(KEY_B)){state=ST_TITLE;state_ticks=0;}
            else if(pressed(KEY_A|KEY_START)){
                player_idx=(selected==12)?random_preview:selected; enemy_idx=choose_enemy(player_idx,battle_no);
                setup_battle(); intro_timer=78; state=ST_INTRO;state_ticks=0;intro_drawn=0;
            }
            break; }
        case ST_INTRO:
            draw_intro(); intro_drawn=1;
            if(intro_timer>0)intro_timer--;
            if(intro_timer==0||pressed(KEY_A|KEY_START)){state=ST_BATTLE;state_ticks=0;}
            break;
        case ST_BATTLE:
            if(pressed(KEY_START))paused=!paused;
            if(paused){ if(pressed(KEY_SELECT)){state=ST_TITLE;state_ticks=0;paused=0;} }
            else update_battle();
            /* Even on a transition frame (result reached) finish painting a coherent scene. */
            draw_battle();
            break;
        case ST_RESULT:
            draw_result(); result_drawn=1;
            result_ticks++;
            if(pressed(KEY_A)&&result_ticks>20){ battle_no++; enemy_idx=choose_enemy(player_idx,battle_no); setup_battle(); intro_timer=78; state=ST_INTRO;state_ticks=0;intro_drawn=0; }
            else if(pressed(KEY_B)&&result_ticks>10){state=ST_TITLE;state_ticks=0;}
            break;
        }
        /* Swap at VBlank: DMA copies the completed page while the CPU is free to
           start the next complete frame in the opposite shadow page. */
        wait_vblank();
        gfx_present();
    }
}
