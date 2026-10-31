#ifndef SNAKE_H
#define SNAKE_H
#include <stdbool.h>
#include <stdint.h>
#define SNAKE_MAX 900
typedef struct { int x,y; } Cell;
typedef enum { UP, RIGHT, DOWN, LEFT } Direction;
typedef enum { RUNNING, DEAD, WON } GameState;
typedef struct { int width,height,speed; bool wrap,accelerate; bool harmless; } Rules;
typedef struct {
 Rules rules; Cell body[SNAKE_MAX],food; int length,score;
 Direction direction,queue[2]; int queued; GameState state;
 uint32_t random;
} Snake;
bool snake_init(Snake *s, Rules rules, uint32_t seed);
bool snake_turn(Snake *s, Direction d);
bool snake_step(Snake *s); /* true when food was eaten */
int snake_interval(const Snake *s);
#endif
