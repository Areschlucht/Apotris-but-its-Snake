#include <3ds.h>
#include "app.h"
#include "controls.h"
#include <stdio.h>
#include <sys/stat.h>
/* libctru framebuffers are rotated: x-major, bottom-to-top, BGR8. */
static void rect(void *ctx,int x,int y,int w,int h,Color c) {
 u8 *fb=ctx;
 for(int px=x;px<x+w;px++) for(int py=y;py<y+h;py++) {
  if(px<0 || px>=400 || py<0 || py>=240) continue;
  unsigned i=(px*240+239-py)*3;fb[i]=c.b;fb[i+1]=c.g;fb[i+2]=c.r;
 }
}
static void help(const App *a) {
 char up[32],down[32],left[32],right[32],ok[32],back[32],pause[32],boost[32];
 controls_action_name(a,INPUT_3DS,CONTROL_UP,up,sizeof(up));controls_action_name(a,INPUT_3DS,CONTROL_DOWN,down,sizeof(down));
 controls_action_name(a,INPUT_3DS,CONTROL_LEFT,left,sizeof(left));controls_action_name(a,INPUT_3DS,CONTROL_RIGHT,right,sizeof(right));
 controls_action_name(a,INPUT_3DS,CONTROL_CONFIRM,ok,sizeof(ok));controls_action_name(a,INPUT_3DS,CONTROL_BACK,back,sizeof(back));
 controls_action_name(a,INPUT_3DS,CONTROL_PAUSE,pause,sizeof(pause));controls_action_name(a,INPUT_3DS,CONTROL_BOOST,boost,sizeof(boost));
 printf("\x1b[2J\x1b[2;3HAPOSNAKE\n\n  Up: %s\n  Down: %s\n  Left: %s\n  Right: %s\n\n  Confirm: %s\n  Back: %s\n  Pause: %s\n  Boost: hold %s\n\n  Settings > Controls to rebind.\n  Quit from the main menu.\n\n  Reset controls: hold L + R +\n  START + SELECT for 2 seconds.\n\n  HOME and POWER remain system buttons.\n",up,down,left,right,ok,back,pause,boost);
}
int main(void) {
 gfxInitDefault();consoleInit(GFX_BOTTOM,NULL);
 mkdir("sdmc:/3ds",0777);mkdir("sdmc:/3ds/Snake",0777);
 const char *path="sdmc:/3ds/Snake/settings.cfg";App a;app_init(&a,path);a.last_input_device=INPUT_3DS;
 int revision=-1;u64 last=osGetTime();unsigned fps_ms=0,fps_frames=0;
 while(aptMainLoop()) {
  hidScanInput();u32 held=hidKeysHeld();bool state[INPUT_CODES]={0};
  for(int bit=0;bit<32;bit++) state[bit]=(held&(1u<<bit))!=0;
  controls_set_state(&a,INPUT_3DS,state,INPUT_CODES);
  u64 now=osGetTime();unsigned ms=(unsigned)(now-last);controls_update(&a,ms);
  if(a.quit_requested) break;
  if(revision!=a.controls_revision) {help(&a);revision=a.controls_revision;}
  fps_ms+=ms;fps_frames++;if(fps_ms>=500) {a.fps=(int)(fps_frames*1000/fps_ms);fps_ms=fps_frames=0;}
  app_tick(&a,ms);last=now;
  app_draw(&a,(Canvas){gfxGetFramebuffer(GFX_TOP,GFX_LEFT,NULL,NULL),rect,400,240});
  if(a.dirty && !app_save(&a,path)) {printf("\x1b[23;1HSave failed: check SD space.\n");a.dirty=false;}
  gfxFlushBuffers();gfxSwapBuffers();gspWaitForVBlank();
 }
 if(a.dirty) app_save(&a,path);
 gfxExit();return 0;
}
