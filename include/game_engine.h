#ifndef GAME_ENGINE_H
#define GAME_ENGINE_H

#include "keypad_standalone.h"
#include <stdint.h>
#include <stdbool.h>

typedef enum {
    GAME_NONE = -1,
    GAME_MARIO = 0,
    GAME_SPACE_SHOOTER = 1,
    GAME_PONG = 2,
    GAME_SNAKE = 3,
    GAME_FIGHTER = 4,
    GAME_HILL_CLIMB = 5
} game_t;

typedef enum {
    GAME_PLAYING = 0,
    GAME_PAUSED = 1,
    GAME_OVER = 2,
    GAME_WIN = 3
} game_state_t;

// Fighter game structures
typedef struct {
    int x, y;
    int health;
    int state; // 0: Idle, 1: Move, 2: Punch, 3: Kick, 4: Hit
    int dir;   // 1: Right, -1: Left
    int anim_frame;
} fighter_t;

typedef struct {
    fighter_t player;
    fighter_t enemy;
    game_state_t game_state;
    int timer;
} fighter_game_t;

// Mario game structures
typedef struct {
    int x, y, width, height;
} platform_t;

typedef struct {
    int x, y;
    int vx;
    int min_x, max_x;
} enemy_t;

typedef struct {
    int x, y;
    bool collected;
} coin_t;

typedef struct {
    int level;
    int lives;
    int score;
    int mario_x, mario_y;
    int mario_vx, mario_vy;
    bool mario_jumping;
    game_state_t game_state;
    platform_t platforms[10];
    int platform_count;
    enemy_t enemies[10];
    int enemy_count;
    coin_t coins[10];
    int coin_count;
} mario_game_t;

// Pong game structures
typedef struct {
    int player_y;
    int ai_y;
    int ball_x, ball_y;
    int ball_vx, ball_vy;
    int player_score, ai_score;
    int player_paddle_dir;
    game_state_t game_state;
} pong_game_t;

// Snake game structures
#define MAX_SNAKE_LENGTH 64

typedef struct {
    int snake_x[MAX_SNAKE_LENGTH];
    int snake_y[MAX_SNAKE_LENGTH];
    int snake_length;
    int direction;
    int food_x, food_y;
    int score;
    game_state_t game_state;
    int move_timer;
} snake_game_t;

// Hill Climb structures
#define HILL_TERRAIN_LEN 512
#define HILL_MAX_COINS 40
#define HILL_MAX_FUEL 12

#define CAR_JEEP  0
#define CAR_MOTOR 1
#define CAR_MONSTER 2
#define CAR_SPORTS 3
#define CAR_TANK 4
#define CAR_COUNT 5

typedef struct {
    float x, y;
    bool collected;
} hill_item_t;

typedef struct {
    // Terrain
    int terrain[HILL_TERRAIN_LEN];
    
    // Car physics
    float pos_x, pos_y;       // world position (car center)
    float speed_x, speed_y;   // velocity
    float angle, ang_vel;     // pitch (rad), angular vel (rad/frame)
    float rear_wheel_y, front_wheel_y;  // wheel contact Y positions
    
    // Control
    float throttle;           // 0..1 accelerator
    bool braking, reversing;
    
    // Aggressive physics
    float wheelie_angle;      // extra nose-up from acceleration
    float sus_compress;       // 0-1 suspension compression
    float landing_impact;     // last landing force
    int   speed_phase;        // speed line animation timer
    
    // State
    bool airborne;
    int jump_cooldown;
    int distance, coins_collected, fuel;
    int car_type;
    
    // Mode selection
    bool selecting_car;
    bool selecting_mode;
    int car_select_idx;
    int mode_select_idx;
    int challenge_type;
    
    // Challenge state
    int challenge_target;
    int challenge_progress;
    int challenge_frames;
    int challenge_time_limit;  // 0 = unlimited
    
    // Items on track
    hill_item_t coins[HILL_MAX_COINS];
    int coin_count;
    hill_item_t fuel_cans[HILL_MAX_FUEL];
    int fuel_count;
    
    // Best distance & terrain seed
    int best_distance;
    int terrain_seed;
    
    game_state_t game_state;
} hill_climb_game_t;

// Space shooter structures
#define MAX_BULLETS 10

typedef struct {
    int x, y;
    bool active;
} bullet_t;

typedef struct {
    int x, y;
    int vx;
    bool active;
} space_enemy_t;

typedef struct {
    int lives;
    int score;
    int player_x, player_y;
    game_state_t game_state;
    bullet_t bullets[MAX_BULLETS];
    space_enemy_t enemies[20];
    int enemy_count;
} space_shooter_game_t;

// Game engine functions
void game_engine_init(void);
void game_engine_start(game_t game);
void game_engine_stop(void);
void game_engine_update(void);
void game_engine_render(void);
void game_engine_handle_input(btn_key_t key);

bool game_engine_is_running(void);
game_t game_engine_get_current_game(void);

// Mario game functions
void mario_game_init(void);
void mario_game_update(void);
void mario_game_render(void);
void mario_game_handle_input(btn_key_t key);

// Space shooter game functions
void space_shooter_game_init(void);
void space_shooter_game_update(void);
void space_shooter_game_render(void);
void space_shooter_game_handle_input(btn_key_t key);

// Pong game functions
void pong_game_init(void);
void pong_game_update(void);
void pong_game_render(void);
void pong_game_handle_input(btn_key_t key);

// Snake game functions
void snake_game_init(void);
void snake_game_update(void);
void snake_game_render(void);
void snake_game_handle_input(btn_key_t key);

// Fighter game functions
void fighter_game_init(void);
void fighter_game_update(void);
void fighter_game_render(void);
void fighter_game_handle_input(btn_key_t key);

// Hill Climb game functions
void hill_climb_game_init(void);
void hill_climb_game_update(void);
void hill_climb_game_render(void);
void hill_climb_game_handle_input(btn_key_t key);

#endif // GAME_ENGINE_H
