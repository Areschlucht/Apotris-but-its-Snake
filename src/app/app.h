#ifndef APP_H
#define APP_H
#include "snake.h"
typedef struct { unsigned char r,g,b; } Color;
typedef struct { void *context; void (*rect)(void*,int,int,int,int,Color); int width,height; } Canvas;
typedef enum { MENU, PLAY, PAUSED, SETTINGS, RESULT, MODES, GAMEPLAY, GRAPHICS, VIDEO, STATS, COLORS, RGB, CUSTOM_SETUP, PALETTE_SAVE, PALETTE_VIEW, CONTROLS } Screen;
typedef enum { ACT_UP, ACT_RIGHT, ACT_DOWN, ACT_LEFT, ACT_ACCEPT, ACT_BACK, ACT_PAUSE, ACT_RESTART } Action;
typedef enum { CUSTOM, MARATHON, SPRINT, ZEN, MODE_COUNT } Mode;
typedef enum { COLOR_BACKGROUND,COLOR_PATTERN,COLOR_GRID,COLOR_HEAD,COLOR_BODY,COLOR_STRIPE,COLOR_FOOD,COLOR_FRAME,COLOR_TEXT,COLOR_MUTED,COLOR_SELECTOR,COLOR_SHADOW,COLOR_COUNT } ColorRole;
typedef enum { PALETTE_BACKGROUND,PALETTE_SNAKE,PALETTE_ACCENT,PALETTE_TEXT,PALETTE_COUNT } PaletteColor;
#define PALETTE_SLOTS 5
typedef enum { UI_REDESIGNED,UI_CLASSIC,UI_STYLE_COUNT } UiStyle;
typedef enum { FPS_TOP_LEFT,FPS_TOP_RIGHT,FPS_BOTTOM_LEFT,FPS_BOTTOM_RIGHT } FpsPosition;
typedef struct { bool occupied; Color colors[PALETTE_COUNT]; } PaletteSlot;
typedef enum { INPUT_KEYBOARD,INPUT_CONTROLLER,INPUT_3DS,INPUT_WII,INPUT_DEVICES } InputDevice;
typedef enum { CONTROL_UP,CONTROL_RIGHT,CONTROL_DOWN,CONTROL_LEFT,CONTROL_CONFIRM,CONTROL_BACK,CONTROL_PAUSE,CONTROL_RESTART,CONTROL_BOOST,CONTROL_RESET_COLORS,CONTROL_RGB_MINUS,CONTROL_RGB_PLUS,CONTROL_RGB_COARSE,CONTROL_COUNT } Control;
#define BINDING_SLOTS 2
#define INPUT_CODES 544
typedef struct {
 Rules rules; int theme,grid,style,best;
 int mode,boost,combos,background,frame,fullscreen,integer_scale,show_fps;
 int high_points[MODE_COUNT],runs,total_food,sprint_ms;
 int ui_scale,ui_style,custom_colors; Color colors[COLOR_COUNT]; Color palette[PALETTE_COUNT];
 int fps_position,active_palette_slot; PaletteSlot slots[PALETTE_SLOTS];
 int bindings[INPUT_DEVICES][CONTROL_COUNT][BINDING_SLOTS];
} Settings;
typedef struct { Cell body[18]; Direction direction; uint32_t random; unsigned elapsed; bool entered,exiting; int until_turn,cols,rows; } PreviewSnake;
typedef struct {
 Settings settings; Snake snake; Screen screen,return_to; int selected;
 unsigned elapsed,run_ms,combo_ms; uint32_t seed; bool dirty,boosting,desktop;
 int mode,points,combo,fps,console_device;
 bool quit_requested,capturing;int control_device,binding_slot,binding_action,binding_notice,last_input_device,controls_revision;
 unsigned capture_ms,recovery_ms[INPUT_DEVICES],nav_ms[INPUT_DEVICES][4];
 bool recovered[INPUT_DEVICES],input_state[INPUT_DEVICES][INPUT_CODES],input_previous[INPUT_DEVICES][INPUT_CODES];
 const char *(*input_name)(void*,int,int);void *input_context;
 PreviewSnake preview; int color_role,digit_value,digit_count,last_saved_slot,palette_overwrite;
 bool appearance_preview;
 int menu_confirm_device,menu_confirm_code,menu_confirm_row;
 Screen menu_confirm_screen;
 unsigned menu_press_ms,menu_release_ms;
} App;
void app_init(App *a,const char *path);
void app_input(App *a,Action action);
void app_tick(App *a,unsigned ms);
void app_draw(App *a,Canvas canvas);
bool app_can_preview(const App *a);
void app_reset_colors(App *a);
void app_digit(App *a,int digit);
void app_color_adjust(App *a,int delta);
void app_boost(App *a,bool held);
bool app_save(App *a,const char *path);
#endif
