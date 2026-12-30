#ifndef UI_H
#define UI_H
#include "app.h"
#define MENU_MAX 18
typedef enum { ITEM_LINK,ITEM_VALUE,ITEM_BACK } ItemKind;
typedef struct { const char *label; char value[48]; int key; ItemKind kind; bool swatch_row,has_swatches,checked; Color swatches[PALETTE_COUNT]; } MenuItem;
typedef struct { const char *title,*note; MenuItem items[MENU_MAX]; int count,pinned_bottom; } MenuPage;
typedef enum {
 OPT_SPEED,OPT_WIDTH,OPT_HEIGHT,OPT_WRAP,OPT_SELF_OVERLAP,OPT_ACCEL,OPT_BOOST,OPT_COMBOS,
 OPT_GRID,OPT_STYLE,OPT_BACKGROUND,OPT_FULLSCREEN,OPT_INTEGER,OPT_FPS,OPT_UI_SCALE,
 OPT_CONTROL_DEVICE,OPT_BINDING_SLOT,OPT_FPS_POSITION,OPT_PRESET,OPT_RED,OPT_GREEN,OPT_BLUE,OPT_UI_STYLE,
 LINK_GAMEPLAY=50,LINK_GRAPHICS,LINK_COLORS,LINK_VIDEO,LINK_BACK,
 LINK_START_CUSTOM,LINK_SAVE_PALETTE,LINK_VIEW_PALETTES,LINK_CONTROLS,LINK_RESET_CONTROLS,
 LINK_BINDING=200,
 LINK_ROLE=100
} MenuKey;
typedef struct { int width,height,pad,unit,row,top,bottom,visible,first,label_x,value_right; bool stacked; int pinned_bottom,inset_top,inset_bottom; } UiLayout;
void ui_page(const App *a,MenuPage *page);
UiLayout ui_layout(int width,int height,int scale,int selected,const MenuPage *page);
typedef struct { int x,y,width,height,font; } UiFps;
UiFps ui_fps_layout(int width,int height,int scale,int position,int fps);
UiLayout ui_layout_app(const App *a,int width,int height,const MenuPage *page);
void ui_draw(const App *a,Canvas c);
void ui_preview_resize(App *a,int width,int height);
void ui_preview_tick(App *a,unsigned ms);
#endif
