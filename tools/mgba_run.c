/* Headless mGBA scripted runner used only for testing the GBA port. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <mgba/core/core.h>
#include <mgba/core/config.h>
#include <mgba/core/log.h>
#include <mgba/internal/gba/input.h>
static void quietLog(struct mLogger* l,int category,enum mLogLevel level,const char* format,va_list args){(void)l;(void)category;(void)level;(void)format;(void)args;}
static struct mLogger quietLogger={quietLog,NULL};
static uint32_t keys=0; static struct mCore* core; static color_t *buf; static uint32_t frames=0;
static uint32_t keybit(const char*k){if(!strcmp(k,"A"))return 1u<<GBA_KEY_A;if(!strcmp(k,"B"))return 1u<<GBA_KEY_B;if(!strcmp(k,"SELECT"))return 1u<<GBA_KEY_SELECT;if(!strcmp(k,"START"))return 1u<<GBA_KEY_START;if(!strcmp(k,"RIGHT"))return 1u<<GBA_KEY_RIGHT;if(!strcmp(k,"LEFT"))return 1u<<GBA_KEY_LEFT;if(!strcmp(k,"UP"))return 1u<<GBA_KEY_UP;if(!strcmp(k,"DOWN"))return 1u<<GBA_KEY_DOWN;if(!strcmp(k,"R"))return 1u<<GBA_KEY_R;if(!strcmp(k,"L"))return 1u<<GBA_KEY_L;if(!strcmp(k,"NONE"))return 0;return strtoul(k,0,0);}
static void run(int n){for(int i=0;i<n;i++){core->setKeys(core,keys);core->runFrame(core);frames++;}}
static void shot(const char*fn){FILE*f=fopen(fn,"wb");if(!f){perror(fn);return;}fprintf(f,"P6\n240 160\n255\n");for(int i=0;i<240*160;i++){uint32_t c=buf[i];unsigned char rgb[3];if(sizeof(color_t)==2){unsigned v=c;rgb[0]=((v>>0)&31)*255/31;rgb[1]=((v>>5)&31)*255/31;rgb[2]=((v>>10)&31)*255/31;}else{rgb[0]=(c&255);rgb[1]=((c>>8)&255);rgb[2]=((c>>16)&255);}fwrite(rgb,1,3,f);}fclose(f);printf("shot %s frame %u\n",fn,frames);}
int main(int argc,char**argv){setvbuf(stdout,NULL,_IONBF,0);mLogSetDefaultLogger(&quietLogger);if(argc<2){fprintf(stderr,"usage: %s rom.gba\n",argv[0]);return 2;}const char*rom=argv[1];core=mCoreFind(rom);if(!core){fprintf(stderr,"mCoreFind failed\n");return 1;}if(!core->init(core)){fprintf(stderr,"init failed\n");return 1;}mCoreInitConfig(core,"test");buf=calloc(240*160,sizeof(color_t));core->setVideoBuffer(core,buf,240);if(!mCoreLoadFile(core,rom)){fprintf(stderr,"mCoreLoadFile failed\n");return 1;}core->reset(core);char line[512];while(fgets(line,sizeof(line),stdin)){char cmd[64],arg[400];arg[0]=0;sscanf(line,"%63s %399s",cmd,arg);if(!strcmp(cmd,"run")){run(atoi(arg));}else if(!strcmp(cmd,"keys")){keys=0;char*t=strtok(arg,",");while(t){keys|=keybit(t);t=strtok(NULL,",");}}else if(!strcmp(cmd,"tap")){uint32_t old=keys;keys|=keybit(arg);run(2);keys=old;run(1);}else if(!strcmp(cmd,"hold")){keys|=keybit(arg);}else if(!strcmp(cmd,"release")){keys&=~keybit(arg);}else if(!strcmp(cmd,"shot")){shot(arg);}else if(!strcmp(cmd,"frame")){printf("frame %u\n",frames);}else if(!strcmp(cmd,"reg")){unsigned a=strtoul(arg,0,16);printf("reg[%08X]=%08X\n",a,core->busRead32(core,a));}else if(!strcmp(cmd,"read8")){unsigned a=strtoul(arg,0,16);printf("read8[%08X]=%02X\n",a,core->busRead8(core,a));}else if(!strcmp(cmd,"quit")){break;}else if(!strcmp(cmd,"cpu")){const char*names[]={"r0","r1","r2","r3","r4","r5","r6","r7","r8","r9","r10","r11","r12","sp","lr","pc","cpsr"};for(int i=0;i<17;i++){uint32_t v=0;if(core->readRegister(core,names[i],&v))printf("%s=%08X ",names[i],v);}printf("\n");}else if(!strcmp(cmd,"frame")){printf("frame %u\n",frames);}else if(cmd[0]!='#'){printf("unknown %s\n",cmd);}}
core->deinit(core);free(buf);return 0;}
