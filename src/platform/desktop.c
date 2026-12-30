#define SDL_MAIN_HANDLED
#include <SDL.h>
#include "app.h"
#include "controls.h"
#include "visuals.h"
#include "../../assets/branding/desktop-icon.h"
#include <stdio.h>
#include <string.h>
static void rect(void *ctx,int x,int y,int w,int h,Color c) {
 SDL_Renderer *r=ctx; SDL_Rect b={x,y,w,h};
 SDL_SetRenderDrawColor(r,c.r,c.g,c.b,255); SDL_RenderFillRect(r,&b);
}
static bool set_icon(SDL_Window *window) {
 SDL_Surface *icon=SDL_CreateRGBSurfaceWithFormat(0,48,48,32,SDL_PIXELFORMAT_ARGB8888);
 if(!icon) return false;
 for(int y=0;y<48;y++) for(int x=0;x<48;x++) {
  unsigned char value=(desktop_icon_bits[y*6+x/8] & (128u>>(x%8)))?255:0;
  Uint32 *row=(Uint32*)((unsigned char*)icon->pixels+y*icon->pitch);
  row[x]=SDL_MapRGBA(icon->format,value,value,value,255);
 }
 SDL_SetWindowIcon(window,icon);SDL_FreeSurface(icon);return true;
}
static const char *input_name(void *context,int device,int code) {
 (void)context;return device==INPUT_KEYBOARD && code>=0 && code<SDL_NUM_SCANCODES?SDL_GetScancodeName((SDL_Scancode)code):NULL;
}
static void draw_app(SDL_Renderer *r,App *a) {
 int w,h;SDL_GetRendererOutputSize(r,&w,&h);SDL_RenderSetViewport(r,NULL);
 Color bg=a->settings.colors[COLOR_BACKGROUND];
 SDL_SetRenderDrawColor(r,bg.r,bg.g,bg.b,255);SDL_RenderClear(r);
 bool game=a->screen==PLAY || a->screen==PAUSED || a->screen==RESULT;
 if(game && a->settings.integer_scale && w>=400 && h>=240) {
  int scale=w/400;if(h/240<scale) scale=h/240;
  SDL_Rect viewport={(w-400*scale)/2,(h-240*scale)/2,400*scale,240*scale};
  SDL_RenderSetViewport(r,&viewport);w=viewport.w;h=viewport.h;
 }
 app_draw(a,(Canvas){r,rect,w,h});
}
static bool capture(SDL_Renderer *r,const char *path) {
 int w,h;SDL_GetRendererOutputSize(r,&w,&h);SDL_RenderSetViewport(r,NULL);
 SDL_Surface *shot=SDL_CreateRGBSurfaceWithFormat(0,w,h,32,SDL_PIXELFORMAT_ARGB8888);
 bool ok=shot && SDL_RenderReadPixels(r,NULL,SDL_PIXELFORMAT_ARGB8888,shot->pixels,shot->pitch)==0 && SDL_SaveBMP(shot,path)==0;
 SDL_FreeSurface(shot);return ok;
}
int main(int argc,char **argv) {
 bool smoke=argc>1 && strcmp(argv[1],"--smoke")==0;
 SDL_SetMainReady();
 if(SDL_Init(SDL_INIT_VIDEO|SDL_INIT_GAMECONTROLLER|SDL_INIT_TIMER)!=0) {fprintf(stderr,"SDL: %s\n",SDL_GetError());return 1;}
 SDL_Window *w=SDL_CreateWindow("Aposnake",SDL_WINDOWPOS_CENTERED,SDL_WINDOWPOS_CENTERED,smoke?400:1000,smoke?240:600,SDL_WINDOW_RESIZABLE|SDL_WINDOW_ALLOW_HIGHDPI|(smoke?SDL_WINDOW_HIDDEN:0));
 SDL_Renderer *r=w?SDL_CreateRenderer(w,-1,SDL_RENDERER_ACCELERATED|SDL_RENDERER_PRESENTVSYNC):NULL;
 if(w && !r) r=SDL_CreateRenderer(w,-1,SDL_RENDERER_SOFTWARE);
 if(!r) {fprintf(stderr,"Renderer: %s\n",SDL_GetError());SDL_DestroyWindow(w);SDL_Quit();return 1;}
 if(!set_icon(w)) {fprintf(stderr,"Window icon: %s\n",SDL_GetError());SDL_DestroyRenderer(r);SDL_DestroyWindow(w);SDL_Quit();return 1;}
 SDL_SetWindowMinimumSize(w,160,120);
 char *dir=SDL_GetPrefPath("SnakeProject","Snake"); char path[1024];
 if(!dir || snprintf(path,sizeof(path),"%ssettings.cfg",dir)>=(int)sizeof(path)) {fprintf(stderr,"Cannot locate save folder: %s\n",SDL_GetError());return 1;} SDL_free(dir);
 App a;app_init(&a,smoke?"build/no-smoke-config.cfg":path);a.desktop=true;a.input_name=input_name; bool running=true; Uint32 last=SDL_GetTicks(); int frames=0;
 int fullscreen=-1;unsigned fps_ms=0,fps_frames=0;
 SDL_GameController *controller=NULL;
 for(int i=0;i<SDL_NumJoysticks();i++) if(SDL_IsGameController(i)) {controller=SDL_GameControllerOpen(i);break;}
 if(smoke) {
  visual_preset(&a.settings,PRESET_COUNT-1);a.settings.background=0;
  for(int i=0;i<30;i++) app_tick(&a,100);
  draw_app(r,&a);if(!capture(r,"build/menu.bmp")) return 1;
  app_input(&a,ACT_RIGHT);app_input(&a,ACT_ACCEPT);
  draw_app(r,&a);if(!capture(r,"build/settings.bmp")) return 1;
  const char *shots[]={"build/gameplay-settings.bmp","build/graphics.bmp","build/colors.bmp","build/video.bmp"};
  for(int category=0;category<4;category++) {
   a.selected=category;app_input(&a,ACT_ACCEPT);draw_app(r,&a);
   if(!capture(r,shots[category])) return 1;
   if(category==1) {
    a.appearance_preview=true;draw_app(r,&a);
    if(!capture(r,"build/appearance-preview.bmp")) return 1;
    a.appearance_preview=false;
   }
   if(category==2) {a.selected=PALETTE_SNAKE+1;app_input(&a,ACT_ACCEPT);app_digit(&a,8);app_digit(&a,0);draw_app(r,&a);if(!capture(r,"build/rgb.bmp")) return 1;app_input(&a,ACT_BACK);}
   app_input(&a,ACT_BACK);
  }
  /* Use real save/view/preset actions to build a sparse-slot UI fixture. */
  a.screen=COLORS;a.selected=5;app_input(&a,ACT_ACCEPT);app_input(&a,ACT_ACCEPT);
  draw_app(r,&a);if(!capture(r,"build/palette-save.bmp")) return 1;
  app_input(&a,ACT_BACK);a.selected=0;app_input(&a,ACT_RIGHT);
  a.selected=5;app_input(&a,ACT_ACCEPT);a.selected=4;app_input(&a,ACT_ACCEPT);
  app_input(&a,ACT_BACK);a.selected=0;app_reset_colors(&a);app_input(&a,ACT_LEFT);app_input(&a,ACT_LEFT);
  a.selected=6;app_input(&a,ACT_ACCEPT);draw_app(r,&a);if(!capture(r,"build/palette-view.bmp")) return 1;
  app_input(&a,ACT_BACK);draw_app(r,&a);if(!capture(r,"build/colors-profiles.bmp")) return 1;
  a.screen=VIDEO;a.selected=3;a.settings.show_fps=1;a.fps=60;a.settings.ui_scale=100;
  const char *fps_shots[]={"build/fps-top-left.bmp","build/fps-top-right.bmp","build/fps-bottom-left.bmp","build/fps-bottom-right.bmp"};
  for(int corner=0;corner<4;corner++) {a.settings.fps_position=corner;draw_app(r,&a);if(!capture(r,fps_shots[corner])) return 1;}
  a.screen=MENU;a.selected=0;a.settings.fps_position=FPS_TOP_RIGHT;
  for(int scale=50;scale<=150;scale+=50) {
   char shot[64];snprintf(shot,sizeof(shot),"build/fps-scale-%d.bmp",scale);a.settings.ui_scale=scale;
   draw_app(r,&a);if(!capture(r,shot)) return 1;
  }
  /* Native-resolution visual checks for small screens; preview only, no ports. */
  a.screen=GRAPHICS;a.selected=2;a.settings.grid=1;a.settings.ui_scale=100;a.settings.show_fps=1;a.fps=60;
  const int small_views[][2]={{400,240},{240,160},{256,192}};
  for(int viewport=0;viewport<3;viewport++) {
   int width=small_views[viewport][0],height=small_views[viewport][1];SDL_SetWindowSize(w,width,height);SDL_PumpEvents();
   draw_app(r,&a);for(int step=0;step<12;step++) app_tick(&a,100);
   for(int dots=0;dots<=1;dots++) {
    char path[80];a.settings.background=dots?2:0;draw_app(r,&a);
    snprintf(path,sizeof(path),"build/background-%s-%dx%d.bmp",dots?"dots":"plain",width,height);
    if(!capture(r,path)) return 1;
   }
  }
  SDL_SetWindowSize(w,400,240);SDL_PumpEvents();
  a.settings.show_fps=0;
  a.screen=VIDEO;a.selected=4;a.settings.ui_scale=50;
  draw_app(r,&a);if(!capture(r,"build/video-50.bmp")) return 1;
  a.screen=CUSTOM_SETUP;a.selected=4;a.settings.ui_scale=150;
  draw_app(r,&a);if(!capture(r,"build/custom-large.bmp")) return 1;
  /* Exercise the actual SDL viewport changes as well as the layout-only tests. */
  a.screen=GRAPHICS;a.selected=1;a.settings.ui_scale=150;SDL_SetWindowSize(w,240,400);SDL_PumpEvents();
  draw_app(r,&a);for(int i=0;i<15;i++) app_tick(&a,100);
  draw_app(r,&a);if(!capture(r,"build/portrait.bmp")) return 1;
  SDL_SetWindowSize(w,400,240);SDL_PumpEvents();a.settings.ui_scale=100;a.screen=SETTINGS;a.selected=3;
  app_input(&a,ACT_BACK);app_input(&a,ACT_LEFT);app_input(&a,ACT_DOWN);app_input(&a,ACT_ACCEPT);
  draw_app(r,&a);if(!capture(r,"build/stats.bmp")) return 1;
  app_input(&a,ACT_BACK);app_input(&a,ACT_ACCEPT);
  draw_app(r,&a);if(!capture(r,"build/modes.bmp")) return 1;
  app_input(&a,ACT_DOWN);app_input(&a,ACT_ACCEPT);
  draw_app(r,&a);if(!capture(r,"build/custom-setup.bmp")) return 1;
  app_input(&a,ACT_BACK); /* Cancel returns to Custom, without starting. */
  app_input(&a,ACT_UP);app_input(&a,ACT_ACCEPT);
 }
 while(running) {
  SDL_Event e;
  while(SDL_PollEvent(&e)) {
   if(e.type==SDL_QUIT) running=false;
   if(e.type==SDL_KEYDOWN && a.screen==RGB && !a.capturing && !e.key.repeat && controls_lookup(&a,INPUT_KEYBOARD,e.key.keysym.scancode)<0) {
    SDL_Keycode code=e.key.keysym.sym;
    if(code>=SDLK_0 && code<=SDLK_9) app_digit(&a,(int)(code-SDLK_0));
    else if(code==SDLK_KP_0) app_digit(&a,0);
    else if(code>=SDLK_KP_1 && code<=SDLK_KP_9) app_digit(&a,(int)(code-SDLK_KP_1)+1);
   }
   if(e.type==SDL_CONTROLLERDEVICEADDED && !controller) controller=SDL_GameControllerOpen(e.cdevice.which);
   if(e.type==SDL_CONTROLLERDEVICEREMOVED && controller && !SDL_GameControllerGetAttached(controller)) {SDL_GameControllerClose(controller);controller=NULL;}
   if(e.type==SDL_WINDOWEVENT && e.window.event==SDL_WINDOWEVENT_FOCUS_LOST && a.screen==PLAY) app_input(&a,ACT_PAUSE);
  }
  bool keyboard[INPUT_CODES]={0},pad_state[INPUT_CODES]={0};int count;
  const Uint8 *keys=SDL_GetKeyboardState(&count);for(int code=0;code<count && code<512;code++) keyboard[code]=keys[code]!=0;
  Uint32 mouse=SDL_GetMouseState(NULL,NULL);for(int button=0;button<32;button++) keyboard[512+button]=(mouse&(1u<<button))!=0;
  if(controller) {
   for(int button=0;button<SDL_CONTROLLER_BUTTON_MAX && button<32;button++) pad_state[button]=SDL_GameControllerGetButton(controller,(SDL_GameControllerButton)button)!=0;
   for(int axis=0;axis<SDL_CONTROLLER_AXIS_MAX;axis++) {int value=SDL_GameControllerGetAxis(controller,(SDL_GameControllerAxis)axis);if(value<-16000) pad_state[32+axis*2]=true;if(value>16000) pad_state[33+axis*2]=true;}
  }
  controls_set_state(&a,INPUT_KEYBOARD,keyboard,INPUT_CODES);controls_set_state(&a,INPUT_CONTROLLER,pad_state,INPUT_CODES);
  Uint32 now=SDL_GetTicks();controls_update(&a,now-last);if(a.quit_requested) running=false;
  if(fullscreen!=a.settings.fullscreen) {
   if(SDL_SetWindowFullscreen(w,a.settings.fullscreen?SDL_WINDOW_FULLSCREEN_DESKTOP:0)!=0) {
    fprintf(stderr,"Fullscreen failed: %s\n",SDL_GetError());a.settings.fullscreen=fullscreen>0;a.dirty=true;
   }
   fullscreen=a.settings.fullscreen;
  }
  fps_ms+=now-last;fps_frames++;
  if(fps_ms>=500) {a.fps=(int)(fps_frames*1000/fps_ms);fps_ms=fps_frames=0;}
  app_tick(&a,smoke?100:now-last);last=now;
  draw_app(r,&a);SDL_RenderPresent(r);
  if(a.dirty && !smoke && !app_save(&a,path)) {fprintf(stderr,"Could not save settings to %s\n",path);a.dirty=false;}
  if(smoke && ++frames==8) running=false;
  SDL_Delay(1);
 }
 if(smoke) {
  draw_app(r,&a);
  if(a.screen!=PLAY || a.snake.body[0].x<=a.snake.rules.width/2 || !capture(r,"build/game.bmp")) {
   fprintf(stderr,"Desktop gameplay smoke failed\n");return 1;
  }
  a.settings.show_fps=1;a.settings.ui_scale=100;
  for(int corner=0;corner<4;corner++) {char shot[64];snprintf(shot,sizeof(shot),"build/game-fps-%d.bmp",corner);a.settings.fps_position=corner;draw_app(r,&a);if(!capture(r,shot)) return 1;}
  a.settings.show_fps=0;a.settings.background=1;app_input(&a,ACT_PAUSE);
  draw_app(r,&a);if(!capture(r,"build/pause-checker.bmp")) return 1;
  app_input(&a,ACT_ACCEPT); /* Resume through the normal pause menu. */
  a.screen=SETTINGS;a.selected=4;app_input(&a,ACT_ACCEPT);draw_app(r,&a);if(!capture(r,"build/controls-keyboard.bmp")) return 1;
  a.selected=0;app_input(&a,ACT_RIGHT);draw_app(r,&a);if(!capture(r,"build/controls-controller.bmp")) return 1;
  app_input(&a,ACT_LEFT);a.selected=2+CONTROL_PAUSE;app_input(&a,ACT_ACCEPT);
  draw_app(r,&a);if(!capture(r,"build/controls-capture.bmp")) return 1;
  bool fixture[INPUT_CODES]={0};fixture[59]=true;controls_set_state(&a,INPUT_KEYBOARD,fixture,INPUT_CODES);controls_update(&a,16);
  controls_set_state(&a,INPUT_KEYBOARD,NULL,0);controls_update(&a,16);
  if(a.capturing || a.settings.bindings[INPUT_KEYBOARD][CONTROL_PAUSE][0]!=59) return 1;
  draw_app(r,&a);if(!capture(r,"build/controls-remapped.bmp")) return 1;
  a.desktop=false;a.selected=2+CONTROL_PAUSE;app_input(&a,ACT_ACCEPT);
  memset(fixture,0,sizeof(fixture));fixture[14]=true;controls_set_state(&a,INPUT_3DS,fixture,INPUT_CODES);controls_update(&a,16);
  controls_set_state(&a,INPUT_3DS,NULL,0);controls_update(&a,16);
  draw_app(r,&a);if(!capture(r,"build/controls-3ds.bmp")) return 1;
  a.desktop=true;a.screen=MENU;a.selected=3;app_input(&a,ACT_ACCEPT);if(!a.quit_requested) return 1;
  printf("Desktop smoke: rendered %d frames, snake moved to %d,%d\n",frames,a.snake.body[0].x,a.snake.body[0].y);
 }
 if(a.dirty && !smoke && !app_save(&a,path)) fprintf(stderr,"Could not save settings on exit\n");
 SDL_GameControllerClose(controller);SDL_DestroyRenderer(r);SDL_DestroyWindow(w);SDL_Quit();return 0;
}
