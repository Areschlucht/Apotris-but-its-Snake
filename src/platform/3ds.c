#include <3ds.h>
#include "app.h"
#include "controls.h"
#include <errno.h>
#include <stdio.h>
#include <sys/stat.h>

static const char sd_save[]="sdmc:/3ds/Snake/settings.cfg";
static const char title_save[]="save:/settings.cfg";

static bool mount_title_save(void) {
 FS_Path root=fsMakePath(PATH_EMPTY,"");
 Result result=archiveMount(ARCHIVE_SAVEDATA,root,"save");
 /* The FS service reports description 340 for an unformatted archive. */
 if(R_FAILED(result) && R_MODULE(result)==RM_FS && R_DESCRIPTION(result)==340) {
  result=FSUSER_FormatSaveData(ARCHIVE_SAVEDATA,root,0,1,4,1,5,false);
  if(R_SUCCEEDED(result)) result=archiveMount(ARCHIVE_SAVEDATA,root,"save");
 }
 return R_SUCCEEDED(result);
}

static bool save_settings(App *a,const char *path,bool installed) {
 if(!app_save(a,path)) return false;
 if(installed && R_FAILED(archiveCommitSaveData("save"))) {
  a->dirty=true;
  return false;
 }
 return true;
}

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
 bool installed=!envIsHomebrew();
 const char *path=sd_save;
 bool migrate=false;
 if(installed) {
  path=mount_title_save()?title_save:NULL;
  struct stat info;
  migrate=path && stat(path,&info)!=0 && errno==ENOENT && stat(sd_save,&info)==0;
 } else {
  mkdir("sdmc:/3ds",0777);mkdir("sdmc:/3ds/Snake",0777);
 }
 App a;
 app_init(&a,path && !migrate?path:sd_save);
 a.last_input_device=INPUT_3DS;
 if(migrate) a.dirty=true;
 int revision=-1;u64 last=osGetTime();unsigned fps_ms=0,fps_frames=0;
 u64 save_retry_at=0;
 while(aptMainLoop()) {
  hidScanInput();u32 held=hidKeysHeld();bool state[INPUT_CODES]={0};
  for(int bit=0;bit<32;bit++) state[bit]=(held&(1u<<bit))!=0;
  controls_set_state(&a,INPUT_3DS,state,INPUT_CODES);
  u64 now=osGetTime();unsigned ms=(unsigned)(now-last);controls_update(&a,ms);
  if(a.quit_requested) break;
  if(revision!=a.controls_revision) {
   help(&a);revision=a.controls_revision;
   if(!path) printf("\x1b[23;1HCould not open the title save.\n");
  }
  fps_ms+=ms;fps_frames++;if(fps_ms>=500) {a.fps=(int)(fps_frames*1000/fps_ms);fps_ms=fps_frames=0;}
  app_tick(&a,ms);last=now;
  app_draw(&a,(Canvas){gfxGetFramebuffer(GFX_TOP,GFX_LEFT,NULL,NULL),rect,400,240});
  gfxFlushBuffers();gfxSwapBuffers();gspWaitForVBlank();
  /* Batch SD writes until gameplay is paused or has ended. */
  if(path && a.dirty && a.screen!=PLAY && now>=save_retry_at) {
   if(save_settings(&a,path,installed)) {
    if(save_retry_at) printf("\x1b[23;1H\x1b[2K");
    save_retry_at=0;
   } else {
    printf("\x1b[23;1HSave failed: check SD space.\n");
    save_retry_at=osGetTime()+1000;
   }
   /* Exclude SD write time from the first gameplay tick after a pause. */
   last=osGetTime();
  }
 }
 if(path && a.dirty) save_settings(&a,path,installed);
 if(installed && path) archiveUnmount("save");
 gfxExit();return 0;
}
