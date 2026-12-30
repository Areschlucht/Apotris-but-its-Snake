#include "controls.h"
#include <stdio.h>
#include <string.h>
#include <ctype.h>
/* Stable SDL scancodes/controller codes, and libctru HID bit indices.
   Controller axis directions use 32 + axis*2 + positive. Mouse: 512 + button-1. */
static const int defaults[INPUT_DEVICES][CONTROL_COUNT][BINDING_SLOTS]={
 {{82,26},{79,7},{81,22},{80,4},{40,44},{41,42},{19,-1},{21,-1},{225,229},{62,-1},{78,-1},{75,-1},{225,229}},
 {{11,34},{14,33},{12,35},{13,32},{0,-1},{1,4},{6,-1},{2,-1},{10,-1},{3,-1},{9,-1},{10,-1},{41,-1}},
 {{6,30},{4,28},{7,31},{5,29},{0,-1},{1,-1},{3,-1},{10,-1},{8,-1},{11,-1},{9,-1},{8,-1},{10,-1}},
 {{3,32},{1,33},{2,34},{0,35},{7,36},{6,37},{8,42},{4,38},{5,46},{9,39},{4,44},{5,45},{8,47}}
};
/* Normal menus, gameplay, pause, results, RGB editor. */
static const unsigned contexts[CONTROL_COUNT]={31,31,31,31,29,31,6,10,2,29,16,16,16};
static unsigned context(const App *a) {return a->screen==PLAY?2:a->screen==PAUSED?4:a->screen==RESULT?8:a->screen==RGB?16:1;}
void controls_defaults(Settings *s,int device) {if(device>=0 && device<INPUT_DEVICES) memcpy(s->bindings[device],defaults[device],sizeof(defaults[device]));}
bool controls_code_valid(int device,int code) {
 if(device==INPUT_KEYBOARD) return code>0 && code<INPUT_CODES && code!=102; /* power */
 if(device==INPUT_CONTROLLER) return (code>=0 && code<=20 && code!=5) || (code>=32 && code<44); /* system Guide reserved */
 if(device==INPUT_WII) return (code>=0 && code<10) || (code>=32 && code<=39) || (code>=42 && code<=47);
 if(device==INPUT_3DS) {
  static const int keys[]={0,1,2,3,4,5,6,7,8,9,10,11,14,15,20,24,25,26,27,28,29,30,31};
  for(unsigned i=0;i<sizeof(keys)/sizeof(keys[0]);i++) if(code==keys[i]) return true;
 }
 return false;
}
bool controls_valid(const int b[CONTROL_COUNT][BINDING_SLOTS],int device) {
 for(int i=0;i<CONTROL_COUNT;i++) {
  if(b[i][0]<0 && b[i][1]<0) return false;
  for(int slot=0;slot<BINDING_SLOTS;slot++) {
   int code=b[i][slot];if(code==-1) continue;if(!controls_code_valid(device,code)) return false;
   for(int j=0;j<i;j++) if(contexts[i]&contexts[j]) for(int k=0;k<BINDING_SLOTS;k++) if(code==b[j][k]) return false;
  }
 }
 return true;
}
int controls_bank(const App *a) {return a->desktop?a->control_device:a->console_device;}
int controls_device(const App *a) {return a->desktop?(a->last_input_device==INPUT_CONTROLLER?INPUT_CONTROLLER:INPUT_KEYBOARD):a->console_device;}
int controls_lookup(const App *a,int device,int code) {
 if(!controls_code_valid(device,code)) return -1;
 for(int action=0;action<CONTROL_COUNT;action++) if(contexts[action]&context(a)) for(int slot=0;slot<BINDING_SLOTS;slot++) if(a->settings.bindings[device][action][slot]==code) return action;
 return -1;
}
int controls_bind(App *a,int device,int action,int slot,int code) {
 if(device<0 || device>=INPUT_DEVICES || action<0 || action>=CONTROL_COUNT || slot<0 || slot>=BINDING_SLOTS || !controls_code_valid(device,code)) return 0;
 int (*b)[BINDING_SLOTS]=a->settings.bindings[device];int old=b[action][slot];bool conflict=false;
 for(int i=0;i<CONTROL_COUNT;i++) if(i!=action && (contexts[i]&contexts[action])) for(int j=0;j<BINDING_SLOTS;j++) if(b[i][j]==code) conflict=true;
 if(old==code) return 1;
 bool borrowed=false;
 if(conflict) {
  if(old<0) {old=b[action][1-slot];if(old<0) return 0;borrowed=true;}
  /* A transposition preserves all context-sharing relationships, including
     a button intentionally shared between boost and the RGB editor. */
  for(int i=0;i<CONTROL_COUNT;i++) for(int j=0;j<BINDING_SLOTS;j++) {
   if(b[i][j]==old) b[i][j]=code;else if(b[i][j]==code) b[i][j]=old;
  }
  if(borrowed) b[action][1-slot]=-1;
 }
 b[action][slot]=code;a->dirty=true;a->controls_revision++;return conflict?2:1;
}
void controls_reset(App *a,int device) {
 controls_defaults(&a->settings,device);a->capturing=false;a->capture_ms=0;a->binding_notice=4;
 a->dirty=true;a->controls_revision++;
}
void controls_set_state(App *a,int device,const bool *held,size_t count) {
 if(device<0 || device>=INPUT_DEVICES) return;
 if(count>INPUT_CODES) count=INPUT_CODES;
 memset(a->input_state[device],0,sizeof(a->input_state[device]));
 if(held) memcpy(a->input_state[device],held,count*sizeof(bool));
}
static bool held_action(const App *a,int device,int action) {
 for(int slot=0;slot<BINDING_SLOTS;slot++) {int code=a->settings.bindings[device][action][slot];if(code>=0 && a->input_state[device][code]) return true;}
 return false;
}
static void activate(App *a,int device,int action) {
 if(a->screen==RGB && (action==CONTROL_LEFT || action==CONTROL_RIGHT) && held_action(a,device,CONTROL_RGB_COARSE)) app_color_adjust(a,action==CONTROL_LEFT?-16:16);
 else if(action>=0 && action<=CONTROL_RESTART) app_input(a,(Action)action);
 else if(action==CONTROL_RESET_COLORS) app_reset_colors(a);
 else if(action==CONTROL_RGB_MINUS) app_color_adjust(a,-16);
 else if(action==CONTROL_RGB_PLUS) app_color_adjust(a,16);
}
static void press(App *a,int device,int code) {
 a->last_input_device=device;
 if(a->capturing) {
  if(device!=controls_bank(a)) return;
  int result=controls_bind(a,device,a->binding_action,a->binding_slot,code);
  if(result) {a->capturing=false;a->capture_ms=0;a->binding_notice=result;}
  else a->binding_notice=5;
  return;
 }
 activate(a,device,controls_lookup(a,device,code));
}
static bool preview_input(const App *a,int device) {
 const bool *held=a->input_state[device];
 switch(device) {
 case INPUT_3DS:return held[2] && !(held[3] && held[8] && held[9]);
 case INPUT_WII:return (held[8] && held[5]) || (held[47] && held[46]);
 case INPUT_CONTROLLER:return held[8];
 default:return held[15]; /* SDL scancode L */
 }
}
const char *controls_preview_hint(const App *a) {
 switch(controls_device(a)) {
 case INPUT_3DS:return "HOLD SELECT TO PREVIEW";
 case INPUT_WII:return "PREVIEW: PLUS + B / ZL + ZR";
 case INPUT_CONTROLLER:return "HOLD R STICK TO PREVIEW";
 default:return "HOLD L TO PREVIEW";
 }
}
void controls_update(App *a,unsigned ms) {
 bool show_preview=false;
 if(app_can_preview(a)) for(int device=0;device<INPUT_DEVICES;device++)
  if((a->desktop?device<=INPUT_CONTROLLER:device==a->console_device) && preview_input(a,device)) {
   show_preview=true;a->last_input_device=device;break;
  }
 if(show_preview || a->appearance_preview) {
  a->appearance_preview=show_preview;
  a->menu_confirm_device=-1;a->menu_release_ms=0;
  memset(a->nav_ms,0,sizeof(a->nav_ms));
  memcpy(a->input_previous,a->input_state,sizeof(a->input_previous));
  return;
 }
 int pending=a->menu_confirm_device;
 if(pending>=0 && !a->input_state[pending][a->menu_confirm_code]) {
  a->menu_confirm_device=-1;
  if(!a->capturing && a->screen==a->menu_confirm_screen && a->selected==a->menu_confirm_row) {
   app_input(a,ACT_ACCEPT);
   a->menu_release_ms=70;
  }
 }
 bool capture_consumed=false;
 for(int device=0;device<INPUT_DEVICES;device++) {
  bool *s=a->input_state[device];
  bool recovery=device==INPUT_KEYBOARD?(s[66]&&s[67]):device==INPUT_CONTROLLER?(s[9]&&s[10]&&s[6]&&s[4]):device==INPUT_WII?((s[8]&&s[9]&&s[6]&&s[7]) || (s[42]&&s[43]&&s[44]&&s[45])):(s[9]&&s[8]&&s[3]&&s[2]);
  if(recovery) {
   if(!a->recovered[device]) {
    a->recovery_ms[device]+=ms>250?250:ms;
    if(a->recovery_ms[device]>=2000) {controls_reset(a,device);a->recovered[device]=true;if(a->screen==PLAY) {a->screen=PAUSED;a->selected=0;}}
   }
  } else {a->recovery_ms[device]=0;a->recovered[device]=false;}
  for(int code=0;code<INPUT_CODES;code++) {
   if(!recovery && !capture_consumed && s[code] && !a->input_previous[device][code]) {
    bool capturing=a->capturing;
    if(!capturing && a->settings.ui_style==UI_REDESIGNED && a->screen!=PLAY &&
       controls_lookup(a,device,code)==CONTROL_CONFIRM) {
     if(a->menu_confirm_device<0) {
      a->last_input_device=device;a->menu_confirm_device=device;a->menu_confirm_code=code;
      a->menu_confirm_screen=a->screen;a->menu_confirm_row=a->selected;a->menu_press_ms=0;
     }
    } else {
     press(a,device,code);
     if(capturing && device==controls_bank(a)) capture_consumed=true;
    }
   }
   a->input_previous[device][code]=s[code];
  }
  for(int direction=0;direction<4;direction++) {
   if(recovery || capture_consumed || a->screen==PLAY || a->capturing || !held_action(a,device,direction)) {a->nav_ms[device][direction]=0;continue;}
   unsigned before=a->nav_ms[device][direction];a->nav_ms[device][direction]+=ms>250?250:ms;
   unsigned after=a->nav_ms[device][direction];
   if(after>=350 && (before<350 || (after-350)/90!=(before-350)/90)) activate(a,device,direction);
  }
 }
 bool boost=false;for(int device=0;device<INPUT_DEVICES;device++) if(!a->recovered[device] && a->recovery_ms[device]==0) boost=boost||held_action(a,device,CONTROL_BOOST);
 app_boost(a,boost);
}
void controls_tick(App *a,unsigned ms) {
 if(a->menu_confirm_device>=0 && a->menu_press_ms<60) a->menu_press_ms+=ms>60?60:ms;
 a->menu_release_ms=ms>=a->menu_release_ms?0:a->menu_release_ms-ms;
 if(a->capturing) {if(ms>=a->capture_ms) {a->capturing=false;a->capture_ms=0;a->binding_notice=3;}else a->capture_ms-=ms;}
}
void controls_name(const App *a,int device,int code,char *text,size_t size) {
 if(code<0) {snprintf(text,size,"--");return;}
 const char *name=NULL;
 if(device==INPUT_WII) {
  static const char *keys[48]={[0]="REMOTE UP",[1]="REMOTE DOWN",[2]="REMOTE LEFT",[3]="REMOTE RIGHT",[4]="REMOTE A",[5]="REMOTE B",[6]="REMOTE 1",[7]="REMOTE 2",[8]="REMOTE PLUS",[9]="REMOTE MINUS",[32]="CLASSIC UP",[33]="CLASSIC RIGHT",[34]="CLASSIC DOWN",[35]="CLASSIC LEFT",[36]="CLASSIC A",[37]="CLASSIC B",[38]="CLASSIC X",[39]="CLASSIC Y",[42]="CLASSIC PLUS",[43]="CLASSIC MINUS",[44]="CLASSIC L",[45]="CLASSIC R",[46]="CLASSIC ZR",[47]="CLASSIC ZL"};
  if(code<48) name=keys[code];
 } else
 if(device==INPUT_3DS) {
  static const char *keys[32]={[0]="A",[1]="B",[2]="SELECT",[3]="START",[4]="D-PAD RIGHT",[5]="D-PAD LEFT",[6]="D-PAD UP",[7]="D-PAD DOWN",[8]="R",[9]="L",[10]="X",[11]="Y",[14]="ZL",[15]="ZR",[20]="TOUCH",[24]="C-STICK RIGHT",[25]="C-STICK LEFT",[26]="C-STICK UP",[27]="C-STICK DOWN",[28]="C-PAD RIGHT",[29]="C-PAD LEFT",[30]="C-PAD UP",[31]="C-PAD DOWN"};
  if(code<32) name=keys[code];
 } else if(device==INPUT_CONTROLLER) {
  static const char *buttons[]={"A","B","X","Y","BACK","GUIDE","START","L STICK CLICK","R STICK CLICK","LB","RB","D-PAD UP","D-PAD DOWN","D-PAD LEFT","D-PAD RIGHT","MISC","PADDLE 1","PADDLE 2","PADDLE 3","PADDLE 4","TOUCHPAD"};
  static const char *axes[]={"L STICK LEFT","L STICK RIGHT","L STICK UP","L STICK DOWN","R STICK LEFT","R STICK RIGHT","R STICK UP","R STICK DOWN","L TRIGGER -","L TRIGGER","R TRIGGER -","R TRIGGER"};
  if(code<21) name=buttons[code];else if(code>=32 && code<44) name=axes[code-32];
 } else {
  if(code>=4 && code<=29) {snprintf(text,size,"%c",'A'+code-4);return;}
  if(code>=30 && code<=39) {snprintf(text,size,"%d",code==39?0:code-29);return;}
  if(code>=58 && code<=69) {snprintf(text,size,"F%d",code-57);return;}
  if(code>=512) {
   static const char *mouse[]={"MOUSE LEFT","MOUSE MIDDLE","MOUSE RIGHT","MOUSE X1","MOUSE X2"};
   if(code<517) snprintf(text,size,"%s",mouse[code-512]);else snprintf(text,size,"MOUSE %d",code-511);return;
  }
  switch(code) {
   case 40:name="ENTER";break;case 41:name="ESC";break;case 42:name="BACKSPACE";break;case 44:name="SPACE";break;
   case 45:name="MINUS";break;case 46:name="EQUALS";break;case 47:name="LEFT BRACKET";break;case 48:name="RIGHT BRACKET";break;case 49:name="BACKSLASH";break;
   case 50:name="HASH";break;case 51:name="SEMICOLON";break;case 52:name="QUOTE";break;case 53:name="BACKTICK";break;case 54:name="COMMA";break;case 55:name="PERIOD";break;case 56:name="SLASH";break;
   case 75:name="PAGE UP";break;case 78:name="PAGE DOWN";break;case 79:name="RIGHT";break;case 80:name="LEFT";break;case 81:name="DOWN";break;case 82:name="UP";break;
   case 84:name="KP DIVIDE";break;case 85:name="KP MULTIPLY";break;case 86:name="KP MINUS";break;case 87:name="KP PLUS";break;case 99:name="KP PERIOD";break;case 103:name="KP EQUALS";break;
   case 225:name="LEFT SHIFT";break;case 229:name="RIGHT SHIFT";break;
  }
  if(!name && a->input_name) name=a->input_name(a->input_context,device,code);
 }
 if(!name || !*name) {snprintf(text,size,"INPUT %d",code);return;}
 size_t i=0;for(;name[i] && i+1<size;i++) {unsigned char ch=(unsigned char)name[i];text[i]=(char)(ch=='_'?' ':toupper(ch));}if(size) text[i]=0;
}
void controls_action_name(const App *a,int device,int action,char *text,size_t size) {
 int code=a->settings.bindings[device][action][0];if(code<0) code=a->settings.bindings[device][action][1];controls_name(a,device,code,text,size);
}
void controls_help(const App *a,char *text,size_t size) {
 char ok[32],back[32];int device=controls_device(a);
 controls_action_name(a,device,CONTROL_CONFIRM,ok,sizeof(ok));controls_action_name(a,device,CONTROL_BACK,back,sizeof(back));
 snprintf(text,size,"SELECT: %s / BACK: %s",ok,back);
}
