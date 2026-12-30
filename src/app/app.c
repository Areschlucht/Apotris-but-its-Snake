#include "app.h"
#include "ui.h"
#include "visuals.h"
#include "controls.h"
#include <stdio.h>
#include <string.h>
#ifdef GEKKO
#include <errno.h>
#include <sys/stat.h>
/* libfat rename refuses an existing destination. Keep a recoverable backup. */
static int replace_save(const char *temp,const char *path) {
 char backup[1024];struct stat st;
 if(snprintf(backup,sizeof(backup),"%s.bak",path)>=(int)sizeof(backup)) return -1;
 bool exists=stat(path,&st)==0;
 if(!exists && errno!=ENOENT) return -1;
 if(exists) {
  if(remove(backup)!=0 && errno!=ENOENT) return -1;
  if(rename(path,backup)!=0) return -1;
 }
 if(rename(temp,path)!=0) {if(exists) rename(backup,path);return -1;}
 remove(backup);return 0;
}
#endif
#ifdef _WIN32
#include <windows.h>
#endif
#define LIMIT 1000000000
static int add(int a,int b) { return a>LIMIT-b?LIMIT:a+b; }
static void begin(App *a) {
 Rules r=a->settings.rules; a->mode=a->settings.mode;
 if(a->mode!=CUSTOM) {
  r.width=24;r.height=20;r.speed=7;r.wrap=a->mode==ZEN;
  r.accelerate=false;r.harmless=a->mode==ZEN;
 }
 snake_init(&a->snake,r,++a->seed);a->screen=PLAY;a->selected=0;
 a->elapsed=a->run_ms=a->combo_ms=0;a->points=a->combo=0;a->boosting=false;
 a->settings.runs=add(a->settings.runs,1);a->dirty=true;
}
void app_init(App *a,const char *path) {
 memset(a,0,sizeof(*a));a->last_saved_slot=-1;a->palette_overwrite=-1;a->menu_confirm_device=-1;a->console_device=INPUT_3DS;
 a->settings=(Settings){.rules={20,20,7,false,false,false},.grid=1,.mode=MARATHON,.boost=1,.combos=1,.background=1,.integer_scale=1,.ui_style=UI_REDESIGNED,.fps_position=FPS_TOP_RIGHT,.active_palette_slot=-1};
 for(int device=0;device<INPUT_DEVICES;device++) controls_defaults(&a->settings,device);
 a->settings.ui_scale=100;visual_preset(&a->settings,0);
 a->preview.random=12345;ui_preview_tick(a,0);
 a->seed=0x91a312;FILE *f=fopen(path,"r");
#ifdef GEKKO
 if(!f) {char backup[1024];if(snprintf(backup,sizeof(backup),"%s.bak",path)<(int)sizeof(backup)) f=fopen(backup,"r");}
#endif
 if(!f) return;
 Settings s=a->settings;int wrap,accel;
 int n=fscanf(f,"SNAKE1 %d %d %d %d %d %d %d %d %d",&s.rules.width,&s.rules.height,&s.rules.speed,&wrap,&accel,&s.theme,&s.grid,&s.style,&s.best);
 if(n!=9 || s.rules.width<6 || s.rules.width>30 || s.rules.height<6 || s.rules.height>30 || s.rules.speed<1 || s.rules.speed>20 || wrap<0 || wrap>1 || accel<0 || accel>1 || s.theme<0 || s.theme>=PRESET_COUNT || s.grid<0 || s.grid>1 || s.style<0 || s.style>2 || s.best<0 || s.best>LIMIT) {fclose(f);return;}
 s.rules.wrap=wrap;s.rules.accelerate=accel;visual_preset(&s,s.theme);a->settings=s;
 int v[15];
 n=fscanf(f," SNAKE2 %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d",&v[0],&v[1],&v[2],&v[3],&v[4],&v[5],&v[6],&v[7],&v[8],&v[9],&v[10],&v[11],&v[12],&v[13],&v[14]);
 const int max[]={3,1,1,2,5,1,1,1,LIMIT,LIMIT,LIMIT,LIMIT,LIMIT,LIMIT,LIMIT};
 if(n!=15) {fclose(f);return;}
 for(int i=0;i<15;i++) if(v[i]<0 || v[i]>max[i]) {fclose(f);return;}
 s.mode=v[0];s.boost=v[1];s.combos=v[2];s.background=v[3];s.frame=v[4];
 s.fullscreen=v[5];s.integer_scale=v[6];s.show_fps=v[7];
 for(int i=0;i<MODE_COUNT;i++) s.high_points[i]=v[8+i];
 s.runs=v[12];s.total_food=v[13];s.sprint_ms=v[14];
 a->settings=s;
 int scale,custom;Color colors[COLOR_COUNT];
 bool valid=fscanf(f," SNAKE3 %d %d",&scale,&custom)==2 && scale>=50 && scale<=150 && scale%25==0 && custom>=0 && custom<=1;
 for(int i=0;valid && i<COLOR_COUNT;i++) {
  int r,g,b;
  valid=fscanf(f," %d %d %d",&r,&g,&b)==3 && r>=0 && r<=255 && g>=0 && g<=255 && b>=0 && b<=255;
  if(valid) colors[i]=(Color){r,g,b};
 }
 if(valid) {
  a->settings.ui_scale=scale;a->settings.custom_colors=custom;
  const int source[]={COLOR_BACKGROUND,COLOR_BODY,COLOR_FOOD,COLOR_TEXT};
  for(int i=0;i<PALETTE_COUNT;i++) a->settings.palette[i]=colors[source[i]];
  visual_apply_palette(&a->settings);
  char tag[16];Color exact[PALETTE_COUNT];
  bool next=fscanf(f," %15s",tag)==1 && strcmp(tag,"SNAKE4")==0;
  for(int i=0;next && i<PALETTE_COUNT;i++) {
   int r,g,b;next=fscanf(f," %d %d %d",&r,&g,&b)==3 && r>=0 && r<=255 && g>=0 && g<=255 && b>=0 && b<=255;
   if(next) exact[i]=(Color){r,g,b};
  }
  if(next) {for(int i=0;i<PALETTE_COUNT;i++) a->settings.palette[i]=exact[i];visual_apply_palette(&a->settings);}
  int fps,active;PaletteSlot slots[PALETTE_SLOTS]={0};
  bool profile=next && fscanf(f," %15s %d %d",tag,&fps,&active)==3 && strcmp(tag,"SNAKE5")==0 && fps>=0 && fps<=3 && active>=-1 && active<PALETTE_SLOTS;
  for(int i=0;profile && i<PALETTE_SLOTS;i++) {
   int occupied;profile=fscanf(f," %d",&occupied)==1 && occupied>=0 && occupied<=1;
   if(profile) slots[i].occupied=occupied;
   for(int j=0;profile && j<PALETTE_COUNT;j++) {
    int r,g,b;profile=fscanf(f," %d %d %d",&r,&g,&b)==3 && r>=0 && r<=255 && g>=0 && g<=255 && b>=0 && b<=255;
    if(profile) slots[i].colors[j]=(Color){r,g,b};
   }
  }
  if(profile) {
   a->settings.fps_position=fps;memcpy(a->settings.slots,slots,sizeof(slots));
   if(active>=0 && slots[active].occupied && memcmp(slots[active].colors,a->settings.palette,sizeof(a->settings.palette))==0) a->settings.active_palette_slot=active;
   int bindings[INPUT_DEVICES][CONTROL_COUNT][BINDING_SLOTS];
   bool mapped=fscanf(f," %15s",tag)==1 && strcmp(tag,"SNAKE6")==0;
   for(int device=0;mapped && device<3;device++) for(int control=0;mapped && control<CONTROL_COUNT;control++) for(int slot=0;mapped && slot<BINDING_SLOTS;slot++) mapped=fscanf(f," %d",&bindings[device][control][slot])==1;
   if(mapped) for(int device=0;device<3;device++) if(controls_valid((const int (*)[BINDING_SLOTS])bindings[device],device)) memcpy(a->settings.bindings[device],bindings[device],sizeof(bindings[device]));
   int wii[CONTROL_COUNT][BINDING_SLOTS];
   bool extra=mapped && fscanf(f," %15s",tag)==1 && strcmp(tag,"SNAKE7")==0;
   for(int c=0;extra && c<CONTROL_COUNT;c++) for(int b=0;extra && b<BINDING_SLOTS;b++) extra=fscanf(f," %d",&wii[c][b])==1;
   if(extra && controls_valid((const int (*)[BINDING_SLOTS])wii,INPUT_WII)) memcpy(a->settings.bindings[INPUT_WII],wii,sizeof(wii));
   int overlap;
   if(extra && fscanf(f," %15s %d",tag,&overlap)==2 && strcmp(tag,"SNAKE8")==0) {
    if(overlap==0 || overlap==1) a->settings.rules.harmless=overlap;
    int style;
    if(fscanf(f," %15s %d",tag,&style)==2 && strcmp(tag,"SNAKE9")==0 && style>=0 && style<UI_STYLE_COUNT)
     a->settings.ui_style=style;
   }
  }
 }
 fclose(f);
}
bool app_save(App *a,const char *path) {
 char temp[1024];if(snprintf(temp,sizeof(temp),"%s.tmp",path)>=(int)sizeof(temp)) return false;
 FILE *f=fopen(temp,"w");if(!f) return false;Settings s=a->settings;
 bool ok=fprintf(f,"SNAKE1 %d %d %d %d %d %d %d %d %d\nSNAKE2 %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d\n",s.rules.width,s.rules.height,s.rules.speed,s.rules.wrap,s.rules.accelerate,s.theme,s.grid,s.style,s.best,s.mode,s.boost,s.combos,s.background,s.frame,s.fullscreen,s.integer_scale,s.show_fps,s.high_points[0],s.high_points[1],s.high_points[2],s.high_points[3],s.runs,s.total_food,s.sprint_ms)>0;
 if(fprintf(f,"SNAKE3 %d %d",s.ui_scale,s.custom_colors)<0) ok=false;
 for(int i=0;i<COLOR_COUNT;i++) if(fprintf(f," %d %d %d",s.colors[i].r,s.colors[i].g,s.colors[i].b)<0) ok=false;
 if(fprintf(f,"\nSNAKE4")<0) ok=false;
 for(int i=0;i<PALETTE_COUNT;i++) if(fprintf(f," %d %d %d",s.palette[i].r,s.palette[i].g,s.palette[i].b)<0) ok=false;
 if(fprintf(f,"\nSNAKE5 %d %d",s.fps_position,s.active_palette_slot)<0) ok=false;
 for(int i=0;i<PALETTE_SLOTS;i++) {
  if(fprintf(f," %d",s.slots[i].occupied)<0) ok=false;
  for(int j=0;j<PALETTE_COUNT;j++) if(fprintf(f," %d %d %d",s.slots[i].colors[j].r,s.slots[i].colors[j].g,s.slots[i].colors[j].b)<0) ok=false;
 }
 if(fprintf(f,"\nSNAKE6")<0) ok=false;
 for(int device=0;device<3;device++) for(int control=0;control<CONTROL_COUNT;control++) for(int slot=0;slot<BINDING_SLOTS;slot++) if(fprintf(f," %d",s.bindings[device][control][slot])<0) ok=false;
 if(fprintf(f,"\nSNAKE7")<0) ok=false;
 for(int c=0;c<CONTROL_COUNT;c++) for(int b=0;b<BINDING_SLOTS;b++) if(fprintf(f," %d",s.bindings[INPUT_WII][c][b])<0) ok=false;
 if(fprintf(f,"\nSNAKE8 %d\nSNAKE9 %d",s.rules.harmless,s.ui_style)<0) ok=false;
 if(fputc('\n',f)==EOF) ok=false;
 if(fclose(f)!=0) ok=false;
#ifdef _WIN32
 int replaced=ok?!MoveFileExA(temp,path,MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH):1;
#elif defined(GEKKO)
 int replaced=ok?replace_save(temp,path):1;
#else
 int replaced=ok?rename(temp,path):1;
#endif
 if(ok && replaced==0) {a->dirty=false;return true;}remove(temp);return false;
}
static int count(const App *a) {
 if(a->screen==MENU) return 4;
 if(a->screen==PAUSED) return 4;
 if(a->screen==MODES) return 5;
 MenuPage page;ui_page(a,&page);return page.count;
}
void app_reset_colors(App *a) {visual_preset(&a->settings,0);a->dirty=true;}
static void palette_edited(Settings *s) {
 s->custom_colors=1;visual_apply_palette(s);
 int slot=s->active_palette_slot;
 if(slot>=0 && memcmp(s->palette,s->slots[slot].colors,sizeof(s->palette))!=0) s->active_palette_slot=-1;
}
static void apply_palette_slot(Settings *s,int slot) {
 memcpy(s->palette,s->slots[slot].colors,sizeof(s->palette));
 visual_apply_palette(s);s->custom_colors=1;s->active_palette_slot=slot;
}
static void cycle_palette(Settings *s,int delta) {
 int choices[PRESET_COUNT+PALETTE_SLOTS],count=PRESET_COUNT,current=0;
 for(int i=0;i<PRESET_COUNT;i++) choices[i]=i;
 for(int i=0;i<PALETTE_SLOTS;i++) if(s->slots[i].occupied) choices[count++]=PRESET_COUNT+i;
 int selected=s->active_palette_slot>=0?PRESET_COUNT+s->active_palette_slot:s->theme;
 for(int i=0;i<count;i++) if(choices[i]==selected) current=i;
 int next=choices[(current+delta+count)%count];
 if(next<PRESET_COUNT) visual_preset(s,next);
 else apply_palette_slot(s,next-PRESET_COUNT);
}
bool app_can_preview(const App *a) {
 return a->settings.ui_style==UI_REDESIGNED && (a->screen==GRAPHICS || a->screen==COLORS ||
        a->screen==RGB || a->screen==PALETTE_SAVE || a->screen==PALETTE_VIEW);
}
void app_color_adjust(App *a,int delta) {
 if(a->appearance_preview || a->screen!=RGB || a->selected>2) return;
 a->digit_count=a->digit_value=0;
 Color *color=&a->settings.palette[a->color_role];
 unsigned char *channels[]={&color->r,&color->g,&color->b};
 int v=*channels[a->selected]+delta;if(v<0) v=0;if(v>255) v=255;
 *channels[a->selected]=(unsigned char)v;palette_edited(&a->settings);a->dirty=true;
}
void app_digit(App *a,int digit) {
 if(a->appearance_preview || a->screen!=RGB || a->selected>2 || digit<0 || digit>9) return;
 if(a->digit_count==3) {a->digit_count=0;a->digit_value=0;}
 int value=a->digit_value*10+digit;
 if(value>255) value=255;
 a->digit_value=value;a->digit_count++;
 Color *c=&a->settings.palette[a->color_role];
 unsigned char *channels[]={&c->r,&c->g,&c->b};*channels[a->selected]=(unsigned char)value;
 palette_edited(&a->settings);a->dirty=true;
}
static void change(App *a,int delta) {
 MenuPage page;ui_page(a,&page);if(a->selected>=page.count) return;
 int key=page.items[a->selected].key;Settings *s=&a->settings;int *v=NULL,low=0,high=1,step=1;
 switch(key) {
 case OPT_SPEED:v=&s->rules.speed;low=1;high=20;break;
 case OPT_WIDTH:v=&s->rules.width;low=6;high=30;break;
 case OPT_HEIGHT:v=&s->rules.height;low=6;high=30;break;
 case OPT_WRAP:s->rules.wrap=!s->rules.wrap;break;
 case OPT_SELF_OVERLAP:s->rules.harmless=!s->rules.harmless;break;
 case OPT_ACCEL:s->rules.accelerate=!s->rules.accelerate;break;
 case OPT_BOOST:v=&s->boost;break;case OPT_COMBOS:v=&s->combos;break;
 case OPT_GRID:v=&s->grid;break;case OPT_STYLE:v=&s->style;high=2;break;
 case OPT_BACKGROUND:v=&s->background;high=2;break;
 case OPT_FULLSCREEN:v=&s->fullscreen;break;case OPT_INTEGER:v=&s->integer_scale;break;
 case OPT_FPS:v=&s->show_fps;break;case OPT_UI_STYLE:v=&s->ui_style;high=UI_STYLE_COUNT-1;break;case OPT_FPS_POSITION:v=&s->fps_position;high=3;break;case OPT_UI_SCALE:v=&s->ui_scale;low=50;high=150;step=25;break;
 case OPT_PRESET:cycle_palette(s,delta);break;
 case OPT_RED:case OPT_GREEN:case OPT_BLUE:app_color_adjust(a,delta);break;
 default:return;
 }
 if(v) {*v+=delta*step;if(*v<low) *v=high;if(*v>high) *v=low;}
 a->dirty=true;
}
void app_boost(App *a,bool held) { a->boosting=held && a->screen==PLAY && a->settings.boost; }
static void back(App *a) {
 switch(a->screen) {
 case GAMEPLAY:a->screen=SETTINGS;a->selected=0;break;
 case CUSTOM_SETUP:a->screen=MODES;a->selected=1;break;
 case GRAPHICS:a->screen=SETTINGS;a->selected=1;break;
 case COLORS:a->screen=SETTINGS;a->selected=2;break;
 case RGB:a->screen=COLORS;a->selected=a->color_role+1;break;
 case PALETTE_SAVE:a->screen=COLORS;a->selected=PALETTE_COUNT+1;break;
 case PALETTE_VIEW:a->screen=COLORS;a->selected=PALETTE_COUNT+2;break;
 case CONTROLS:a->screen=SETTINGS;a->selected=4;break;
 case VIDEO:a->screen=SETTINGS;a->selected=3;break;
 case SETTINGS:a->screen=a->return_to;a->selected=1;break;
 case PAUSED:a->screen=PLAY;a->elapsed=0;break;
 default:a->screen=MENU;a->selected=0;break;
 }
}
void app_input(App *a,Action k) {
 if(a->capturing || a->appearance_preview) return;
 if(a->screen==RGB && k==ACT_ACCEPT && a->digit_count) {a->digit_count=a->digit_value=0;return;}
 a->digit_count=a->digit_value=0;
 if(a->screen==PLAY) {
  if(k<=ACT_LEFT) snake_turn(&a->snake,(Direction)k);
  else if(k==ACT_PAUSE || k==ACT_BACK) {a->screen=PAUSED;a->selected=0;a->boosting=false;}
  else if(k==ACT_RESTART) begin(a);
  return;
 }
 if(k==ACT_BACK || (a->screen==PAUSED && k==ACT_PAUSE)) {back(a);return;}
 if(a->screen==RESULT) {
  if(k==ACT_UP || k==ACT_DOWN) a->selected=1-a->selected;
  if(k==ACT_ACCEPT) {if(a->selected==1) back(a);else begin(a);}
  if(k==ACT_RESTART) begin(a);
  return;
 }
 int n=count(a);if(!n) {if(k==ACT_ACCEPT) back(a);return;}
 if(a->screen==MENU && a->settings.ui_style==UI_REDESIGNED && k<=ACT_LEFT) {
  a->selected^=(k==ACT_UP || k==ACT_DOWN)?2:1;
  return;
 }
 if(k==ACT_UP) a->selected=(a->selected+n-1)%n;
 if(k==ACT_DOWN) a->selected=(a->selected+1)%n;
 if(k==ACT_UP || k==ACT_DOWN) a->palette_overwrite=-1;
 if(a->screen==CONTROLS) {
  MenuPage page;ui_page(a,&page);int key=page.items[a->selected].key;
  if(k==ACT_ACCEPT && key==LINK_BACK) back(a);
  else if(k==ACT_ACCEPT && key==LINK_RESET_CONTROLS) controls_reset(a,controls_bank(a));
  else if(k==ACT_ACCEPT && key>=LINK_BINDING && key<LINK_BINDING+CONTROL_COUNT) {a->binding_action=key-LINK_BINDING;a->capturing=true;a->capture_ms=15000;a->binding_notice=0;}
  else if((k==ACT_ACCEPT || k==ACT_LEFT || k==ACT_RIGHT) && key==OPT_CONTROL_DEVICE && a->desktop) {a->control_device=1-a->control_device;a->binding_notice=0;}
  else if((k==ACT_ACCEPT || k==ACT_LEFT || k==ACT_RIGHT) && key==OPT_BINDING_SLOT) {a->binding_slot=1-a->binding_slot;a->binding_notice=0;}
  return;
 }
 if(a->screen==PALETTE_SAVE || a->screen==PALETTE_VIEW) {
  if(k==ACT_ACCEPT && a->selected==PALETTE_SLOTS) back(a);
  else if(k==ACT_ACCEPT && a->screen==PALETTE_SAVE) {
   int slot=a->selected;
   if(a->settings.ui_style==UI_REDESIGNED && a->settings.slots[slot].occupied && a->palette_overwrite!=slot) {
    a->palette_overwrite=slot;a->last_saved_slot=-1;return;
   }
   memcpy(a->settings.slots[slot].colors,a->settings.palette,sizeof(a->settings.palette));
   a->settings.slots[slot].occupied=true;a->dirty=true;a->last_saved_slot=slot;a->palette_overwrite=-1;
  } else if(k==ACT_ACCEPT && a->settings.ui_style==UI_REDESIGNED && a->settings.slots[a->selected].occupied) {
   apply_palette_slot(&a->settings,a->selected);a->dirty=true;
  }
  return;
 }
 if(a->screen==CUSTOM_SETUP || a->screen==GAMEPLAY || a->screen==GRAPHICS || a->screen==VIDEO || a->screen==RGB || a->screen==COLORS) {
  MenuPage page;ui_page(a,&page);const MenuItem *item=&page.items[a->selected];
  if(k==ACT_ACCEPT && item->kind==ITEM_BACK) back(a);
  else if(k==ACT_ACCEPT && item->key==LINK_START_CUSTOM) {a->settings.mode=CUSTOM;begin(a);}
  else if(k==ACT_ACCEPT && item->key==LINK_SAVE_PALETTE) {a->screen=PALETTE_SAVE;a->selected=0;a->last_saved_slot=-1;a->palette_overwrite=-1;}
  else if(k==ACT_ACCEPT && item->key==LINK_VIEW_PALETTES) {a->screen=PALETTE_VIEW;a->selected=0;}
  else if(k==ACT_ACCEPT && a->screen==COLORS && item->key>=LINK_ROLE && item->key<LINK_ROLE+PALETTE_COUNT) {a->color_role=item->key-LINK_ROLE;a->screen=RGB;a->selected=0;}
  else if(item->kind==ITEM_VALUE && (k==ACT_LEFT || k==ACT_RIGHT || k==ACT_ACCEPT)) change(a,k==ACT_LEFT?-1:1);
  return;
 }
 if(k!=ACT_ACCEPT) return;
 int i=a->selected;
 if(a->screen==STATS && i==n-1) {back(a);return;}
 if(a->screen==MENU || a->screen==PAUSED) {
  bool pause=a->screen==PAUSED;
  if(i==0) {if(pause) back(a);else {a->screen=MODES;a->selected=0;}}
  else if(i==1) {a->return_to=a->screen;a->screen=SETTINGS;a->selected=0;}
  else if(i==2) {if(pause) begin(a);else {a->screen=STATS;a->selected=0;}}
  else if(!pause && i==3) {a->quit_requested=true;a->boosting=false;}
  else back(a);
  if(pause && i==3) {a->screen=MENU;a->selected=0;}
 } else if(a->screen==MODES) {
  if(i==4) back(a);else {
   MenuPage page;ui_page(a,&page);int mode=page.items[i].key;
   if(mode==CUSTOM) {a->screen=CUSTOM_SETUP;a->selected=0;}
   else {a->settings.mode=mode;begin(a);}
  }
 } else if(a->screen==SETTINGS) {
  if(i==n-1) back(a);else {a->screen=(Screen[]){GAMEPLAY,GRAPHICS,COLORS,VIDEO,CONTROLS}[i];a->selected=0;}
 }
}
static int interval(const App *a) {
 int ms=snake_interval(&a->snake);return a->boosting?ms/2:ms;
}
void app_tick(App *a,unsigned ms) {
 controls_tick(a,ms);
 a->seed+=ms;if(a->screen!=PLAY) {if(!a->appearance_preview) ui_preview_tick(a,ms);return;}if(ms>250) ms=250;
 a->run_ms=(unsigned)add((int)a->run_ms,(int)ms);
 a->elapsed+=ms;
 while(a->elapsed>=(unsigned)interval(a) && a->screen==PLAY) {
  unsigned step=(unsigned)interval(a);a->elapsed-=step;
  a->combo_ms=a->combo_ms>step?a->combo_ms-step:0;
  if(!a->combo_ms) a->combo=0;
  if(snake_step(&a->snake)) {
   a->combo=a->settings.combos?a->combo+1:1;if(a->combo>99) a->combo=99;
   a->combo_ms=a->settings.combos?3300:0;
   int level=a->mode==MARATHON?1+(a->snake.score-1)/10:1;
   a->points=add(a->points,100*level*a->combo);
   a->settings.total_food=add(a->settings.total_food,1);
   if(a->mode==MARATHON) a->snake.rules.speed=7+a->snake.score/10;
   if((a->mode==MARATHON && a->snake.score>=150) || (a->mode==SPRINT && a->snake.score>=40)) a->snake.state=WON;
   if(a->snake.score>a->settings.best) a->settings.best=a->snake.score;
   if(a->points>a->settings.high_points[a->mode]) a->settings.high_points[a->mode]=a->points;
   a->dirty=true;
  }
  if(a->snake.state!=RUNNING) {
   a->screen=RESULT;a->selected=0;a->boosting=false;
   if(a->mode==SPRINT && a->snake.state==WON && (!a->settings.sprint_ms || a->run_ms<(unsigned)a->settings.sprint_ms)) a->settings.sprint_ms=(int)a->run_ms;
   a->dirty=true;
  }
 }
}

void app_draw(App *a,Canvas c) {
 if(a->screen!=PLAY && a->screen!=PAUSED && a->screen!=RESULT) ui_preview_resize(a,c.width>0?c.width:400,c.height>0?c.height:240);
 ui_draw(a,c);
}
