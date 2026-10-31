#include "snake.h"
#include <string.h>
static bool same(Cell a,Cell b) { return a.x==b.x && a.y==b.y; }
static uint32_t random_next(Snake *s) {
 uint32_t x=s->random; x^=x<<13; x^=x>>17; x^=x<<5; return s->random=x;
}
static void food(Snake *s) {
 /* Reservoir sampling counts unique free cells even when Zen overlaps itself. */
 int available=0;
 for(int y=0;y<s->rules.height;y++) for(int x=0;x<s->rules.width;x++) {
  Cell c={x,y}; bool occupied=false;
  for(int i=0;i<s->length;i++) if(same(c,s->body[i])) { occupied=true; break; }
  if(!occupied && random_next(s)%(uint32_t)(++available)==0) s->food=c;
 }
 if(!available) s->state=WON;
}
bool snake_init(Snake *s,Rules r,uint32_t seed) {
 if(r.width<6 || r.height<6 || r.width>30 || r.height>30 || r.speed<1 || r.speed>20) return false;
 memset(s,0,sizeof(*s)); s->rules=r; s->random=seed?seed:1;
 s->length=3; s->direction=RIGHT; s->state=RUNNING;
 for(int i=0;i<3;i++) s->body[i]=(Cell){r.width/2-i,r.height/2};
 food(s); return true;
}
bool snake_turn(Snake *s, Direction d) {
 if(s->state!=RUNNING || s->queued==2 || d<UP || d>LEFT) return false;
 Direction last=s->queued?s->queue[s->queued-1]:s->direction;
 if(d==last || (d+2)%4==last) return false;
 s->queue[s->queued++]=d; return true;
}
bool snake_step(Snake *s) {
 if(s->state!=RUNNING) return false;
 if(s->queued) { s->direction=s->queue[0]; s->queue[0]=s->queue[1]; s->queued--; }
 static const int dx[]={0,1,0,-1},dy[]={-1,0,1,0};
 Cell h={s->body[0].x+dx[s->direction],s->body[0].y+dy[s->direction]};
 if(s->rules.wrap) { h.x=(h.x+s->rules.width)%s->rules.width; h.y=(h.y+s->rules.height)%s->rules.height; }
 else if(h.x<0 || h.y<0 || h.x>=s->rules.width || h.y>=s->rules.height) { s->state=DEAD; return false; }
 bool eat=same(h,s->food);
 /* The tail vacates this tick unless the snake grows. */
 for(int i=0;!s->rules.harmless && i<s->length-(eat?0:1);i++) if(same(h,s->body[i])) { s->state=DEAD; return false; }
 if(eat) { if(s->length<SNAKE_MAX) s->length++; s->score++; }
 for(int i=s->length-1;i>0;i--) s->body[i]=s->body[i-1];
 s->body[0]=h;
 if(eat) food(s);
 return eat;
}
int snake_interval(const Snake *s) {
 int speed=s->rules.speed+(s->rules.accelerate?s->score/5:0);
 if(speed>25) speed=25;
 return 1000/speed;
}
