#include "ui.h"
#include "visuals.h"
#include "controls.h"
#include <stdio.h>
#include <string.h>
static const char *modes[]={"CUSTOM","MARATHON","SPRINT 40","ZEN"};
static const Mode mode_order[]={MARATHON,CUSTOM,SPRINT,ZEN};
static const char *presets[]={"MINT","VIOLET","MOSS","PAPER","NEON","DMG"};
static const char *slot_names[]={"SLOT 1","SLOT 2","SLOT 3","SLOT 4","SLOT 5"};
static const char *saved_notes[]={"SAVED TO SLOT 1 / BACK TO RETURN","SAVED TO SLOT 2 / BACK TO RETURN","SAVED TO SLOT 3 / BACK TO RETURN","SAVED TO SLOT 4 / BACK TO RETURN","SAVED TO SLOT 5 / BACK TO RETURN"};
static const char *positions[]={"TOP LEFT","TOP RIGHT","BOTTOM LEFT","BOTTOM RIGHT"};
static const char *roles[]={"BACKGROUND","SNAKE","FOOD / ACCENT","TEXT"};
static void item(MenuPage *p,const char *label,const char *value,int key,ItemKind kind) {
 if(p->count>=MENU_MAX) return;
 MenuItem *i=&p->items[p->count++];i->label=label;i->key=key;i->kind=kind;
 snprintf(i->value,sizeof(i->value),"%s",value?value:"");
}
static void number(MenuPage *p,const char *label,int value,int key) {char s[32];snprintf(s,sizeof(s),"%d",value);item(p,label,s,key,ITEM_VALUE);}
static void toggle(MenuPage *p,const char *label,int value,int key) {item(p,label,value?"ON":"OFF",key,ITEM_VALUE);}
void ui_page(const App *a,MenuPage *p) {
 memset(p,0,sizeof(*p));const Settings *s=&a->settings;
 switch(a->screen) {
 case MENU:p->title="APOSNAKE";item(p,"PLAY",NULL,0,ITEM_LINK);item(p,"SETTINGS",NULL,1,ITEM_LINK);item(p,"STATS",NULL,2,ITEM_LINK);item(p,"QUIT",NULL,3,ITEM_LINK);return;
 case PAUSED:p->title="PAUSED";item(p,"RESUME",NULL,0,ITEM_LINK);item(p,"SETTINGS",NULL,1,ITEM_LINK);item(p,"RESTART",NULL,2,ITEM_LINK);item(p,"MAIN MENU",NULL,3,ITEM_LINK);return;
 case RESULT:p->title=a->snake.state==WON?"COMPLETE":"GAME OVER";item(p,"RETRY",NULL,0,ITEM_LINK);item(p,"MAIN MENU",NULL,1,ITEM_BACK);return;
 case MODES:p->title="PLAY";
  for(int i=0;i<MODE_COUNT;i++) item(p,modes[mode_order[i]],NULL,mode_order[i],ITEM_LINK);
  if(a->selected<4) p->note=(const char*[]){"150 FOOD / INCREASING SPEED","CONFIGURE RULES BEFORE PLAYING","40 FOOD / FASTEST TIME","WRAP / SELF COLLISION OFF"}[a->selected];
  break;
 case SETTINGS:p->title="SETTINGS";
  item(p,"GAMEPLAY",NULL,LINK_GAMEPLAY,ITEM_LINK);item(p,"GRAPHICS",NULL,LINK_GRAPHICS,ITEM_LINK);
  item(p,"COLORS",NULL,LINK_COLORS,ITEM_LINK);item(p,"VIDEO",NULL,LINK_VIDEO,ITEM_LINK);item(p,"CONTROLS",NULL,LINK_CONTROLS,ITEM_LINK);break;
 case CONTROLS: {
  p->title="SETTINGS > CONTROLS";int device=controls_bank(a);
  item(p,"DEVICE",device==INPUT_WII?"WII":device==INPUT_3DS?"3DS":device==INPUT_CONTROLLER?"CONTROLLER":"KEYS / MOUSE",OPT_CONTROL_DEVICE,a->desktop?ITEM_VALUE:ITEM_LINK);
  item(p,"BINDING",a->binding_slot?"ALTERNATE":"PRIMARY",OPT_BINDING_SLOT,ITEM_VALUE);
  static const char *actions[]={"UP","RIGHT","DOWN","LEFT","CONFIRM","BACK","PAUSE","RESTART","BOOST","RESET COLORS","RGB MINUS","RGB PLUS","RGB COARSE"};
  for(int control=0;control<CONTROL_COUNT;control++) {
   char key[48];controls_name(a,device,s->bindings[device][control][a->binding_slot],key,sizeof(key));
   if(a->capturing && control==a->binding_action) snprintf(key,sizeof(key),"PRESS INPUT %u",(a->capture_ms+999)/1000);
   item(p,actions[control],key,LINK_BINDING+control,ITEM_LINK);
  }
  item(p,"RESET DEFAULTS",NULL,LINK_RESET_CONTROLS,ITEM_LINK);p->pinned_bottom=2;
  p->note=a->capturing?"PRESS ANY INPUT / WAIT 15 SECONDS TO CANCEL":a->binding_notice==1?"BINDING SAVED":a->binding_notice==2?"BUTTON ASSIGNMENTS SWAPPED":a->binding_notice==3?"CAPTURE TIMED OUT / UNCHANGED":a->binding_notice==4?"DEFAULT CONTROLS RESTORED":a->binding_notice==5?"SYSTEM BUTTONS ARE RESERVED / TRY ANOTHER INPUT":"SELECT AN ACTION TO REBIND IT";
  break;
 }
 case GAMEPLAY:p->title="SETTINGS > GAMEPLAY";
  toggle(p,"BOOST",s->boost,OPT_BOOST);toggle(p,"COMBOS",s->combos,OPT_COMBOS);
  p->note="APPLIES TO ALL MODES";break;
 case CUSTOM_SETUP:p->title="PLAY > CUSTOM";
  number(p,"SPEED",s->rules.speed,OPT_SPEED);number(p,"BOARD WIDTH",s->rules.width,OPT_WIDTH);number(p,"BOARD HEIGHT",s->rules.height,OPT_HEIGHT);
  toggle(p,"WALL WRAP",s->rules.wrap,OPT_WRAP);toggle(p,"SELF OVERLAP",s->rules.harmless,OPT_SELF_OVERLAP);toggle(p,"ACCELERATE",s->rules.accelerate,OPT_ACCEL);
  item(p,"PLAY",NULL,LINK_START_CUSTOM,ITEM_LINK);p->pinned_bottom=2;
  p->note="YOUR RULES ARE REMEMBERED / PLAY STARTS THE RUN";break;
 case GRAPHICS:p->title="SETTINGS > GRAPHICS";
  toggle(p,"GRID",s->grid,OPT_GRID);item(p,"SNAKE STYLE",(const char*[]){"SOLID","OUTLINE","STRIPED"}[s->style],OPT_STYLE,ITEM_VALUE);
  item(p,"BACKGROUND",(const char*[]){"PLAIN","CHECKER","DOTS"}[s->background],OPT_BACKGROUND,ITEM_VALUE);
  p->note="SNAKE PREVIEW USES YOUR CURRENT STYLE AND COLORS";break;
 case VIDEO:p->title="SETTINGS > VIDEO";
  if(a->desktop) {toggle(p,"FULLSCREEN",s->fullscreen,OPT_FULLSCREEN);toggle(p,"INTEGER SCALE",s->integer_scale,OPT_INTEGER);}
  toggle(p,"SHOW FPS",s->show_fps,OPT_FPS);item(p,"FPS POSITION",positions[s->fps_position],OPT_FPS_POSITION,ITEM_VALUE);
  {char scale[24];snprintf(scale,sizeof(scale),"%d%%",s->ui_scale);item(p,"UI SCALE",scale,OPT_UI_SCALE,ITEM_VALUE);}
  p->note="CHANGES APPLY IMMEDIATELY";
  if(a->selected<p->count && p->items[a->selected].key==OPT_FPS_POSITION) p->note="CHOOSE A CORNER FOR THE FPS COUNTER";
  if(a->selected<p->count && p->items[a->selected].key==OPT_UI_SCALE) p->note="CHANGE TEXT AND MENU SIZE";
  break;
 case COLORS:p->title="SETTINGS > COLORS";
  item(p,"PRESET",s->active_palette_slot>=0?slot_names[s->active_palette_slot]:s->custom_colors?"CUSTOM":presets[s->theme],OPT_PRESET,ITEM_VALUE);
  for(int i=0;i<PALETTE_COUNT;i++) {char rgb[32];Color c=s->palette[i];snprintf(rgb,sizeof(rgb),"%d %d %d",c.r,c.g,c.b);item(p,roles[i],rgb,LINK_ROLE+i,ITEM_LINK);}
  item(p,"SAVE PALETTE",NULL,LINK_SAVE_PALETTE,ITEM_LINK);item(p,"VIEW PALETTES",NULL,LINK_VIEW_PALETTES,ITEM_LINK);
  p->note=a->selected==0?"PRESET REPLACES CURRENT COLORS / EMPTY SLOTS SKIPPED":a->selected==PALETTE_COUNT+1?"SAVE YOUR FOUR COLORS TO A SLOT":a->selected==PALETTE_COUNT+2?"BROWSE SAVED PALETTES / CHECK MARK IS ACTIVE":"ENTER / A TO EDIT RGB / LIVE COLORS";break;
 case PALETTE_SAVE:case PALETTE_VIEW:
  p->title=a->screen==PALETTE_SAVE?"SAVE PALETTE":"SAVED PALETTES";
  for(int i=0;i<PALETTE_SLOTS;i++) {
   item(p,slot_names[i],NULL,i,ITEM_LINK);MenuItem *row=&p->items[p->count-1];
   row->swatch_row=true;row->has_swatches=s->slots[i].occupied;row->checked=s->slots[i].occupied && s->active_palette_slot==i;
   memcpy(row->swatches,s->slots[i].colors,sizeof(row->swatches));
  }
  p->note=a->screen==PALETTE_SAVE?(a->last_saved_slot>=0?saved_notes[a->last_saved_slot]:"SELECT SLOT TO SAVE / OCCUPIED SLOTS ARE REPLACED"):"ENABLE SAVED PALETTES THROUGH PRESET";break;
 case RGB:p->title=roles[a->color_role];
  number(p,"RED",s->palette[a->color_role].r,OPT_RED);number(p,"GREEN",s->palette[a->color_role].g,OPT_GREEN);number(p,"BLUE",s->palette[a->color_role].b,OPT_BLUE);
  p->note="TYPE RGB OR USE YOUR BOUND COLOR SHORTCUTS";break;
 case STATS:p->title="STATS";
  for(int i=0;i<MODE_COUNT;i++) number(p,modes[mode_order[i]],s->high_points[mode_order[i]],-1);
  number(p,"RUNS",s->runs,-1);number(p,"TOTAL FOOD",s->total_food,-1);
  {char v[32];if(s->sprint_ms) snprintf(v,sizeof(v),"%d.%d",s->sprint_ms/1000,(s->sprint_ms/100)%10);else strcpy(v,"--");item(p,"SPRINT BEST",v,-1,ITEM_VALUE);}break;
 default:return;
 }
 if(a->screen==STATS) for(int i=0;i<p->count;i++) p->items[i].kind=ITEM_LINK;
 item(p,"BACK",NULL,LINK_BACK,ITEM_BACK);
}
static int min(int a,int b) {return a<b?a:b;}
static int max(int a,int b) {return a>b?a:b;}
static UiLayout layout_insets(int w,int h,int scale,int selected,const MenuPage *p,int top,int bottom) {
 UiLayout l={0};l.width=max(1,w);l.height=max(1,h);l.inset_top=top;l.inset_bottom=bottom;
 l.pad=max(4,min(w,h)/20);
 /* unit is glyph HEIGHT, allowing 50/75/100/125/150% even on the 3DS. */
 double base=(double)w/400;if((double)h/240<base) base=(double)h/240;
 l.unit=max(5,(int)(10*base*scale/100+0.5));
 l.label_x=l.pad+2*l.unit;l.value_right=w-l.pad-2*l.unit;
 int longest=0;
 for(int i=0;i<p->count;i++) longest=max(longest,(int)strlen(p->items[i].label)+(p->items[i].swatch_row?10:(int)strlen(p->items[i].value))+5);
 l.stacked=longest*(l.unit*4/5)>l.value_right-l.label_x;
 l.row=l.unit*(l.stacked?4:2);
 int small=max(5,l.unit*3/5);
 l.top=l.pad+2*l.unit+top;l.bottom=max(l.top+l.row,h-l.pad-4*(small+3)-8-bottom);
 l.bottom=min(l.bottom,h-l.pad);
 /* Tighten only the row gap when the complete page can fit comfortably. */
 int available=l.bottom-l.top;
 if(!l.stacked && p->count>0 && p->count*l.row>available && p->count*(l.unit+4)<=available) l.row=available/p->count;
 l.visible=max(1,(l.bottom-l.top)/l.row);l.visible=min(l.visible,max(1,p->count));
 l.first=selected>=l.visible?selected-l.visible+1:0;
 l.first=min(l.first,max(0,p->count-l.visible));
 if(p->pinned_bottom>0 && l.visible>p->pinned_bottom) {
  l.pinned_bottom=p->pinned_bottom;int capacity=l.visible-l.pinned_bottom,body=p->count-l.pinned_bottom;
  int target=min(selected,body-1);l.first=max(0,target-capacity+1);l.first=min(l.first,max(0,body-capacity));
 }
 return l;
}
UiLayout ui_layout(int w,int h,int scale,int selected,const MenuPage *p) {return layout_insets(w,h,scale,selected,p,0,0);}
static int fps_font(const UiLayout *layout) {
 /* Secondary text at roughly 2/3 menu size, with a readable native-pixel floor. */
 return max(7,(layout->unit*2+1)/3);
}
UiLayout ui_layout_app(const App *a,int w,int h,const MenuPage *p) {
 UiLayout l=ui_layout(w,h,a->settings.ui_scale,a->selected,p);
 int band=a->settings.show_fps?fps_font(&l)+l.pad:0;
 return layout_insets(w,h,a->settings.ui_scale,a->selected,p,a->settings.fps_position<2?band:0,a->settings.fps_position>=2?band:0);
}
UiFps ui_fps_layout(int w,int h,int scale,int position,int fps) {
 MenuPage page={0};UiLayout l=ui_layout(w,h,scale,0,&page);char value[32];snprintf(value,sizeof(value),"%d FPS",fps);
 int font=fps_font(&l),width=(int)strlen(value)*(font*4/5);
 return (UiFps){position%2?w-l.pad-width:l.pad,position>=2?h-l.pad-font:l.pad,width,font,font};
}
/* Compact original 3x5 font. Rows are packed into 15 bits. */
static const char glyphs[]="ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789:-./<>+ %";
static const unsigned short glyph[]={
 0x2bed,0x6bae,0x3923,0x6b6e,0x79a7,0x79a4,0x396b,0x5bed,0x7497,0x126a,0x5bad,0x4927,0x5fed,0x5ffd,0x2b6a,0x6ba4,0x2b7b,0x6bad,0x388e,0x7492,0x5b6f,0x5b6a,0x5bfd,0x5aad,0x5a92,0x72a7,0x7b6f,0x2c97,0x62a7,0x628e,0x5bc9,0x798e,0x39aa,0x7292,0x2aaa,0x2ace,0x410,0x1c0,0x2,0x12a4,0x1511,0x4454,0x5d0,0x0,0x52a5
};
static void fill(Canvas c,int x,int y,int w,int h,Color color) {if(w>0 && h>0)c.rect(c.context,x,y,w,h,color);}
static int advance(int font) {return max(1,font*4/5);}
static void text(Canvas c,int x,int y,const char *s,int font,Color color) {
 int step=advance(font);
 for(;*s;s++,x+=step) {
  const char *p=strchr(glyphs,*s);unsigned bits=p?glyph[p-glyphs]:0;
  for(int r=0;r<5;r++) for(int col=0;col<3;col++) if(bits&(1u<<(14-r*3-col))) {
   int x1=x+col*font/5,y1=y+r*font/5;
   fill(c,x1,y1,(col+1)*font/5-col*font/5,(r+1)*font/5-r*font/5,color);
  }
 }
}
static void fit(Canvas c,int x,int y,int right,const char *s,int font,Color color,Color shadow) {
 char value[128];int n=max(0,min((right-x)/advance(font),127));
 snprintf(value,sizeof(value),"%.*s",n,s);
 if((int)strlen(s)>n && n>0) value[n-1]='.';
 text(c,x+1,y+1,value,font,shadow);text(c,x,y,value,font,color);
}
static uint32_t rng(PreviewSnake *p) {uint32_t x=p->random;x^=x<<13;x^=x>>17;x^=x<<5;return p->random=x;}
static void preview_reset(PreviewSnake *p) {
 int side=(int)(rng(p)%4);Cell head={0,0};
 p->direction=(Direction)((side+2)%4);
 if(side==UP || side==DOWN) head=(Cell){3+(int)(rng(p)%(p->cols-6)),side==UP?-1:p->rows};
 else head=(Cell){side==LEFT?-1:p->cols,3+(int)(rng(p)%(p->rows-6))};
 const int dx[]={0,1,0,-1},dy[]={-1,0,1,0};
 for(int i=0;i<18;i++) p->body[i]=(Cell){head.x-dx[p->direction]*i,head.y-dy[p->direction]*i};
 p->entered=p->exiting=false;p->until_turn=5+(int)(rng(p)%10);
}
void ui_preview_resize(App *a,int width,int height) {
 int size=max(3,min(width,height)/24),cols=max(8,width/size),rows=max(8,height/size);
 if(a->preview.cols!=cols || a->preview.rows!=rows) {a->preview.cols=cols;a->preview.rows=rows;preview_reset(&a->preview);}
}
void ui_preview_tick(App *a,unsigned ms) {
 PreviewSnake *p=&a->preview;
 if(!p->random) p->random=12345;
 if(!p->cols) {p->cols=40;p->rows=24;}
 if(!p->until_turn) preview_reset(p);
 p->elapsed+=min((int)ms,250);
 const int dx[]={0,1,0,-1},dy[]={-1,0,1,0};
 while(p->elapsed>=100) {
  p->elapsed-=100;Cell head=p->body[0];
  bool inside=head.x>=0 && head.x<p->cols && head.y>=0 && head.y<p->rows;
  if(inside) p->entered=true;
  if(p->entered && !inside) p->exiting=true;
  if(inside && !p->exiting && --p->until_turn<=0) {
   if(rng(p)%3) p->direction=(Direction)((p->direction+(rng(p)%2?1:3))%4);
   p->until_turn=5+(int)(rng(p)%12);
  }
  for(int i=17;i>0;i--) p->body[i]=p->body[i-1];
  p->body[0]=(Cell){head.x+dx[p->direction],head.y+dy[p->direction]};
  Cell tail=p->body[17];
  if(p->exiting && (tail.x<0 || tail.x>=p->cols || tail.y<0 || tail.y>=p->rows)) preview_reset(p);
 }
}
static void dots(Canvas c,const Color p[COLOR_COUNT]) {
 int spacing=max(6,min(c.width,c.height)/20),size=max(1,min(c.width,c.height)/200);
 Color bg=p[COLOR_BACKGROUND],fg=p[COLOR_TEXT];
 Color dot={(bg.r*3+fg.r)/4,(bg.g*3+fg.g)/4,(bg.b*3+fg.b)/4};
 for(int y=spacing/2;y<c.height;y+=spacing) for(int x=spacing/2;x<c.width;x+=spacing) fill(c,x,y,size,size,dot);
}
static void background(const App *a,Canvas c,const Color p[COLOR_COUNT],bool preview) {
 int w=c.width,h=c.height;fill(c,0,0,w,h,p[COLOR_BACKGROUND]);
 int tile=max(2,min(w,h)/60);
 if(a->settings.background==1) for(int y=0;y<h;y+=tile) for(int x=(y/tile%2)?0:tile;x<w;x+=tile*2) fill(c,x,y,tile,tile,p[COLOR_PATTERN]);
 if(!preview && a->settings.background==2) dots(c,p);
 if(preview) {
  int cols=a->preview.cols,rows=a->preview.rows;
  int size=max(3,min(w/cols,h/rows));int ox=(w-cols*size)/2,oy=(h-rows*size)/2;
  bool appearance=a->screen==GRAPHICS || a->screen==COLORS || a->screen==RGB;
  if(appearance) {
   if(a->settings.grid) for(int y=0;y<rows;y++) for(int x=0;x<cols;x++) fill(c,ox+x*size,oy+y*size,size-1,size-1,p[COLOR_GRID]);
  }
  /* The appearance preview grid must not paint over the chosen backdrop. */
  if(a->settings.background==2) dots(c,p);
  if(appearance) {
   fill(c,ox+(cols*34/40)*size+1,oy+(rows*17/24)*size+1,size-2,size-2,p[COLOR_FOOD]);
   fill(c,0,0,w,2,p[COLOR_FRAME]);fill(c,0,h-2,w,2,p[COLOR_FRAME]);
   fill(c,0,0,2,h,p[COLOR_FRAME]);fill(c,w-2,0,2,h,p[COLOR_FRAME]);
  }

  for(int i=17;i>=0;i--) visual_segment(c,ox+a->preview.body[i].x*size,oy+a->preview.body[i].y*size,size,a->settings.style,i==0,p,i);
 }
}
/* Every renderer receives a clipped viewport. Device adapters only report its size. */
typedef struct {Canvas target;} Clip;
static void clipped(void *ctx,int x,int y,int w,int h,Color color) {
 Clip *clip=ctx;Canvas c=clip->target;
 int right=min(c.width,x+w),bottom=min(c.height,y+h);x=max(0,x);y=max(0,y);
 if(right>x && bottom>y) c.rect(c.context,x,y,right-x,bottom-y,color);
}
static void protected_text(Canvas c,int x,int y,int right,const char *s,int font,Color color,const Color p[COLOR_COUNT]) {
 int width=min(right-x,(int)strlen(s)*advance(font));
 fill(c,x-2,y-2,width+4,font+4,p[COLOR_BACKGROUND]);
 fit(c,x,y,right,s,font,color,p[COLOR_SHADOW]);
}
static void wrapped(Canvas c,int x,int y,int right,const char *s,int font,int lines,const Color p[COLOR_COUNT]) {
 int cap=max(1,(right-x)/advance(font));
 for(int line=0;*s && line<lines;line++) {
  int n=min((int)strlen(s),cap);if(s[n] && n>0) {int cut=n;while(cut>0 && s[cut]!=' ')cut--;if(cut>0)n=cut;}
  char text[128];snprintf(text,sizeof(text),"%.*s",min(n,127),s);
  protected_text(c,x,y+line*(font+3),right,text,font,p[COLOR_MUTED],p);
  s+=n;while(*s==' ')s++;
 }
}
static void render_game(const App *a,Canvas c,const Color p[COLOR_COUNT],UiLayout l) {
 int w=c.width,h=c.height,pad=l.pad,font=l.unit;const Snake *s=&a->snake;
 bool wide=w*10>=h*13;
 int board_w=wide?w*3/5-2*pad:w-2*pad;
 int board_h=wide?h-2*pad-2*font:h*3/5-2*pad-2*font;
 int cell=max(1,min(board_w/s->rules.width,board_h/s->rules.height));
 int ox=pad+(board_w-cell*s->rules.width)/2,oy=pad+2*font+(board_h-cell*s->rules.height)/2;
 fill(c,ox-2,oy-2,cell*s->rules.width+4,cell*s->rules.height+4,p[COLOR_FRAME]);
 fill(c,ox,oy,cell*s->rules.width,cell*s->rules.height,p[COLOR_BACKGROUND]);
 if(a->settings.grid) for(int y=0;y<s->rules.height;y++) for(int x=0;x<s->rules.width;x++) fill(c,ox+x*cell,oy+y*cell,cell-1,cell-1,p[COLOR_GRID]);
 if(s->state!=WON) fill(c,ox+s->food.x*cell+1,oy+s->food.y*cell+1,max(1,cell-2),max(1,cell-2),p[COLOR_FOOD]);
 for(int i=s->length-1;i>=0;i--) visual_segment(c,ox+s->body[i].x*cell,oy+s->body[i].y*cell,cell,a->settings.style,i==0,p,i);
 fit(c,pad,pad,w-pad,modes[a->mode],font,p[COLOR_TEXT],p[COLOR_SHADOW]);
 char lines[8][64];snprintf(lines[0],64,"SCORE %d",a->points);snprintf(lines[1],64,"FOOD %d",s->score);
 snprintf(lines[2],64,"TIME %u.%u",a->run_ms/1000,(a->run_ms/100)%10);
 snprintf(lines[3],64,"SPEED %d",1000/snake_interval(s)*(a->boosting?2:1));
 if(a->mode==SPRINT || a->mode==MARATHON) snprintf(lines[4],64,"GOAL %d",a->mode==SPRINT?40:150);else snprintf(lines[4],64,"%s",s->rules.wrap?"WRAP ON":"WALLS ON");
 snprintf(lines[5],64,"COMBO %d",a->combo_ms?a->combo:0);snprintf(lines[6],64,"%s",a->boosting?"BOOST":"");
 char pause[32];controls_action_name(a,controls_device(a),CONTROL_PAUSE,pause,sizeof(pause));snprintf(lines[7],64,"PAUSE: %s",pause);
 int top=wide?pad+2*font:oy+cell*s->rules.height+pad;
 int row=max(font+2,(h-top-pad)/(wide?8:4));
 for(int i=0;i<8;i++) {
  int x=wide?w*3/5:pad+(i%2)*(w/2),y=top+(wide?i:i/2)*row;
  int right=wide?w-pad:min(w-pad,x+w/2-pad);
  fit(c,x,y,right,lines[i],font,p[COLOR_TEXT],p[COLOR_SHADOW]);
 }
}
typedef struct {Canvas target;int y;} Offset;
static void translated(void *context,int x,int y,int w,int h,Color color) {
 Offset *o=context;int top=max(0,y),bottom=min(o->target.height-o->y,y+h);
 if(bottom>top) fill(o->target,x,top+o->y,w,bottom-top,color);
}
static void check_line(Canvas c,int x,int y,int dx,int dy,int thickness,Color color) {
 int steps=max(dx,dy<0?-dy:dy);
 for(int i=0;i<=steps;i++) fill(c,x+dx*i/steps,y+dy*i/steps,thickness,thickness,color);
}
static void checkmark(Canvas c,int x,int y,int size,Color color) {
 int tip=size/3,low=size-2,thickness=max(1,size/6);
 check_line(c,x,y+size/2,tip,low-size/2,thickness,color);
 check_line(c,x+tip,y+low,size-tip-thickness,-low,thickness,color);
}
void ui_draw(const App *a,Canvas target) {
 if(target.width<=0) target.width=400;
 if(target.height<=0) target.height=240;
 Clip clip={target};Canvas c={&clip,clipped,target.width,target.height};
 MenuPage page;ui_page(a,&page);Color colors[COLOR_COUNT];visual_colors(&a->settings,colors);const Color *p=colors;
 UiLayout l=ui_layout_app(a,c.width,c.height,&page);
 bool game=a->screen==PLAY || a->screen==PAUSED || a->screen==RESULT;
 background(a,c,p,!game);
 if(game) {
  Offset offset={c,l.inset_top};Canvas content={&offset,translated,c.width,max(1,c.height-l.inset_top-l.inset_bottom)};
  /* Translation clips to the content viewport; the FPS band is separate. */
  offset.target.height=c.height-l.inset_bottom;
  render_game(a,content,p,l);
 }
 if(a->screen==PLAY) goto fps;
 int font=l.unit,pad=l.pad,w=c.width,h=c.height;
 bool centered=a->screen==MENU || a->screen==PAUSED || a->screen==RESULT;
 if(centered) {
  int x=max(pad,(w-(int)strlen(page.title)*advance(font))/2);
  protected_text(c,x,pad+l.inset_top,w-pad,page.title,font,p[COLOR_MUTED],p);
 } else protected_text(c,pad,pad+l.inset_top,w-pad,page.title?page.title:"",font,p[COLOR_MUTED],p);
 int first=l.first,visible=l.visible;
 /* Keep the preset row pinned above the scrollable list of color roles. */
 bool pinned=a->screen==COLORS && first>0 && visible>1;
 if(pinned) {visible=max(2,visible);first=max(1,a->selected-visible+2);}
 for(int slot=0;slot<visible;slot++) {
  int i=pinned?(slot==0?0:first+slot-1):first+slot;
  if(l.pinned_bottom && slot>=visible-l.pinned_bottom) i=page.count-l.pinned_bottom+slot-(visible-l.pinned_bottom);
  if(i>=page.count) break;
  const MenuItem *item=&page.items[i];bool selected=i==a->selected;
  int y=l.top+slot*l.row;
  if(l.pinned_bottom && slot>=visible-l.pinned_bottom) y=l.bottom-(visible-slot)*l.row;
  if(centered && page.count*l.row<l.bottom-l.top) y+=(l.bottom-l.top-page.count*l.row)/2;
  Color color=selected?p[COLOR_TEXT]:p[COLOR_MUTED];
  bool action_row=l.pinned_bottom && i>=page.count-l.pinned_bottom;
  int label_x=(centered || action_row)?max(pad+font,(w-(int)strlen(item->label)*advance(font))/2):l.label_x;
  int right=w-pad-font;
  if(*item->value && !l.stacked) right=max(label_x,right-((int)strlen(item->value)+3)*advance(font));
  if(item->key==LINK_START_CUSTOM) {
   Color border=selected?p[COLOR_SELECTOR]:p[COLOR_FRAME];
   fill(c,pad,y-3,w-2*pad,font+6,border);fill(c,pad+1,y-2,w-2*pad-2,font+4,p[COLOR_BACKGROUND]);
  }
  protected_text(c,label_x,y,right,item->label,font,color,p);
  if(selected) fill(c,label_x-font,y,max(2,font/2),font,p[COLOR_SELECTOR]);
  if(item->swatch_row) {
   int size=font,gap=max(2,font/3),total=PALETTE_COUNT*size+(PALETTE_COUNT-1)*gap;
   int sx=(w-total)/2,sy=y+(l.stacked?font+4:0);
   if(!l.stacked) sx=max(sx,label_x+(int)strlen(item->label)*advance(font)+font);
   sx=min(sx,w-pad-2*font-total);
   fill(c,sx-2,sy-2,total+4,font+4,p[COLOR_BACKGROUND]);
   fill(c,w-pad-font-2,sy-2,font+4,font+4,p[COLOR_BACKGROUND]);
   if(item->has_swatches) for(int color=0;color<PALETTE_COUNT;color++) {
    int xx=sx+color*(size+gap);fill(c,xx,sy,size,size,p[COLOR_MUTED]);fill(c,xx+1,sy+1,max(1,size-2),max(1,size-2),item->swatches[color]);
   }
   if(item->checked) checkmark(c,w-pad-font,sy,font,p[COLOR_TEXT]);
  }
  if(*item->value) {
   int vy=y+(l.stacked?font+4:0);
   int vx=l.stacked?label_x:max(label_x,w-pad-font-(int)strlen(item->value)*advance(font));
   protected_text(c,vx,vy,w-pad-font,item->value,font,color,p);
   if(selected && item->kind==ITEM_VALUE) {
    protected_text(c,max(pad,vx-advance(font)),vy,vx,"<",font,p[COLOR_TEXT],p);
    protected_text(c,w-pad-font,vy,w-pad,">",font,p[COLOR_TEXT],p);
   }
  }
 }
 if(first>0) fit(c,w-pad-font,pad+l.inset_top,w-pad,"<",font,p[COLOR_MUTED],p[COLOR_SHADOW]);
 if(first+visible<page.count) fit(c,w-pad-font,l.bottom,w-pad,">",font,p[COLOR_MUTED],p[COLOR_SHADOW]);
 int small=max(5,font*3/5);
 int controls_y=h-pad-2*(small+3)-l.inset_bottom;
 if(page.note) wrapped(c,pad,controls_y-2*(small+3)-4,w-pad,page.note,small,2,p);
 if(a->screen==RGB) {
  /* An exact-color swatch remains visible while changing its RGB components. */
  int size=max(6,font);fill(c,w-pad-size,pad+l.inset_top,size,size,a->settings.palette[a->color_role]);
 }
 char hint[128];controls_help(a,hint,sizeof(hint));
 wrapped(c,pad,controls_y,w-pad,hint,small,2,p);
 fps:
 if(a->settings.show_fps) {
  char value[32];snprintf(value,sizeof(value),"%d FPS",a->fps);
  UiFps f=ui_fps_layout(c.width,c.height,a->settings.ui_scale,a->settings.fps_position,a->fps);
  protected_text(c,f.x,f.y,f.x+f.width,value,f.font,p[COLOR_TEXT],p);
 }
}
