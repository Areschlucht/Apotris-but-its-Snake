#include "app.h"
#include "ui.h"
#include "visuals.h"
#include "controls.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static Rules rules={6,6,7,false,false,false};
static void core(void) {
 Snake s;assert(snake_init(&s,rules,1));assert(s.length==3);
 assert(!snake_turn(&s,LEFT));assert(snake_turn(&s,UP));assert(snake_turn(&s,LEFT));assert(!snake_turn(&s,DOWN));
 snake_step(&s);assert(s.direction==UP);snake_step(&s);assert(s.direction==LEFT);
 snake_init(&s,rules,1);s.food=(Cell){4,3};assert(snake_step(&s));assert(s.score==1 && s.length==4);
 assert(s.food.x>=0 && s.food.x<6);for(int i=0;i<s.length;i++) assert(s.food.x!=s.body[i].x || s.food.y!=s.body[i].y);
 snake_init(&s,rules,1);s.body[0]=(Cell){5,0};snake_step(&s);assert(s.state==DEAD);
 Rules wrap=rules;wrap.wrap=true;snake_init(&s,wrap,1);s.body[0]=(Cell){5,0};s.food=(Cell){2,2};snake_step(&s);assert(s.state==RUNNING && s.body[0].x==0);
 /* Entering the vacating tail is legal. */
 snake_init(&s,rules,1);s.length=4;s.body[0]=(Cell){2,2};s.body[1]=(Cell){2,3};s.body[2]=(Cell){1,3};s.body[3]=(Cell){1,2};s.direction=LEFT;s.food=(Cell){5,5};snake_step(&s);assert(s.state==RUNNING);
 /* Entering another body segment is fatal. */
 snake_init(&s,rules,1);s.direction=LEFT;snake_step(&s);assert(s.state==DEAD);
 /* Fill a board with the final food. */
 snake_init(&s,rules,1);s.length=35;int n=0;s.body[n++]=(Cell){4,5};
 for(int y=0;y<6;y++) for(int x=0;x<6;x++) if(!(x==5 && y==5) && !(x==4 && y==5)) s.body[n++]=(Cell){x,y};
 s.direction=RIGHT;s.food=(Cell){5,5};assert(snake_step(&s));assert(s.state==WON && s.length==36);
 snake_init(&s,rules,1);s.rules.accelerate=true;s.score=900;assert(snake_interval(&s)==40);
 Rules invalid=rules;invalid.width=31;assert(!snake_init(&s,invalid,1));
 puts("Core: turns, buffering, growth, food, walls, wrap, tail, self collision, win, speed, validation passed");
}
static void simulation(void) {
 for(unsigned seed=1;seed<=100;seed++) {
  Snake a,b; Rules r={6+(int)(seed%25),6+(int)((seed*3)%25),20,seed%2,seed%3==0,false};
  assert(snake_init(&a,r,seed));assert(snake_init(&b,r,seed));
  for(int tick=0;tick<200;tick++) {
   Direction d=(Direction)((seed+(unsigned)tick/3)%4);
   assert(snake_turn(&a,d)==snake_turn(&b,d));
   assert(snake_step(&a)==snake_step(&b));assert(memcmp(&a,&b,sizeof(a))==0);
   assert(a.length>=3 && a.length<=r.width*r.height);
   if(a.state!=RUNNING) break;
   for(int i=0;i<a.length;i++) {
    assert(a.body[i].x>=0 && a.body[i].x<r.width && a.body[i].y>=0 && a.body[i].y<r.height);
    assert(a.food.x!=a.body[i].x || a.food.y!=a.body[i].y);
    for(int j=0;j<i;j++) assert(a.body[i].x!=a.body[j].x || a.body[i].y!=a.body[j].y);
   }
  }
 }
 puts("Simulation: 100 seeded boards preserve bounds, uniqueness, food placement and determinism");
}
static void start_mode(App *a,int mode) {
 app_input(a,ACT_ACCEPT);assert(a->screen==MODES);MenuPage page;ui_page(a,&page);
 for(int i=0;i<MODE_COUNT;i++) if(page.items[i].key==mode) a->selected=i;
 app_input(a,ACT_ACCEPT);
 if(mode==CUSTOM) {assert(a->screen==CUSTOM_SETUP);ui_page(a,&page);a->selected=page.count-2;app_input(a,ACT_ACCEPT);}
 assert(a->screen==PLAY && a->mode==mode);
}
static void app(void) {
 const char *path="build/test-settings.cfg";remove(path);App a,b;app_init(&a,path);assert(a.screen==MENU);
 app_input(&a,ACT_ACCEPT);assert(a.screen==MODES && a.selected==0);
 MenuPage page;ui_page(&a,&page);assert(page.items[0].key==MARATHON && page.items[1].key==CUSTOM);
 app_input(&a,ACT_DOWN);app_input(&a,ACT_ACCEPT);assert(a.screen==CUSTOM_SETUP && a.settings.runs==0);
 app_input(&a,ACT_RIGHT);assert(a.settings.rules.speed==8);assert(app_save(&a,path));
 app_init(&b,path);assert(b.settings.rules.speed==8);
 app_input(&a,ACT_BACK);assert(a.screen==MODES && a.selected==1 && a.settings.runs==0);
 app_input(&a,ACT_ACCEPT);ui_page(&a,&page);assert(page.items[page.count-2].key==LINK_START_CUSTOM && page.items[page.count-1].kind==ITEM_BACK);
 a.selected=page.count-1;app_input(&a,ACT_ACCEPT);assert(a.screen==MODES && a.settings.runs==0);
 app_input(&a,ACT_ACCEPT);ui_page(&a,&page);a.selected=page.count-2;app_input(&a,ACT_ACCEPT);
 assert(a.screen==PLAY && a.mode==CUSTOM && a.snake.rules.speed==8 && a.settings.runs==1);
 Cell head=a.snake.body[0];app_input(&a,ACT_PAUSE);app_tick(&a,250);assert(a.snake.body[0].x==head.x);
 app_input(&a,ACT_PAUSE);assert(a.screen==PLAY);app_tick(&a,125);assert(a.snake.body[0].x==head.x+1);
 FILE *f=fopen(path,"w");assert(f);fputs("SNAKE1 999 1 0 0 0 20 1 0 0",f);fclose(f);app_init(&b,path);assert(b.settings.rules.width==20);
 app_init(&a,"build/no-config.cfg");app_input(&a,ACT_RIGHT);app_input(&a,ACT_ACCEPT);app_input(&a,ACT_ACCEPT);
 ui_page(&a,&page);assert(a.screen==GAMEPLAY && page.count==3 && page.items[0].key==OPT_BOOST && page.items[1].key==OPT_COMBOS);
 remove(path);puts("App: Marathon first, Custom setup/start/cancel, saved rules, settings separation, pause and corrupt saves passed");
}
static void modes_and_saves(void) {
 const char *path="build/modes.cfg";remove(path);App a,b;app_init(&a,path);
 app_input(&a,ACT_RIGHT);app_input(&a,ACT_ACCEPT);a.selected=3;app_input(&a,ACT_ACCEPT);
 assert(a.screen==VIDEO);MenuPage page;ui_page(&a,&page);assert(page.count==5 && page.items[0].key==OPT_FPS);a.selected=2;
 app_input(&a,ACT_RIGHT);assert(a.settings.ui_scale==125);
 app_input(&a,ACT_BACK);app_input(&a,ACT_BACK);app_input(&a,ACT_UP);
 a.desktop=true;
 app_input(&a,ACT_DOWN);app_input(&a,ACT_ACCEPT);a.selected=3;app_input(&a,ACT_ACCEPT);
 assert(a.screen==VIDEO);app_input(&a,ACT_RIGHT);assert(a.settings.fullscreen==1);
 a.settings.theme=5;a.settings.background=2;a.settings.high_points[SPRINT]=12345;
 assert(app_save(&a,path));app_init(&b,path);assert(b.settings.fullscreen==1 && b.settings.theme==5 && b.settings.background==2 && b.settings.high_points[SPRINT]==12345);
 /* Existing SNAKE1 saves migrate with sensible defaults. */
 FILE *f=fopen(path,"w");assert(f);fputs("SNAKE1 18 16 9 1 0 2 0 1 12\n",f);fclose(f);
 app_init(&b,path);assert(b.settings.rules.width==18 && b.settings.best==12 && b.settings.boost==1);
 for(int mode=0;mode<MODE_COUNT;mode++) {
  app_init(&a,"build/no-config.cfg");a.settings.mode=mode;
  start_mode(&a,mode);
  if(mode!=CUSTOM) assert(a.snake.rules.width==24 && a.snake.rules.height==20);
  unsigned normal=(unsigned)snake_interval(&a.snake);app_boost(&a,true);
  Cell h=a.snake.body[0];app_tick(&a,normal/2);assert(a.snake.body[0].x==h.x+1);app_boost(&a,false);
  a.elapsed=0;a.snake.food=(Cell){a.snake.body[0].x+1,a.snake.body[0].y};app_tick(&a,normal);
  assert(a.points==100 && a.combo==1);
  a.snake.food=(Cell){a.snake.body[0].x+1,a.snake.body[0].y};app_tick(&a,normal);
  assert(a.points==300 && a.combo==2);
  app_input(&a,ACT_PAUSE);unsigned time=a.run_ms;app_tick(&a,250);assert(a.run_ms==time);
  app_input(&a,ACT_PAUSE);
  if(mode==SPRINT || mode==MARATHON) {
   a.snake.score=mode==SPRINT?39:149;a.snake.food=(Cell){a.snake.body[0].x+1,a.snake.body[0].y};a.elapsed=0;
   app_tick(&a,normal);assert(a.screen==RESULT && a.snake.state==WON);
   if(mode==SPRINT) assert(a.settings.sprint_ms==(int)a.run_ms);
  }
  if(mode==ZEN) {
   a.snake.body[0]=(Cell){23,0};a.snake.direction=RIGHT;a.elapsed=0;app_tick(&a,normal);
   assert(a.snake.state==RUNNING && a.snake.body[0].x==0);
   a.snake.body[0]=(Cell){2,2};a.snake.body[1]=(Cell){3,2};a.snake.body[2]=(Cell){4,2};a.elapsed=0;
   app_tick(&a,normal);assert(a.snake.state==RUNNING && a.snake.body[0].x==3);
  }
 }
 /* Safe-mode food placement counts unique cells, even at the segment cap. */
 Snake z;Rules zr={6,6,7,true,false,true};assert(snake_init(&z,zr,1));z.length=SNAKE_MAX;
 for(int j=0;j<SNAKE_MAX;j++) z.body[j]=(Cell){2,2};
 z.direction=RIGHT;z.food=(Cell){3,2};assert(snake_step(&z));assert(z.length==SNAKE_MAX && z.state==RUNNING);
 for(int j=0;j<z.length;j++) assert(z.food.x!=z.body[j].x || z.food.y!=z.body[j].y);
 app_init(&a,"build/no-config.cfg");start_mode(&a,CUSTOM);
 a.combo=3;a.combo_ms=1;app_tick(&a,142);assert(a.combo==0);
 a.settings.combos=0;a.elapsed=0;
 a.snake.food=(Cell){a.snake.body[0].x+1,a.snake.body[0].y};app_tick(&a,142);assert(a.points==100 && a.combo==1);
 a.snake.food=(Cell){a.snake.body[0].x+1,a.snake.body[0].y};app_tick(&a,142);assert(a.points==200 && a.combo==1);
 remove(path);puts("Modes: presets, boost, combos, pause timer, Sprint/Marathon goals, Zen overlap, Video and legacy saves passed");
}
typedef struct {int width,height,calls;Color colors[COLOR_COUNT];bool seen[COLOR_COUNT];} DrawCheck;
static void check_rect(void *context,int x,int y,int w,int h,Color c) {
 DrawCheck *d=context;assert(x>=0 && y>=0 && w>0 && h>0 && x+w<=d->width && y+h<=d->height);d->calls++;
 for(int i=0;i<COLOR_COUNT;i++) if(memcmp(&c,&d->colors[i],sizeof(c))==0) d->seen[i]=true;
}
static void responsive_ui(void) {
 const int sizes[][2]={{120,90},{160,120},{180,320},{240,160},{256,192},{320,240},{400,240},{640,480},{854,480},{800,480},{1280,720},{1920,1080},{2560,1080},{3440,1440}};
 const Screen screens[]={MENU,SETTINGS,MODES,GAMEPLAY,GRAPHICS,COLORS,RGB,VIDEO,STATS,PLAY,PAUSED,RESULT,CUSTOM_SETUP,PALETTE_SAVE,PALETTE_VIEW,CONTROLS};
 App a;app_init(&a,"build/no-config.cfg");start_mode(&a,CUSTOM);a.desktop=true;
 a.settings.slots[0].occupied=true;memcpy(a.settings.slots[0].colors,a.settings.palette,sizeof(a.settings.palette));a.settings.active_palette_slot=0;
 for(unsigned v=0;v<sizeof(sizes)/sizeof(sizes[0]);v++) for(int scale=50;scale<=150;scale+=25) for(int corner=0;corner<5;corner++) {
  a.settings.show_fps=corner<4;a.settings.fps_position=corner%4;a.fps=60;
  a.settings.ui_scale=scale;
  for(unsigned screen=0;screen<sizeof(screens)/sizeof(screens[0]);screen++) {
   a.screen=screens[screen];MenuPage page;ui_page(&a,&page);
   for(int selected=0;selected<(page.count?page.count:1);selected++) {
    a.selected=selected;UiLayout l=ui_layout_app(&a,sizes[v][0],sizes[v][1],&page);
    assert(l.visible>0);
    if(!l.pinned_bottom || selected<page.count-l.pinned_bottom) assert(l.first<=selected && selected<l.first+l.visible-l.pinned_bottom);
    else assert(l.pinned_bottom==2);
    assert(l.top>=0 && l.top+l.visible*l.row<=l.bottom && l.bottom<=sizes[v][1]);
    DrawCheck d={.width=sizes[v][0],.height=sizes[v][1]};
    for(int style=0;style<UI_STYLE_COUNT;style++) {
     a.settings.ui_style=style;
     d.calls=0;app_draw(&a,(Canvas){&d,check_rect,d.width,d.height});assert(d.calls>0);
    }
   }
  }
 }
 MenuPage page;a.screen=CUSTOM_SETUP;ui_page(&a,&page);
 UiLayout small=ui_layout(400,240,75,0,&page),large=ui_layout(400,240,150,0,&page);
 assert(small.unit<large.unit && large.visible<small.visible);
 puts("UI: both styles, all pages and selections at 14 viewports, 5 scales and 4 FPS corners draw within bounds");
}
static void colors_and_preview(void) {
 App a,b;const char *path="build/colors-test.cfg";remove(path);app_init(&a,path);
 a.screen=SETTINGS;a.selected=2;app_input(&a,ACT_ACCEPT);assert(a.screen==COLORS);
 MenuPage page;ui_page(&a,&page);assert(page.items[0].key==OPT_PRESET && page.count==PALETTE_COUNT+4);
 for(int role=0;role<PALETTE_COUNT;role++) {
  a.selected=role+1;app_input(&a,ACT_ACCEPT);assert(a.screen==RGB && a.color_role==role);
  app_digit(&a,2);app_digit(&a,5);app_digit(&a,5);assert(a.settings.palette[role].r==255);
  app_input(&a,ACT_DOWN);app_digit(&a,1);app_digit(&a,2);app_digit(&a,8);assert(a.settings.palette[role].g==128);
  app_input(&a,ACT_ACCEPT);assert(a.settings.palette[role].g==128);
  app_input(&a,ACT_DOWN);app_color_adjust(&a,-999);assert(a.settings.palette[role].b==0);
  app_color_adjust(&a,16);assert(a.settings.palette[role].b==16);
  app_input(&a,ACT_BACK);assert(a.screen==COLORS && a.selected==role+1);
 }
 a.settings.ui_scale=50;assert(app_save(&a,path));app_init(&b,path);
 assert(b.settings.custom_colors==1 && b.settings.ui_scale==50 && memcmp(a.settings.palette,b.settings.palette,sizeof(a.settings.palette))==0 && memcmp(a.settings.colors,b.settings.colors,sizeof(a.settings.colors))==0);
 /* Upgrade a v3 save with independent colors to four matching main colors. */
 FILE *f=fopen(path,"w");assert(f);
 fputs("SNAKE1 18 16 9 1 0 2 0 1 12\nSNAKE2 0 1 1 1 0 0 1 0 1 2 3 4 5 6 7\nSNAKE3 75 1",f);
 Color old[COLOR_COUNT];for(int i=0;i<COLOR_COUNT;i++) {old[i]=(Color){i+10,i+40,i+70};fprintf(f," %d %d %d",old[i].r,old[i].g,old[i].b);}fclose(f);
 app_init(&b,path);const int source[]={COLOR_BACKGROUND,COLOR_BODY,COLOR_FOOD,COLOR_TEXT};
 for(int i=0;i<PALETTE_COUNT;i++) assert(memcmp(&b.settings.palette[i],&old[source[i]],sizeof(Color))==0);
 assert(b.settings.ui_scale==75 && b.settings.rules.width==18 && b.settings.high_points[MARATHON]==2);
 a.selected=0;app_input(&a,ACT_RIGHT);assert(!a.settings.custom_colors && a.settings.theme==1);
 app_reset_colors(&a);assert(a.settings.theme==0 && a.settings.ui_scale==50);
 /* Movement is independent of rendering, frame subdivision and gameplay. */
 app_init(&a,"build/no-config.cfg");app_init(&b,"build/no-config.cfg");Cell start=a.preview.body[0];
 for(int i=0;i<200;i++) {app_tick(&a,100);app_tick(&b,50);app_tick(&b,50);}
 assert(memcmp(&a.preview,&b.preview,sizeof(a.preview))==0);
 assert(a.preview.body[0].x!=start.x || a.preview.body[0].y!=start.y);
 int exits=0,turns=0;Direction direction=a.preview.direction;
 for(int i=0;i<3000;i++) {
  bool exiting=a.preview.exiting;app_tick(&a,100);
  if(a.preview.exiting && !exiting) exits++;
  if(a.preview.direction!=direction) turns++;
  direction=a.preview.direction;
  for(int j=1;j<18;j++) {
   int dx=a.preview.body[j].x-a.preview.body[j-1].x,dy=a.preview.body[j].y-a.preview.body[j-1].y;
   assert((dx==0 && (dy==1 || dy==-1)) || (dy==0 && (dx==1 || dx==-1)));
  }
 }
 assert(exits>5 && turns>10);
 ui_preview_resize(&a,240,400);assert(a.preview.cols==24 && a.preview.rows==40);
 ui_preview_resize(&a,400,240);assert(a.preview.cols==40 && a.preview.rows==24);
 app_input(&a,ACT_ACCEPT);app_input(&a,ACT_ACCEPT);PreviewSnake before=a.preview;app_tick(&a,100);assert(memcmp(&before,&a.preview,sizeof(before))==0);
 /* Both menu preview and gameplay draw the actual selected colors and skin. */
 for(int i=0;i<PALETTE_COUNT;i++) a.settings.palette[i]=(Color){i*45+1,i*33+2,i*27+3};
 visual_apply_palette(&a.settings);
 a.screen=MENU;a.settings.style=2;a.settings.ui_style=UI_CLASSIC;
 for(int i=0;i<18;i++) a.preview.body[i]=(Cell){25-i,12};
 DrawCheck d={.width=400,.height=240};visual_colors(&a.settings,d.colors);
 app_draw(&a,(Canvas){&d,check_rect,400,240});
 assert(d.seen[COLOR_HEAD] && d.seen[COLOR_BODY] && d.seen[COLOR_STRIPE] && d.seen[COLOR_PATTERN]);
 memset(d.seen,0,sizeof(d.seen));a.screen=PLAY;app_draw(&a,(Canvas){&d,check_rect,400,240});
 assert(d.seen[COLOR_HEAD] && d.seen[COLOR_BODY] && d.seen[COLOR_STRIPE] && d.seen[COLOR_GRID] && d.seen[COLOR_FRAME] && d.seen[COLOR_FOOD]);
 remove(path);puts("Preview/colors: wandering paths, connected body, frame independence, four shared colors, live skins, presets and saves passed");
}
static void palette_slots_and_fps(void) {
 App a,b;const char *path="build/slots-test.cfg";remove(path);app_init(&a,path);MenuPage page;
 a.settings.ui_style=UI_CLASSIC;
 assert(a.settings.active_palette_slot==-1 && a.settings.fps_position==FPS_TOP_RIGHT);
 a.screen=VIDEO;ui_page(&a,&page);assert(page.items[1].key==OPT_FPS_POSITION);a.selected=1;
 app_input(&a,ACT_RIGHT);assert(a.settings.fps_position==FPS_BOTTOM_LEFT);
 app_input(&a,ACT_LEFT);assert(a.settings.fps_position==FPS_TOP_RIGHT);
 a.screen=COLORS;ui_page(&a,&page);
 assert(page.items[5].key==LINK_SAVE_PALETTE && page.items[6].key==LINK_VIEW_PALETTES && page.items[7].kind==ITEM_BACK);
 /* Save to non-contiguous slots. Saving never activates a palette. */
 a.selected=5;app_input(&a,ACT_ACCEPT);assert(a.screen==PALETTE_SAVE);
 Color first[PALETTE_COUNT];memcpy(first,a.settings.palette,sizeof(first));
 app_input(&a,ACT_ACCEPT);assert(a.screen==PALETTE_SAVE && a.settings.slots[0].occupied && a.settings.active_palette_slot==-1);
 ui_page(&a,&page);assert(page.items[0].has_swatches && !page.items[0].checked && !page.items[1].has_swatches && !page.items[0].value[0]);
 app_input(&a,ACT_BACK);assert(a.screen==COLORS && a.selected==5);
 a.selected=0;app_input(&a,ACT_RIGHT);assert(a.settings.theme==1);
 Color fifth[PALETTE_COUNT];memcpy(fifth,a.settings.palette,sizeof(fifth));
 a.selected=5;app_input(&a,ACT_ACCEPT);a.selected=4;app_input(&a,ACT_ACCEPT);
 assert(a.settings.slots[4].occupied && !a.settings.slots[1].occupied);
 app_input(&a,ACT_BACK);a.selected=0;
 /* Built-ins are followed by occupied slots only, in both directions. */
 app_reset_colors(&a);app_input(&a,ACT_LEFT);assert(a.settings.active_palette_slot==4 && memcmp(a.settings.palette,fifth,sizeof(fifth))==0);
 app_input(&a,ACT_LEFT);assert(a.settings.active_palette_slot==0 && memcmp(a.settings.palette,first,sizeof(first))==0);
 app_input(&a,ACT_LEFT);assert(a.settings.active_palette_slot==-1 && a.settings.theme==PRESET_COUNT-1);
 app_input(&a,ACT_RIGHT);assert(a.settings.active_palette_slot==0);
 a.selected=6;app_input(&a,ACT_ACCEPT);assert(a.screen==PALETTE_VIEW);ui_page(&a,&page);
 assert(page.items[0].checked && !page.items[4].checked);
 a.selected=4;app_input(&a,ACT_ACCEPT);assert(a.screen==PALETTE_VIEW && a.settings.active_palette_slot==0); /* View is read-only. */
 app_input(&a,ACT_BACK);assert(a.screen==COLORS && a.selected==6);
 a.selected=PALETTE_ACCENT+1;app_input(&a,ACT_ACCEPT);app_color_adjust(&a,16);assert(a.settings.active_palette_slot==0);
 app_input(&a,ACT_BACK);a.selected=PALETTE_SNAKE+1;app_input(&a,ACT_ACCEPT);app_color_adjust(&a,-1);
 assert(a.settings.active_palette_slot==-1 && memcmp(a.settings.slots[0].colors,first,sizeof(first))==0);
 app_input(&a,ACT_BACK);a.selected=5;app_input(&a,ACT_ACCEPT);app_input(&a,ACT_ACCEPT);
 assert(memcmp(a.settings.slots[0].colors,a.settings.palette,sizeof(first))==0); /* Explicit overwrite. */
 app_input(&a,ACT_BACK);a.selected=0;app_reset_colors(&a);app_input(&a,ACT_LEFT);assert(a.settings.active_palette_slot==4);
 a.settings.fps_position=FPS_BOTTOM_LEFT;a.settings.show_fps=1;
 assert(app_save(&a,path));app_init(&b,path);
 assert(b.settings.active_palette_slot==4 && b.settings.fps_position==FPS_BOTTOM_LEFT && b.settings.show_fps);
 assert(memcmp(a.settings.slots,b.settings.slots,sizeof(a.settings.slots))==0 && memcmp(b.settings.palette,fifth,sizeof(fifth))==0);
 app_reset_colors(&b);assert(b.settings.active_palette_slot==-1 && b.settings.slots[0].occupied && b.settings.slots[4].occupied);
 FILE *f=fopen(path,"r");assert(f);char data[4096];size_t bytes=fread(data,1,sizeof(data)-1,f);fclose(f);data[bytes]=0;
 char *extension=strstr(data,"\nSNAKE5");assert(extension);*extension=0;
 f=fopen(path,"w");assert(f);fputs(data,f);fputs("\nSNAKE5 3 0 1 12 34 56",f);fclose(f);app_init(&b,path);
 assert(b.settings.active_palette_slot==-1 && b.settings.fps_position==FPS_TOP_RIGHT && !b.settings.slots[0].occupied && memcmp(b.settings.palette,fifth,sizeof(fifth))==0);

 /* Secondary text follows UI scale while retaining a legibility floor. */
 for(int scale=50;scale<=150;scale+=25) for(int corner=0;corner<4;corner++) {
  MenuPage empty={0};UiLayout l=ui_layout(800,480,scale,0,&empty);UiFps f=ui_fps_layout(800,480,scale,corner,144);
  assert(f.font>=7 && f.font<l.unit && f.height==f.font);
  assert(f.x==(corner%2?800-l.pad-f.width:l.pad));assert(f.y==(corner>=2?480-l.pad-f.height:l.pad));
  assert(f.x>=0 && f.y>=0 && f.x+f.width<=800 && f.y+f.height<=480);
 }
 UiFps small=ui_fps_layout(400,240,50,FPS_TOP_RIGHT,60),large=ui_fps_layout(400,240,150,FPS_TOP_RIGHT,60);assert(small.font<large.font);
 remove(path);puts("Profiles/FPS: save, overwrite, view, swatches, active tick, sparse preset cycling, edit detachment, reset, persistence and scaled corner anchors passed");
}
typedef struct {Color pixels[400*240];int width,height;} PixelFrame;
static PixelFrame plain_frame,dots_frame;
static void pixel_rect(void *context,int x,int y,int w,int h,Color color) {
 PixelFrame *f=context;assert(x>=0 && y>=0 && x+w<=f->width && y+h<=f->height);
 for(int yy=y;yy<y+h;yy++) for(int xx=x;xx<x+w;xx++) f->pixels[yy*f->width+xx]=color;
}
static void dots_and_small_fps(void) {
 const int sizes[][2]={{240,160},{256,192},{400,240}};
 for(int viewport=0;viewport<3;viewport++) for(int preset=0;preset<6;preset++) for(int grid=0;grid<=1;grid++) for(int scene=0;scene<2;scene++) {
  App a;app_init(&a,"build/no-config.cfg");a.settings.ui_style=UI_CLASSIC;visual_preset(&a.settings,preset);a.settings.grid=grid;a.screen=scene?GRAPHICS:MENU;
  plain_frame.width=dots_frame.width=sizes[viewport][0];plain_frame.height=dots_frame.height=sizes[viewport][1];
  a.settings.background=0;app_draw(&a,(Canvas){&plain_frame,pixel_rect,plain_frame.width,plain_frame.height});
  a.settings.background=2;app_draw(&a,(Canvas){&dots_frame,pixel_rect,dots_frame.width,dots_frame.height});
  /* Compare the final pixels away from text, food and borders. This catches
     the preview grid covering dots, even if the dots draw calls were issued. */
  int visible=0,w=plain_frame.width,h=plain_frame.height;
  for(int y=h*60/100;y<h*70/100;y++) for(int x=w*15/100;x<w*50/100;x++) {
   Color p=plain_frame.pixels[y*w+x],d=dots_frame.pixels[y*w+x];
   int r=(int)p.r-d.r,g=(int)p.g-d.g,b=(int)p.b-d.b;
   if(r>=20 || r<=-20 || g>=20 || g<=-20 || b>=20 || b<=-20) visible++;
  }
  assert(visible>=8);
  for(int scale=50;scale<=150;scale+=25) for(int corner=0;corner<4;corner++) {
   UiFps f=ui_fps_layout(w,h,scale,corner,144);assert(f.font>=7 && f.x>=0 && f.y>=0 && f.x+f.width<=w && f.y+f.height<=h);
   MenuPage page;ui_page(&a,&page);a.settings.show_fps=1;a.settings.ui_scale=scale;a.settings.fps_position=corner;
   UiLayout layout=ui_layout_app(&a,w,h,&page);
   assert(layout.inset_top+layout.inset_bottom==f.font+layout.pad);
  }
 }
 puts("Dots/handheld FPS: final-pixel contrast survives the preview grid on all presets; GBA/DS/3DS anchors and 7-pixel floor pass");
}
static void tap_input(App *a,int device,int code) {
 bool state[INPUT_CODES]={0};state[code]=true;controls_set_state(a,device,state,INPUT_CODES);controls_update(a,16);
 controls_set_state(a,device,NULL,0);controls_update(a,16);
}
static void rebinding_and_quit(void) {
 App a,b;const char *path="build/controls-test.cfg";remove(path);app_init(&a,path);a.desktop=true;
 for(int device=0;device<INPUT_DEVICES;device++) assert(controls_valid((const int (*)[BINDING_SLOTS])a.settings.bindings[device],device));
 /* Every delivered button can be assigned, with conflict swaps preserving all
    actions. This includes empty alternate slots stealing a primary input. */
 for(int device=0;device<INPUT_DEVICES;device++) for(int code=0;code<INPUT_CODES;code++) if(controls_code_valid(device,code)) for(int control=0;control<CONTROL_COUNT;control++) for(int slot=0;slot<BINDING_SLOTS;slot++) {
  controls_defaults(&a.settings,device);assert(controls_bind(&a,device,control,slot,code));
  assert(a.settings.bindings[device][control][slot]==code);
  assert(controls_valid((const int (*)[BINDING_SLOTS])a.settings.bindings[device],device));
 }
 assert(!controls_code_valid(INPUT_3DS,12) && !controls_code_valid(INPUT_3DS,13) && !controls_code_valid(INPUT_3DS,16));
 assert(!controls_code_valid(INPUT_KEYBOARD,102) && !controls_code_valid(INPUT_CONTROLLER,5));
 const int handheld[]={0,1,2,3,4,5,6,7,8,9,10,11,14,15,20,24,25,26,27,28,29,30,31};
 for(unsigned i=0;i<sizeof(handheld)/sizeof(handheld[0]);i++) {
  app_init(&a,"build/no-config.cfg");a.screen=CONTROLS;a.selected=2+CONTROL_PAUSE;
  app_input(&a,ACT_ACCEPT);assert(a.capturing);tap_input(&a,INPUT_3DS,handheld[i]);
  assert(!a.capturing && a.screen==CONTROLS && a.settings.bindings[INPUT_3DS][CONTROL_PAUSE][0]==handheld[i]);
 }
 app_init(&a,"build/no-config.cfg");a.desktop=true;a.screen=CONTROLS;a.selected=2+CONTROL_UP;
 app_input(&a,ACT_ACCEPT);tap_input(&a,INPUT_KEYBOARD,41);assert(!a.capturing && a.screen==CONTROLS && a.settings.bindings[INPUT_KEYBOARD][CONTROL_UP][0]==41);
 /* Escape is assignable, not secretly treated as capture cancellation. */
 a.selected=2+CONTROL_PAUSE;app_input(&a,ACT_ACCEPT);int original=a.settings.bindings[INPUT_KEYBOARD][CONTROL_PAUSE][0];
 tap_input(&a,INPUT_KEYBOARD,102);assert(a.capturing);app_tick(&a,15000);assert(!a.capturing && a.settings.bindings[INPUT_KEYBOARD][CONTROL_PAUSE][0]==original);
 /* A second confirm pressed in the capture frame must not reopen capture. */
 controls_reset(&a,INPUT_KEYBOARD);a.screen=CONTROLS;a.selected=2+CONTROL_PAUSE;app_input(&a,ACT_ACCEPT);
 bool simultaneous[INPUT_CODES]={0};simultaneous[40]=simultaneous[44]=true;controls_set_state(&a,INPUT_KEYBOARD,simultaneous,INPUT_CODES);controls_update(&a,16);assert(!a.capturing);
 controls_set_state(&a,INPUT_KEYBOARD,NULL,0);controls_update(&a,16);
 a.control_device=INPUT_CONTROLLER;a.selected=2+CONTROL_PAUSE;app_input(&a,ACT_ACCEPT);
 tap_input(&a,INPUT_KEYBOARD,59);assert(a.capturing);tap_input(&a,INPUT_CONTROLLER,14);assert(!a.capturing && a.settings.bindings[INPUT_CONTROLLER][CONTROL_PAUSE][0]==14);
 controls_reset(&a,INPUT_CONTROLLER);a.control_device=INPUT_KEYBOARD;
 controls_reset(&a,INPUT_KEYBOARD);a.screen=MENU;a.selected=0;start_mode(&a,CUSTOM);
 assert(controls_bind(&a,INPUT_KEYBOARD,CONTROL_PAUSE,0,59)); /* F2 */
 tap_input(&a,INPUT_KEYBOARD,19);assert(a.screen==PLAY);tap_input(&a,INPUT_KEYBOARD,59);assert(a.screen==PAUSED);
 tap_input(&a,INPUT_KEYBOARD,59);assert(a.screen==PLAY);
 assert(controls_bind(&a,INPUT_KEYBOARD,CONTROL_BOOST,0,512));
 bool state[INPUT_CODES]={0};state[512]=true;controls_set_state(&a,INPUT_KEYBOARD,state,INPUT_CODES);controls_update(&a,16);assert(a.boosting);
 controls_set_state(&a,INPUT_KEYBOARD,NULL,0);controls_update(&a,16);assert(!a.boosting);
 assert(controls_bind(&a,INPUT_3DS,CONTROL_PAUSE,0,14));
 assert(app_save(&a,path));app_init(&b,path);assert(b.settings.bindings[INPUT_KEYBOARD][CONTROL_PAUSE][0]==59 && b.settings.bindings[INPUT_3DS][CONTROL_PAUSE][0]==14);
 /* The RGB coarse modifier is also rebindable; Shift is not a hidden override. */
 app_init(&b,"build/no-config.cfg");b.desktop=true;b.screen=RGB;b.color_role=PALETTE_SNAKE;b.selected=0;
 bool rgb_keys[INPUT_CODES]={0};rgb_keys[225]=rgb_keys[79]=true;int red=b.settings.palette[PALETTE_SNAKE].r;
 controls_set_state(&b,INPUT_KEYBOARD,rgb_keys,INPUT_CODES);controls_update(&b,16);assert(b.settings.palette[PALETTE_SNAKE].r==red+16);
 controls_set_state(&b,INPUT_KEYBOARD,NULL,0);controls_update(&b,16);
 assert(controls_bind(&b,INPUT_KEYBOARD,CONTROL_RGB_COARSE,0,224));
 controls_set_state(&b,INPUT_KEYBOARD,rgb_keys,INPUT_CODES);controls_update(&b,16);assert(b.settings.palette[PALETTE_SNAKE].r==red+17);
 controls_set_state(&b,INPUT_KEYBOARD,NULL,0);controls_update(&b,16);
 rgb_keys[225]=false;rgb_keys[224]=true;controls_set_state(&b,INPUT_KEYBOARD,rgb_keys,INPUT_CODES);controls_update(&b,16);assert(b.settings.palette[PALETTE_SNAKE].r==red+33);
 /* Invalid bindings fall back for that bank without losing other banks. */
 a.settings.bindings[INPUT_3DS][CONTROL_CONFIRM][0]=12;assert(app_save(&a,path));app_init(&b,path);
 assert(b.settings.bindings[INPUT_3DS][CONTROL_CONFIRM][0]==0 && b.settings.bindings[INPUT_KEYBOARD][CONTROL_PAUSE][0]==59);
 a.desktop=true;controls_reset(&a,INPUT_KEYBOARD);a.screen=MENU;assert(controls_bind(&a,INPUT_KEYBOARD,CONTROL_CONFIRM,0,41));
 char hint[128];controls_help(&a,hint,sizeof(hint));assert(strstr(hint,"SELECT: ESC") && strstr(hint,"BACK: ENTER"));
 a.selected=3;tap_input(&a,INPUT_KEYBOARD,41);assert(a.quit_requested);
 /* Emergency gestures reset a bank even during capture and do not reset colors. */
 app_init(&a,"build/no-config.cfg");a.desktop=true;a.screen=CONTROLS;a.selected=2;app_input(&a,ACT_ACCEPT);
 bool reset[INPUT_CODES]={0};reset[66]=reset[67]=true;controls_set_state(&a,INPUT_KEYBOARD,reset,INPUT_CODES);
 for(int frame=0;frame<20;frame++) controls_update(&a,100);
 assert(!a.capturing && a.binding_notice==4 && controls_valid((const int (*)[BINDING_SLOTS])a.settings.bindings[INPUT_KEYBOARD],INPUT_KEYBOARD));
 for(int device=INPUT_CONTROLLER;device<=INPUT_3DS;device++) {
  app_init(&a,"build/no-config.cfg");a.desktop=device!=INPUT_3DS;start_mode(&a,CUSTOM);
  assert(controls_bind(&a,device,CONTROL_PAUSE,0,0));bool chord[INPUT_CODES]={0};
  if(device==INPUT_CONTROLLER) {chord[9]=chord[10]=chord[6]=chord[4]=true;}else {chord[9]=chord[8]=chord[3]=chord[2]=true;}
  controls_set_state(&a,device,chord,INPUT_CODES);for(int frame=0;frame<20;frame++) controls_update(&a,100);
  assert(a.screen==PAUSED && a.settings.bindings[device][CONTROL_PAUSE][0]==(device==INPUT_3DS?3:6));
 }
 remove(path);puts("Controls: all keys/buttons and alternate swaps, reserved inputs, capture, timeout, dispatch, held boost, persistence, recovery and Quit passed");
}
static void pause_preserves_background(void) {
 App a;app_init(&a,"build/no-config.cfg");a.desktop=true;start_mode(&a,CUSTOM);
 for(int style=0;style<3;style++) {
  a.settings.background=style;a.screen=PLAY;
  plain_frame.width=dots_frame.width=400;plain_frame.height=dots_frame.height=240;
  app_draw(&a,(Canvas){&plain_frame,pixel_rect,400,240});app_input(&a,ACT_PAUSE);
  app_draw(&a,(Canvas){&dots_frame,pixel_rect,400,240});
  for(int y=144;y<168;y++) for(int x=60;x<120;x++) assert(memcmp(&plain_frame.pixels[y*400+x],&dots_frame.pixels[y*400+x],sizeof(Color))==0);
 }
 puts("Pause: plain/checker/dots board pixels remain intact outside individual text backing");
}
static void wii_controls_and_migration(void) {
 const char *path="build/wii-test.cfg";App a,b;app_init(&a,"build/no-config.cfg");
 a.console_device=INPUT_WII;a.last_input_device=INPUT_WII;
 assert(controls_device(&a)==INPUT_WII && controls_bank(&a)==INPUT_WII);
 assert(!controls_code_valid(INPUT_WII,10) && !controls_code_valid(INPUT_WII,40));
 MenuPage page;a.screen=CONTROLS;ui_page(&a,&page);assert(strcmp(page.items[0].value,"WII")==0);
 a.screen=MENU;tap_input(&a,INPUT_WII,7);assert(a.screen==MODES);
 tap_input(&a,INPUT_WII,6);assert(a.screen==MENU);
 tap_input(&a,INPUT_WII,36);assert(a.screen==MODES);
 tap_input(&a,INPUT_WII,37);assert(a.screen==MENU);
 assert(controls_bind(&a,INPUT_WII,CONTROL_CONFIRM,0,4));
 assert(app_save(&a,path));app_init(&b,path);assert(b.settings.bindings[INPUT_WII][CONTROL_CONFIRM][0]==4);
 /* Legacy saves end after SNAKE6; the new bank must not consume its fields. */
 FILE *f=fopen(path,"r");assert(f);char text[8192];size_t n=fread(text,1,sizeof(text)-1,f);text[n]=0;fclose(f);
 char *extra=strstr(text,"SNAKE7");assert(extra);*extra=0;
 f=fopen(path,"w");assert(f);fputs(text,f);fclose(f);app_init(&b,path);
 assert(b.settings.bindings[INPUT_WII][CONTROL_CONFIRM][0]==7);
 assert(memcmp(a.settings.bindings[INPUT_3DS],b.settings.bindings[INPUT_3DS],sizeof(a.settings.bindings[INPUT_3DS]))==0);
 a.screen=PLAY;bool chord[INPUT_CODES]={0};chord[8]=chord[9]=chord[6]=chord[7]=true;
 controls_set_state(&a,INPUT_WII,chord,INPUT_CODES);for(int i=0;i<20;i++) controls_update(&a,100);
 assert(a.screen==PAUSED && a.settings.bindings[INPUT_WII][CONTROL_CONFIRM][0]==7);
#ifdef GEKKO
 /* A power loss between FAT renames leaves a readable backup. */
 a.settings.ui_scale=125;assert(app_save(&a,path));char backup[128];snprintf(backup,sizeof(backup),"%s.bak",path);
 assert(rename(path,backup)==0);app_init(&b,path);
 assert(b.settings.ui_scale==125);
 assert(app_save(&b,path));assert(fopen(backup,"r")==NULL);
#endif
 remove(path);puts("Wii: native menus, both controllers, remapping, recovery, save round trip and legacy migration passed");
}
static void custom_self_overlap(void) {
 const char *path="build/overlap-test.cfg";App a,b;app_init(&a,"build/no-config.cfg");
 assert(!a.settings.rules.harmless);a.screen=CUSTOM_SETUP;MenuPage page;ui_page(&a,&page);
 int option=-1;for(int i=0;i<page.count;i++) if(page.items[i].key==OPT_SELF_OVERLAP) option=i;
 assert(option>=0);a.selected=option;app_input(&a,ACT_RIGHT);assert(a.settings.rules.harmless);
 assert(app_save(&a,path));app_init(&b,path);assert(b.settings.rules.harmless);
 a.selected=page.count-2;app_input(&a,ACT_ACCEPT);
 assert(a.screen==PLAY && a.snake.rules.harmless && !a.snake.rules.wrap);
 for(int enabled=0;enabled<2;enabled++) {
  Snake s;assert(snake_init(&s,(Rules){6,6,7,false,false,enabled},123));
  s.length=5;Cell body[]={{3,3},{3,4},{4,4},{4,3},{4,2}};memcpy(s.body,body,sizeof(body));s.food=(Cell){0,0};
  snake_step(&s);assert(s.state==(enabled?RUNNING:DEAD));
  if(enabled) {assert(s.body[0].x==4 && s.body[0].y==3);s.body[0]=(Cell){5,3};snake_step(&s);assert(s.state==DEAD);}
 }
 /* Other modes continue to set their own collision rules. */
 for(int mode=MARATHON;mode<=ZEN;mode++) {a.screen=MENU;start_mode(&a,mode);assert(a.snake.rules.harmless==(mode==ZEN));}
 a.screen=CUSTOM_SETUP;ui_page(&a,&page);a.selected=option;app_input(&a,ACT_LEFT);assert(!a.settings.rules.harmless);
 assert(app_save(&a,path));app_init(&b,path);assert(!b.settings.rules.harmless);
 /* An older file has no SNAKE8 extension. */
 FILE *f=fopen(path,"r");assert(f);char data[8192];size_t n=fread(data,1,sizeof(data)-1,f);data[n]=0;fclose(f);
 char *tag=strstr(data,"SNAKE8");assert(tag);*tag=0;f=fopen(path,"w");assert(f);fputs(data,f);fclose(f);
 app_init(&b,path);assert(!b.settings.rules.harmless);remove(path);
 puts("Custom overlap: toggle, persistence, legacy default, body crossing, independent walls and fixed mode rules passed");
}
static void redesigned_style(void) {
 const char *path="build/ui-style-test.cfg";remove(path);
 App a,b;app_init(&a,path);assert(a.settings.ui_style==UI_REDESIGNED);
 app_input(&a,ACT_RIGHT);assert(a.selected==1);
 bool held[INPUT_CODES]={0};held[0]=true;
 controls_set_state(&a,INPUT_3DS,held,INPUT_CODES);controls_update(&a,16);
 assert(a.screen==MENU && a.menu_confirm_device==INPUT_3DS);
 controls_set_state(&a,INPUT_3DS,NULL,0);controls_update(&a,16);assert(a.screen==SETTINGS);
 a.selected=3;app_input(&a,ACT_ACCEPT);assert(a.screen==VIDEO);
 MenuPage page;ui_page(&a,&page);
 a.selected=page.count-2;assert(page.items[a.selected].key==OPT_UI_STYLE);
 app_input(&a,ACT_ACCEPT);assert(a.settings.ui_style==UI_CLASSIC);
 assert(app_save(&a,path));app_init(&b,path);assert(b.settings.ui_style==UI_CLASSIC);
 app_input(&b,ACT_DOWN);assert(b.selected==1);
 app_input(&a,ACT_ACCEPT);assert(a.settings.ui_style==UI_REDESIGNED);
 assert(app_save(&a,path));app_init(&b,path);assert(b.settings.ui_style==UI_REDESIGNED);

 a.console_device=INPUT_3DS;a.screen=RGB;a.selected=0;a.color_role=PALETTE_SNAKE;
 memset(held,0,sizeof(held));held[2]=true;held[4]=true;
 controls_set_state(&a,INPUT_3DS,held,INPUT_CODES);controls_update(&a,16);
 assert(a.appearance_preview && a.selected==0);
 plain_frame.width=dots_frame.width=400;plain_frame.height=dots_frame.height=240;
 app_draw(&a,(Canvas){&plain_frame,pixel_rect,400,240});
 app_tick(&a,500);
 app_draw(&a,(Canvas){&dots_frame,pixel_rect,400,240});
 assert(memcmp(plain_frame.pixels,dots_frame.pixels,sizeof(plain_frame.pixels))==0);
 for(int i=0;i<400*240;i++) {
  Color pixel=plain_frame.pixels[i];bool known=memcmp(&pixel,&a.settings.colors[COLOR_SHADOW],sizeof(pixel))==0;
  for(int j=0;j<PALETTE_COUNT;j++) if(memcmp(&pixel,&a.settings.palette[j],sizeof(pixel))==0) known=true;
  assert(known);
 }
 controls_set_state(&a,INPUT_3DS,NULL,0);controls_update(&a,16);
 assert(!a.appearance_preview && a.screen==RGB && a.selected==0);

 a.screen=PALETTE_SAVE;a.selected=0;app_input(&a,ACT_ACCEPT);
 Settings before=a.settings;
 a.settings.palette[PALETTE_TEXT]=(Color){30,80,150};visual_apply_palette(&a.settings);
 app_input(&a,ACT_ACCEPT);
 assert(a.palette_overwrite==0 && memcmp(before.slots[0].colors,a.settings.slots[0].colors,sizeof(a.settings.palette))==0);
 app_input(&a,ACT_ACCEPT);assert(a.palette_overwrite==-1);
 a.screen=PALETTE_VIEW;app_input(&a,ACT_ACCEPT);assert(a.settings.active_palette_slot==0);
 assert(app_save(&a,path));app_init(&b,path);
 assert(b.settings.palette[PALETTE_TEXT].b==150 && b.settings.active_palette_slot==0);
 remove(path);
 puts("Redesigned UI: default and Classic persistence, press/release, frozen preview, palette overwrite and apply passed");
}
int main(void) {core();simulation();app();modes_and_saves();responsive_ui();colors_and_preview();palette_slots_and_fps();dots_and_small_fps();rebinding_and_quit();pause_preserves_background();wii_controls_and_migration();custom_self_overlap();redesigned_style();return 0;}
