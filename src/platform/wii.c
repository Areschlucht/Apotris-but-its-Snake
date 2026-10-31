#include <gccore.h>
#include <wiiuse/wpad.h>
#include <fat.h>
#include <malloc.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <ogc/lwp_watchdog.h>
#include "app.h"
#include "controls.h"
static volatile bool exiting,poweroff;
static void reset(u32 irq,void *ctx) {(void)irq;(void)ctx;exiting=true;}
static void power(void) {poweroff=true;exiting=true;}
static void remote_power(s32 channel) {(void)channel;power();}
static void rect(void *ctx,int x,int y,int w,int h,Color c) {
 (void)ctx;if(w<=0 || h<=0) return;
 GX_Begin(GX_QUADS,GX_VTXFMT0,4);
 GX_Position2f32(x,y);GX_Color4u8(c.r,c.g,c.b,255);
 GX_Position2f32(x+w,y);GX_Color4u8(c.r,c.g,c.b,255);
 GX_Position2f32(x+w,y+h);GX_Color4u8(c.r,c.g,c.b,255);
 GX_Position2f32(x,y+h);GX_Color4u8(c.r,c.g,c.b,255);GX_End();
}
static const char *save_path(void) {
 if(!fatInitDefault()) return NULL;
 const char *devices[]={"sd:","usb:"};static char path[128];
 for(unsigned i=0;i<2;i++) {
  struct stat st;if(stat(devices[i],&st)) continue;
  snprintf(path,sizeof(path),"%s/apps",devices[i]);mkdir(path,0777);
  snprintf(path,sizeof(path),"%s/apps/Aposnake",devices[i]);mkdir(path,0777);
  snprintf(path,sizeof(path),"%s/apps/Aposnake/settings.cfg",devices[i]);return path;
 }
 return NULL;
}
static void input(App *a) {
 WPAD_ScanPads();u32 k=WPAD_ButtonsHeld(0);bool state[INPUT_CODES]={0};
 const u32 remote[]={WPAD_BUTTON_UP,WPAD_BUTTON_DOWN,WPAD_BUTTON_LEFT,WPAD_BUTTON_RIGHT,WPAD_BUTTON_A,WPAD_BUTTON_B,WPAD_BUTTON_1,WPAD_BUTTON_2,WPAD_BUTTON_PLUS,WPAD_BUTTON_MINUS};
 for(int i=0;i<10;i++) state[i]=(k&remote[i])!=0;
 expansion_t exp;memset(&exp,0,sizeof(exp));WPAD_Expansion(0,&exp);
 if(exp.type==WPAD_EXP_CLASSIC) {
  const u32 classic[]={WPAD_CLASSIC_BUTTON_UP,WPAD_CLASSIC_BUTTON_RIGHT,WPAD_CLASSIC_BUTTON_DOWN,WPAD_CLASSIC_BUTTON_LEFT,WPAD_CLASSIC_BUTTON_A,WPAD_CLASSIC_BUTTON_B,WPAD_CLASSIC_BUTTON_X,WPAD_CLASSIC_BUTTON_Y};
  for(int i=0;i<8;i++) state[32+i]=(k&classic[i])!=0;
  const u32 extra[]={WPAD_CLASSIC_BUTTON_PLUS,WPAD_CLASSIC_BUTTON_MINUS,WPAD_CLASSIC_BUTTON_FULL_L,WPAD_CLASSIC_BUTTON_FULL_R,WPAD_CLASSIC_BUTTON_ZR,WPAD_CLASSIC_BUTTON_ZL};
  for(int i=0;i<6;i++) state[42+i]=(k&extra[i])!=0;
  joystick_t *j=&exp.classic.ljs;
  int dx=(int)j->pos.x-j->center.x,dy=(int)j->pos.y-j->center.y;
  int tx=((int)j->max.x-j->min.x)/4,ty=((int)j->max.y-j->min.y)/4;
  if(tx>0) {state[33]|=dx>tx;state[35]|=dx< -tx;}
  if(ty>0) {state[32]|=dy>ty;state[34]|=dy< -ty;}
 }
 if((k&WPAD_BUTTON_HOME) || (exp.type==WPAD_EXP_CLASSIC && (k&WPAD_CLASSIC_BUTTON_HOME))) exiting=true;
 controls_set_state(a,INPUT_WII,state,INPUT_CODES);
}
int main(void) {
 VIDEO_Init();WPAD_Init();WPAD_SetDataFormat(0,WPAD_FMT_BTNS_ACC);
 SYS_SetResetCallback(reset);SYS_SetPowerCallback(power);WPAD_SetPowerButtonCallback(remote_power);
 GXRModeObj *m=VIDEO_GetPreferredMode(NULL);
 void *fb[2]={MEM_K0_TO_K1(SYS_AllocateFramebuffer(m)),MEM_K0_TO_K1(SYS_AllocateFramebuffer(m))};
 void *fifo=memalign(32,256*1024);if(!fb[0] || !fb[1] || !fifo) return 1;
 memset(fifo,0,256*1024);VIDEO_Configure(m);VIDEO_SetNextFramebuffer(fb[0]);VIDEO_SetBlack(false);VIDEO_Flush();VIDEO_WaitVSync();
 GX_Init(fifo,256*1024);GX_SetCopyClear((GXColor){0,0,0,255},0x00ffffff);
 GX_SetViewport(0,0,m->fbWidth,m->efbHeight,0,1);GX_SetScissor(0,0,m->fbWidth,m->efbHeight);
 GX_SetDispCopyYScale(GX_GetYScaleFactor(m->efbHeight,m->xfbHeight));
 GX_SetDispCopySrc(0,0,m->fbWidth,m->efbHeight);GX_SetDispCopyDst(m->fbWidth,m->xfbHeight);
 GX_SetCopyFilter(m->aa,m->sample_pattern,GX_TRUE,m->vfilter);
 GX_SetFieldMode(m->field_rendering,m->viHeight==2*m->xfbHeight?GX_ENABLE:GX_DISABLE);
 GX_SetCullMode(GX_CULL_NONE);GX_SetZMode(GX_FALSE,GX_ALWAYS,GX_FALSE);GX_SetColorUpdate(GX_TRUE);
 GX_SetBlendMode(GX_BM_NONE,GX_BL_ONE,GX_BL_ZERO,GX_LO_CLEAR);
 GX_ClearVtxDesc();GX_SetVtxDesc(GX_VA_POS,GX_DIRECT);GX_SetVtxDesc(GX_VA_CLR0,GX_DIRECT);
 GX_SetVtxAttrFmt(GX_VTXFMT0,GX_VA_POS,GX_POS_XY,GX_F32,0);GX_SetVtxAttrFmt(GX_VTXFMT0,GX_VA_CLR0,GX_CLR_RGBA,GX_RGBA8,0);
 GX_SetNumChans(1);GX_SetNumTexGens(0);GX_SetNumTevStages(1);
 GX_SetTevOrder(GX_TEVSTAGE0,GX_TEXCOORDNULL,GX_TEXMAP_NULL,GX_COLOR0A0);GX_SetTevOp(GX_TEVSTAGE0,GX_PASSCLR);
 int width=CONF_GetAspectRatio()==CONF_ASPECT_16_9?854:640,height=480;
 Mtx44 projection;Mtx view;guOrtho(projection,0,height,0,width,0,1);guMtxIdentity(view);
 GX_LoadProjectionMtx(projection,GX_ORTHOGRAPHIC);GX_LoadPosMtxImm(view,GX_PNMTX0);GX_SetCurrentMtx(GX_PNMTX0);
 const char *path=save_path();App a;app_init(&a,path?path:"/missing-aposnake-settings");a.console_device=INPUT_WII;a.last_input_device=INPUT_WII;
 u64 last=gettime();unsigned fps_ms=0,frames=0;int back=1;
 while(!exiting && !a.quit_requested) {
  u64 now=gettime();unsigned ms=ticks_to_millisecs(now-last);last=now;input(&a);controls_update(&a,ms);app_tick(&a,ms);
  fps_ms+=ms;frames++;if(fps_ms>=500) {a.fps=frames*1000/fps_ms;frames=fps_ms=0;}
  app_draw(&a,(Canvas){NULL,rect,width,height});GX_DrawDone();GX_CopyDisp(fb[back],GX_TRUE);GX_Flush();
  VIDEO_SetNextFramebuffer(fb[back]);VIDEO_Flush();VIDEO_WaitVSync();back^=1;
  if(a.dirty && path) app_save(&a,path);
 }
 if(a.dirty && path) app_save(&a,path);
 WPAD_Shutdown();if(poweroff) SYS_ResetSystem(SYS_POWEROFF,0,0);
 return 0;
}
