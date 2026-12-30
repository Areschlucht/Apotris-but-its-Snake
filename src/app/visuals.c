#include "visuals.h"
static const Color palettes[][5]={
 {{12,16,28},{23,30,46},{99,240,180},{255,127,116},{220,232,245}},
 {{21,13,35},{39,24,58},{189,154,255},{255,199,112},{243,231,255}},
 {{16,29,29},{30,48,46},{173,220,131},{245,183,96},{222,236,199}},
 {{235,235,225},{211,214,201},{39,82,72},{168,58,59},{36,47,49}},
 {{9,4,20},{33,16,66},{247,6,207},{0,255,204},{255,238,180}},
 {{15,40,15},{32,65,32},{139,172,15},{202,220,159},{155,188,15}},
 {{40,42,50},{40,42,50},{228,110,88},{232,188,115},{241,232,209}}
};
static Color blend(Color a,Color b,int amount) {
 return (Color){(a.r*(100-amount)+b.r*amount)/100,(a.g*(100-amount)+b.g*amount)/100,(a.b*(100-amount)+b.b*amount)/100};
}
void visual_apply_palette(Settings *s) {
 Color bg=s->palette[PALETTE_BACKGROUND],snake=s->palette[PALETTE_SNAKE],accent=s->palette[PALETTE_ACCENT],text=s->palette[PALETTE_TEXT];
 Color colors[COLOR_COUNT]={bg,blend(bg,text,3),blend(bg,snake,10),text,snake,accent,accent,blend(bg,snake,65),text,blend(bg,text,65),accent,blend(bg,(Color){0,0,0},50)};
 for(int i=0;i<COLOR_COUNT;i++) s->colors[i]=colors[i];
}
void visual_preset(Settings *s,int preset) {
 if(preset<0 || preset>=PRESET_COUNT) return;
 const Color *p=palettes[preset];s->theme=preset;s->custom_colors=0;s->active_palette_slot=-1;
 s->palette[PALETTE_BACKGROUND]=p[0];s->palette[PALETTE_SNAKE]=p[2];
 s->palette[PALETTE_ACCENT]=p[3];s->palette[PALETTE_TEXT]=p[4];visual_apply_palette(s);
}
void visual_colors(const Settings *s,Color colors[COLOR_COUNT]) {
 for(int i=0;i<COLOR_COUNT;i++) colors[i]=s->colors[i];
}
void visual_segment(Canvas c,int x,int y,int size,int style,bool head,const Color p[COLOR_COUNT],int index) {
 int gap=size>=5?1:0,inside=size>=5?2:1;
 c.rect(c.context,x+gap,y+gap,size-2*gap,size-2*gap,head?p[COLOR_HEAD]:p[COLOR_BODY]);
 if(style==1 && !head && size>2*inside) c.rect(c.context,x+inside,y+inside,size-2*inside,size-2*inside,p[COLOR_BACKGROUND]);
 if(style==2 && index%2 && size>2*inside) c.rect(c.context,x+inside,y+inside,size-2*inside,size-2*inside,p[COLOR_STRIPE]);
}
