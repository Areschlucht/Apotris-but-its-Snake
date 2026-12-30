#ifndef CONTROLS_H
#define CONTROLS_H
#include "app.h"
#include <stddef.h>
void controls_defaults(Settings *s,int device);
bool controls_code_valid(int device,int code);
bool controls_valid(const int bindings[CONTROL_COUNT][BINDING_SLOTS],int device);
int controls_device(const App *a);
int controls_bank(const App *a);
int controls_lookup(const App *a,int device,int code);
int controls_bind(App *a,int device,int action,int slot,int code);
void controls_set_state(App *a,int device,const bool *held,size_t count);
void controls_update(App *a,unsigned ms);
void controls_tick(App *a,unsigned ms);
void controls_reset(App *a,int device);
void controls_name(const App *a,int device,int code,char *text,size_t size);
void controls_action_name(const App *a,int device,int action,char *text,size_t size);
const char *controls_preview_hint(const App *a);
void controls_help(const App *a,char *text,size_t size);
#endif
