#ifndef VISUALS_H
#define VISUALS_H
#include "app.h"
#define PRESET_COUNT 7
void visual_apply_palette(Settings *s);
void visual_preset(Settings *s,int preset);
void visual_colors(const Settings *s,Color colors[COLOR_COUNT]);
void visual_segment(Canvas c,int x,int y,int size,int style,bool head,const Color colors[COLOR_COUNT],int index);
#endif
