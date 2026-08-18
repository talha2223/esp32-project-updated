#include "game_engine.h"
#include "hardware.h"
#include "ssd1306.h"
#include "keypad_standalone.h"
#include "hacker_pet.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "esp_random.h"
#include <string.h>
#include <stdio.h>
#include <math.h>

static const char *TAG = "GAME_ENGINE";

static game_t current_game = GAME_NONE;
static bool game_running = false;
static uint32_t game_tick = 0;
static uint32_t last_update = 0;

// Game state
static mario_game_t mario_game;
static space_shooter_game_t space_game;
static pong_game_t pong_game;
static snake_game_t snake_game;
static fighter_game_t fighter_game;
static hill_climb_game_t hill_climb;

void game_engine_init(void)
{
    current_game = GAME_NONE;
    game_running = false;
    game_tick = 0;
    last_update = 0;
    
    // Initialize game states
    memset(&mario_game, 0, sizeof(mario_game));
    memset(&space_game, 0, sizeof(space_game));
    memset(&pong_game, 0, sizeof(pong_game));
    memset(&snake_game, 0, sizeof(snake_game));
    memset(&fighter_game, 0, sizeof(fighter_game));
    memset(&hill_climb, 0, sizeof(hill_climb));
    
    ESP_LOGI(TAG, "Game engine initialized");
}

void game_engine_start(game_t game)
{
    current_game = game;
    game_running = true;
    game_tick = 0;
    last_update = xTaskGetTickCount() * portTICK_PERIOD_MS;
    
    switch (game) {
        case GAME_MARIO:
            mario_game_init();
            break;
        case GAME_SPACE_SHOOTER:
            space_shooter_game_init();
            break;
        case GAME_PONG:
            pong_game_init();
            break;
        case GAME_SNAKE:
            snake_game_init();
            break;
        case GAME_FIGHTER:
            fighter_game_init();
            break;
        case GAME_HILL_CLIMB:
            hill_climb_game_init();
            break;
        default:
            ESP_LOGE(TAG, "Unknown game: %d", game);
            game_running = false;
            break;
    }
    
    ESP_LOGI(TAG, "Game started: %d", game);
}

void game_engine_stop(void)
{
    game_running = false;
    current_game = GAME_NONE;
    ESP_LOGI(TAG, "Game stopped");
}

void game_engine_update(void)
{
    if (!game_running) return;
    
    uint32_t current_time = xTaskGetTickCount() * portTICK_PERIOD_MS;
    
    // Update at 30 FPS (33ms per frame)
    if (current_time - last_update < 33) return;
    
    last_update = current_time;
    game_tick++;
    
    switch (current_game) {
        case GAME_MARIO:
            mario_game_update();
            break;
        case GAME_SPACE_SHOOTER:
            space_shooter_game_update();
            break;
        case GAME_PONG:
            pong_game_update();
            break;
        case GAME_SNAKE:
            snake_game_update();
            break;
        case GAME_FIGHTER:
            fighter_game_update();
            break;
        case GAME_HILL_CLIMB:
            hill_climb_game_update();
            break;
        default:
            break;
    }
}

void game_engine_render(void)
{
    if (!game_running) return;
    
    switch (current_game) {
        case GAME_MARIO:
            mario_game_render();
            break;
        case GAME_SPACE_SHOOTER:
            space_shooter_game_render();
            break;
        case GAME_PONG:
            pong_game_render();
            break;
        case GAME_SNAKE:
            snake_game_render();
            break;
        case GAME_FIGHTER:
            fighter_game_render();
            break;
        case GAME_HILL_CLIMB:
            hill_climb_game_render();
            break;
        default:
            break;
    }
}

void game_engine_handle_input(btn_key_t key)
{
    if (!game_running) return;
    
    switch (current_game) {
        case GAME_MARIO:
            mario_game_handle_input(key);
            break;
        case GAME_SPACE_SHOOTER:
            space_shooter_game_handle_input(key);
            break;
        case GAME_PONG:
            pong_game_handle_input(key);
            break;
        case GAME_SNAKE:
            snake_game_handle_input(key);
            break;
        case GAME_FIGHTER:
            fighter_game_handle_input(key);
            break;
        case GAME_HILL_CLIMB:
            hill_climb_game_handle_input(key);
            break;
        default:
            break;
    }
}

bool game_engine_is_running(void)
{
    return game_running;
}

game_t game_engine_get_current_game(void)
{
    return current_game;
}

static void draw_centered_string(int y, const char *str, uint8_t size, bool color)
{
    if (!str) return;
    int tx = (128 - (int)strlen(str) * 6 * size) / 2;
    if (tx < 0) tx = 0;
    ssd1306_draw_string(tx, y, str, size, color);
}

// Mario Game Implementation
void mario_game_init(void)
{
    memset(&mario_game, 0, sizeof(mario_game));
    mario_game.level = 1;
    mario_game.lives = 3;
    mario_game.score = 0;
    mario_game.mario_x = 10;
    mario_game.mario_y = 40;
    mario_game.mario_vx = 0;
    mario_game.mario_vy = 0;
    mario_game.mario_jumping = false;
    mario_game.game_state = GAME_PLAYING;
    
    // Generate platforms
    mario_game.platform_count = 5;
    mario_game.platforms[0] = (platform_t){0, 50, 40, 3};
    mario_game.platforms[1] = (platform_t){45, 40, 30, 3};
    mario_game.platforms[2] = (platform_t){80, 30, 40, 3};
    mario_game.platforms[3] = (platform_t){30, 20, 25, 3};
    mario_game.platforms[4] = (platform_t){90, 15, 30, 3};
    
    // Add enemies
    mario_game.enemy_count = 2;
    mario_game.enemies[0] = (enemy_t){50, 35, 1, 45, 55};
    mario_game.enemies[1] = (enemy_t){95, 10, -1, 90, 110};
    
    // Add coins
    mario_game.coin_count = 3;
    mario_game.coins[0] = (coin_t){55, 35, false};
    mario_game.coins[1] = (coin_t){100, 25, false};
    mario_game.coins[2] = (coin_t){40, 15, false};
}

void mario_game_update(void)
{
    if (mario_game.game_state != GAME_PLAYING) return;
    
    // Update physics
    if (mario_game.mario_jumping) {
        mario_game.mario_vy += 1; // Gravity
        mario_game.mario_y += mario_game.mario_vy;
        
        // Check ground collision
        if (mario_game.mario_y >= 40) {
            mario_game.mario_y = 40;
            mario_game.mario_jumping = false;
            mario_game.mario_vy = 0;
        }
    }
    
    // Update horizontal position
    mario_game.mario_x += mario_game.mario_vx;
    
    // Friction
    if (mario_game.mario_vx > 0) mario_game.mario_vx--;
    if (mario_game.mario_vx < 0) mario_game.mario_vx++;
    
    // Boundaries
    if (mario_game.mario_x < 0) mario_game.mario_x = 0;
    if (mario_game.mario_x > 120) mario_game.mario_x = 120;
    
    // Update enemies
    for (int i = 0; i < mario_game.enemy_count; i++) {
        enemy_t *enemy = &mario_game.enemies[i];
        enemy->x += enemy->vx;
        
        // Bounce off boundaries
        if (enemy->x <= enemy->min_x || enemy->x >= enemy->max_x) {
            enemy->vx *= -1;
        }
        
        // Check collision with Mario
        if (abs(mario_game.mario_x - enemy->x) < 6 && 
            abs(mario_game.mario_y - enemy->y) < 6) {
            mario_game.lives--;
            buzzer_beep(200, 100);
            if (mario_game.lives <= 0) {
                mario_game.game_state = GAME_OVER;
            } else {
                // Reset Mario position
                mario_game.mario_x = 10;
                mario_game.mario_y = 40;
            }
        }
    }
    
    // Check coin collection
    for (int i = 0; i < mario_game.coin_count; i++) {
        coin_t *coin = &mario_game.coins[i];
        if (!coin->collected && 
            abs(mario_game.mario_x - coin->x) < 6 && 
            abs(mario_game.mario_y - coin->y) < 6) {
            coin->collected = true;
            mario_game.score += 100;
            buzzer_beep(1500, 50);
        }
    }
    
    // Check level completion
    if (mario_game.mario_x >= 110) {
        mario_game.game_state = GAME_WIN;
        buzzer_beep(880, 500);
        pet_add_exp(30); // Level completion EXP
    }
}

void mario_game_render(void)
{
    ssd1306_fill_screen(0);
    
    // Draw platforms
    for (int i = 0; i < mario_game.platform_count; i++) {
        platform_t *platform = &mario_game.platforms[i];
        ssd1306_fill_rect(platform->x, platform->y, platform->width, platform->height, 1);
    }
    
    // Draw enemies
    for (int i = 0; i < mario_game.enemy_count; i++) {
        enemy_t *enemy = &mario_game.enemies[i];
        ssd1306_draw_rect(enemy->x, enemy->y, 6, 6, 1);
        ssd1306_draw_pixel(enemy->x+2, enemy->y+2, 1);
    }
    
    // Draw coins
    for (int i = 0; i < mario_game.coin_count; i++) {
        coin_t *coin = &mario_game.coins[i];
        if (!coin->collected) {
            ssd1306_draw_circle(coin->x, coin->y, 3, 1);
        }
    }
    
    // Draw Mario
    ssd1306_fill_rect(mario_game.mario_x, mario_game.mario_y, 6, 8, 1);
    
    // Draw UI
    char score_str[16];
    snprintf(score_str, sizeof(score_str), "L%d S:%d", mario_game.level, mario_game.score);
    ssd1306_draw_string(0, 0, score_str, 1, 1);
    
    char lives_str[8];
    snprintf(lives_str, sizeof(lives_str), "L:%d", mario_game.lives);
    ssd1306_draw_string(100, 0, lives_str, 1, 1);
    
    // Draw game state messages
    if (mario_game.game_state == GAME_OVER) {
        draw_centered_string(30, "GAME OVER", 2, 1);
    } else if (mario_game.game_state == GAME_WIN) {
        draw_centered_string(30, "LEVEL WIN!", 2, 1);
    }
    
    ssd1306_display();
}

void mario_game_handle_input(btn_key_t key)
{
    if (mario_game.game_state != GAME_PLAYING) {
        if (key == BTN_SELECT) {
            mario_game_init();
        }
        return;
    }
    
    switch (key) {
        case BTN_UP:
            if (!mario_game.mario_jumping) {
                mario_game.mario_jumping = true;
                mario_game.mario_vy = -8;
                buzzer_beep(600, 30);
            }
            break;
        case BTN_DOWN:
            mario_game.mario_vx = 3;
            break;
        case BTN_SELECT:
            mario_game.mario_vx = -3;
            break;
        case BTN_BACK:
            game_engine_stop();
            break;
        default:
            break;
    }
}

// Space Shooter Game Implementation
void space_shooter_game_init(void)
{
    memset(&space_game, 0, sizeof(space_game));
    space_game.lives = 3;
    space_game.score = 0;
    space_game.player_x = 60;
    space_game.player_y = 50;
    space_game.game_state = GAME_PLAYING;
    
    // Initialize bullets
    for (int i = 0; i < MAX_BULLETS; i++) {
        space_game.bullets[i].active = false;
    }
    
    // Initialize enemies
    space_game.enemy_count = 5;
    for (int i = 0; i < space_game.enemy_count; i++) {
        space_game.enemies[i] = (space_enemy_t){
            .x = i * 20 + 10,
            .y = 10 + (i % 2) * 15,
            .vx = (i % 2 == 0) ? 1 : -1,
            .active = true
        };
    }
}

void space_shooter_game_update(void)
{
    if (space_game.game_state != GAME_PLAYING) return;
    
    // Update bullets
    for (int i = 0; i < MAX_BULLETS; i++) {
        bullet_t *bullet = &space_game.bullets[i];
        if (bullet->active) {
            bullet->y -= 3;
            if (bullet->y < 0) {
                bullet->active = false;
            }
        }
    }
    
    // Update enemies
    for (int i = 0; i < space_game.enemy_count; i++) {
        space_enemy_t *enemy = &space_game.enemies[i];
        if (enemy->active) {
            enemy->x += enemy->vx;
            
            // Bounce off walls
            if (enemy->x <= 0 || enemy->x >= 120) {
                enemy->vx *= -1;
                enemy->y += 5; // Move down
            }
            
            // Check collision with bullets
            for (int j = 0; j < MAX_BULLETS; j++) {
                bullet_t *bullet = &space_game.bullets[j];
                if (bullet->active && 
                    abs(bullet->x - enemy->x) < 6 && 
                    abs(bullet->y - enemy->y) < 6) {
                    enemy->active = false;
                    bullet->active = false;
                    space_game.score += 50;
                    buzzer_beep(1200, 20);
                }
            }
            
            // Check collision with player
            if (abs(space_game.player_x - enemy->x) < 8 && 
                abs(space_game.player_y - enemy->y) < 8) {
                space_game.lives--;
                enemy->active = false;
                buzzer_beep(300, 100);
                if (space_game.lives <= 0) {
                    space_game.game_state = GAME_OVER;
                }
            }
        }
    }
    
    // Check level completion
    bool all_dead = true;
    for (int i = 0; i < space_game.enemy_count; i++) {
        if (space_game.enemies[i].active) {
            all_dead = false;
            break;
        }
    }
    
    if (all_dead) {
        space_game.game_state = GAME_WIN;
        buzzer_beep(1000, 300);
    }
}

void space_shooter_game_render(void)
{
    ssd1306_fill_screen(0);
    
    // Draw starfield (static)
    for(int i=0; i<15; i++) ssd1306_draw_pixel((i*17)%128, (i*13)%64, 1);

    // Draw player
    ssd1306_fill_rect(space_game.player_x, space_game.player_y, 8, 6, 1);
    ssd1306_draw_pixel(space_game.player_x+3, space_game.player_y-2, 1);
    
    // Draw bullets
    for (int i = 0; i < MAX_BULLETS; i++) {
        bullet_t *bullet = &space_game.bullets[i];
        if (bullet->active) {
            ssd1306_fill_rect(bullet->x, bullet->y, 2, 4, 1);
        }
    }
    
    // Draw enemies
    for (int i = 0; i < space_game.enemy_count; i++) {
        space_enemy_t *enemy = &space_game.enemies[i];
        if (enemy->active) {
            ssd1306_draw_rect(enemy->x, enemy->y, 8, 8, 1);
            ssd1306_fill_rect(enemy->x+2, enemy->y+2, 4, 4, 1);
        }
    }
    
    // Draw UI
    char score_str[12];
    snprintf(score_str, sizeof(score_str), "S:%d", space_game.score);
    ssd1306_draw_string(0, 0, score_str, 1, 1);
    
    char lives_str[8];
    snprintf(lives_str, sizeof(lives_str), "L:%d", space_game.lives);
    ssd1306_draw_string(110, 0, lives_str, 1, 1);
    
    // Draw game state messages
    if (space_game.game_state == GAME_OVER) {
        draw_centered_string(30, "GAME OVER", 2, 1);
    } else if (space_game.game_state == GAME_WIN) {
        draw_centered_string(30, "YOU WIN!", 2, 1);
    }
    
    ssd1306_display();
}

void space_shooter_game_handle_input(btn_key_t key)
{
    if (space_game.game_state != GAME_PLAYING) {
        if (key == BTN_SELECT) {
            space_shooter_game_init();
        }
        return;
    }
    
    switch (key) {
        case BTN_UP:
            if (space_game.player_x > 0) space_game.player_x -= 5;
            break;
        case BTN_DOWN:
            if (space_game.player_x < 120) space_game.player_x += 5;
            break;
        case BTN_SELECT:
            for (int i = 0; i < MAX_BULLETS; i++) {
                bullet_t *bullet = &space_game.bullets[i];
                if (!bullet->active) {
                    bullet->x = space_game.player_x + 3;
                    bullet->y = space_game.player_y;
                    bullet->active = true;
                    buzzer_beep(2000, 10);
                    break;
                }
            }
            break;
        case BTN_BACK:
            game_engine_stop();
            break;
        default:
            break;
    }
}

// Pong Game Implementation
void pong_game_init(void)
{
    memset(&pong_game, 0, sizeof(pong_game));
    pong_game.player_y = 24;
    pong_game.ai_y = 24;
    pong_game.ball_x = 64;
    pong_game.ball_y = 32;
    pong_game.ball_vx = -2;
    pong_game.ball_vy = 1;
    pong_game.player_score = 0;
    pong_game.ai_score = 0;
    pong_game.player_paddle_dir = 0;
    pong_game.game_state = GAME_PLAYING;
}

void pong_game_update(void)
{
    if (pong_game.game_state != GAME_PLAYING) return;
    
    // Move ball
    pong_game.ball_x += pong_game.ball_vx;
    pong_game.ball_y += pong_game.ball_vy;
    
    // Ball top/bottom bounce
    if (pong_game.ball_y <= 0 || pong_game.ball_y >= 60) {
        pong_game.ball_vy *= -1;
        buzzer_beep(1000, 10);
    }
    
    // Ball left (player paddle) bounce
    if (pong_game.ball_x <= 6 && pong_game.ball_x >= 2 &&
        pong_game.ball_y >= pong_game.player_y - 6 &&
        pong_game.ball_y <= pong_game.player_y + 22) {
        pong_game.ball_vx = -pong_game.ball_vx;
        pong_game.ball_x = 8;
        buzzer_beep(1200, 15);
    }
    
    // Ball right (AI paddle) bounce
    if (pong_game.ball_x >= 118 && pong_game.ball_x <= 124 &&
        pong_game.ball_y >= pong_game.ai_y - 6 &&
        pong_game.ball_y <= pong_game.ai_y + 22) {
        pong_game.ball_vx = -pong_game.ball_vx;
        pong_game.ball_x = 116;
        buzzer_beep(1200, 15);
    }
    
    // Ball out left (AI scores)
    if (pong_game.ball_x < 0) {
        pong_game.ai_score++;
        buzzer_beep(200, 200);
        if (pong_game.ai_score >= 5) {
            pong_game.game_state = GAME_OVER;
        } else {
            pong_game.ball_x = 64;
            pong_game.ball_y = 32;
            pong_game.ball_vx = 2;
            pong_game.ball_vy = (esp_random() % 3) - 1;
        }
    }
    
    // Ball out right (Player scores)
    if (pong_game.ball_x > 128) {
        pong_game.player_score++;
        buzzer_beep(1500, 100);
        if (pong_game.player_score >= 5) {
            pong_game.game_state = GAME_WIN;
        } else {
            pong_game.ball_x = 64;
            pong_game.ball_y = 32;
            pong_game.ball_vx = -2;
            pong_game.ball_vy = (esp_random() % 3) - 1;
        }
    }
    
    // Move player paddle
    pong_game.player_y += pong_game.player_paddle_dir * 2;
    if (pong_game.player_y < 2) pong_game.player_y = 2;
    if (pong_game.player_y > 46) pong_game.player_y = 46;
    
    // AI paddle tracking
    int ai_target = pong_game.ball_y - 8;
    if (pong_game.ai_y < ai_target) pong_game.ai_y += 2;
    if (pong_game.ai_y > ai_target) pong_game.ai_y -= 2;
}

void pong_game_render(void)
{
    ssd1306_fill_screen(0);
    for (int y = 0; y < 64; y += 8) ssd1306_fill_rect(63, y, 2, 4, 1);
    ssd1306_fill_rect(2, pong_game.player_y, 4, 16, 1);
    ssd1306_fill_rect(122, pong_game.ai_y, 4, 16, 1);
    ssd1306_fill_rect(pong_game.ball_x, pong_game.ball_y, 4, 4, 1);
    char score_str[16];
    snprintf(score_str, sizeof(score_str), "%d : %d", pong_game.player_score, pong_game.ai_score);
    ssd1306_draw_string(48, 2, score_str, 1, 1);
    if (pong_game.game_state == GAME_OVER) draw_centered_string(30, "YOU LOSE!", 2, 1);
    if (pong_game.game_state == GAME_WIN)  draw_centered_string(30, "YOU WIN!", 2, 1);
    ssd1306_display();
}

void pong_game_handle_input(btn_key_t key)
{
    if (pong_game.game_state != GAME_PLAYING) {
        if (key == BTN_SELECT) pong_game_init();
        return;
    }
    switch (key) {
        case BTN_UP:   pong_game.player_paddle_dir = -1; break;
        case BTN_DOWN: pong_game.player_paddle_dir = 1;  break;
        case BTN_BACK: game_engine_stop(); break;
        default: break;
    }
}

// Snake Game Implementation
void snake_game_init(void)
{
    memset(&snake_game, 0, sizeof(snake_game));
    snake_game.snake_length = 4;
    snake_game.direction = 1;
    snake_game.game_state = GAME_PLAYING;
    snake_game.snake_x[0] = 20; snake_game.snake_y[0] = 30;
    snake_game.food_x = (esp_random() % 28) * 4 + 4;
    snake_game.food_y = (esp_random() % 12) * 4 + 8;
}

void snake_game_update(void)
{
    if (snake_game.game_state != GAME_PLAYING) return;
    snake_game.move_timer++;
    if (snake_game.move_timer < 6) return;
    snake_game.move_timer = 0;
    for (int i = snake_game.snake_length - 1; i > 0; i--) {
        snake_game.snake_x[i] = snake_game.snake_x[i - 1];
        snake_game.snake_y[i] = snake_game.snake_y[i - 1];
    }
    switch (snake_game.direction) {
        case 0: snake_game.snake_y[0] -= 4; break;
        case 1: snake_game.snake_x[0] += 4; break;
        case 2: snake_game.snake_y[0] += 4; break;
        case 3: snake_game.snake_x[0] -= 4; break;
    }
    if (snake_game.snake_x[0] < 0 || snake_game.snake_x[0] >= 128 || 
        snake_game.snake_y[0] < 0 || snake_game.snake_y[0] >= 64) {
        snake_game.game_state = GAME_OVER;
        buzzer_beep(100, 300);
    }
    if (abs(snake_game.snake_x[0] - snake_game.food_x) < 4 && abs(snake_game.snake_y[0] - snake_game.food_y) < 4) {
        snake_game.snake_length++;
        snake_game.score += 10;
        snake_game.food_x = (esp_random() % 28) * 4 + 4;
        snake_game.food_y = (esp_random() % 12) * 4 + 8;
        buzzer_beep(2000, 10);
    }
}

void snake_game_render(void)
{
    ssd1306_fill_screen(0);
    for (int i = 0; i < snake_game.snake_length; i++) ssd1306_fill_rect(snake_game.snake_x[i], snake_game.snake_y[i], 4, 4, 1);
    ssd1306_draw_circle(snake_game.food_x + 2, snake_game.food_y + 2, 2, 1);
    if (snake_game.game_state == GAME_OVER) draw_centered_string(30, "SNAKE DEAD", 2, 1);
    ssd1306_display();
}

void snake_game_handle_input(btn_key_t key)
{
    if (snake_game.game_state != GAME_PLAYING) {
        if (key == BTN_SELECT) snake_game_init();
        return;
    }
    if (key == BTN_UP)   snake_game.direction = (snake_game.direction + 3) % 4;
    if (key == BTN_DOWN) snake_game.direction = (snake_game.direction + 1) % 4;
    if (key == BTN_BACK) game_engine_stop();
}

// Fighter Game Implementation (Tekken style)
void fighter_game_init(void)
{
    fighter_game.player = (fighter_t){20, 50, 100, 0, 1, 0};
    fighter_game.enemy = (fighter_t){100, 50, 100, 0, -1, 0};
    fighter_game.game_state = GAME_PLAYING;
    fighter_game.timer = 60 * 30; 
}

void fighter_game_update(void)
{
    if (fighter_game.game_state != GAME_PLAYING) return;

    fighter_t *p = &fighter_game.player;
    fighter_t *e = &fighter_game.enemy;

    // AI Logic - Basic Chase and Attack
    if (e->x > p->x + 22) e->x -= 1;
    else if (e->x < p->x + 18) e->x += 1;
    
    if (abs(e->x - p->x) < 25 && (esp_random() % 40 == 0)) {
        e->state = (esp_random() % 2 == 0) ? 2 : 3; 
        e->anim_frame = 8;
        
        if (abs(e->x - p->x) < 18) {
            p->health -= 8;
            p->state = 4; 
            p->anim_frame = 4;
            buzzer_beep(300, 30);
        }
    }

    if (p->anim_frame > 0) p->anim_frame--; else p->state = 0;
    if (e->anim_frame > 0) e->anim_frame--; else e->state = 0;

    if (p->health <= 0) { p->health = 0; fighter_game.game_state = GAME_OVER; buzzer_beep(150, 500); }
    if (e->health <= 0) { 
        e->health = 0; 
        fighter_game.game_state = GAME_WIN;  
        buzzer_beep(1200, 500); 
        pet_add_exp(50); // Win EXP
    }
}

void fighter_game_render(void)
{
    ssd1306_clear();
    
    // Draw Health Bars
    ssd1306_draw_rect(2, 2, 52, 6, 1);
    ssd1306_fill_rect(3, 3, (fighter_game.player.health / 2), 4, 1);
    
    ssd1306_draw_rect(74, 2, 52, 6, 1);
    ssd1306_fill_rect(75 + (50 - fighter_game.enemy.health/2), 3, (fighter_game.enemy.health / 2), 4, 1);

    // Names
    ssd1306_draw_string(2, 10, "TALHA", 1, 1);
    ssd1306_draw_string(100, 10, "CPU", 1, 1);

    // Floor
    ssd1306_draw_hline(0, 58, 128);

    fighter_t *fighters[] = {&fighter_game.player, &fighter_game.enemy};
    for(int i=0; i<2; i++) {
        int x = fighters[i]->x;
        int y = fighters[i]->y;
        int d = fighters[i]->dir;
        
        ssd1306_draw_circle(x, y-15, 3, 1); // Head
        ssd1306_draw_vline(x, y-12, 12);     // Torso
        
        if (fighters[i]->state == 2) { // Punch
            ssd1306_draw_line(x, y-10, x + 12*d, y-10, 1);
        } else if (fighters[i]->state == 3) { // Kick
            ssd1306_draw_line(x, y-5, x + 12*d, y+2, 1);
        } else if (fighters[i]->state == 4) { // Hit
            ssd1306_draw_circle(x, y-15, 4, 1); // Head shakes
            ssd1306_draw_line(x, y-12, x-3*d, y, 1);
        } else {
            // Normal Arms
            ssd1306_draw_line(x, y-10, x-4, y-4, 1);
            ssd1306_draw_line(x, y-10, x+4, y-4, 1);
        }
        
        // Legs
        ssd1306_draw_line(x, y, x-4, y+8, 1);
        ssd1306_draw_line(x, y, x+4, y+8, 1);
    }

    if (fighter_game.game_state == GAME_OVER) draw_centered_string(30, "K.O. LOSS", 2, 1);
    if (fighter_game.game_state == GAME_WIN)  draw_centered_string(30, "K.O. WIN!", 2, 1);

    ssd1306_display();
}

void fighter_game_handle_input(btn_key_t key)
{
    fighter_t *p = &fighter_game.player;
    fighter_t *e = &fighter_game.enemy;

    if (fighter_game.game_state != GAME_PLAYING) {
        if (key == BTN_SELECT) fighter_game_init();
        return;
    }

    if (key == BTN_UP)   { if(p->x > 5) p->x -= 4; p->dir = -1; }
    if (key == BTN_DOWN) { if(p->x < 120) p->x += 4; p->dir = 1; }
    
    if (key == BTN_SELECT) {
        // Simple combo check - if both buttons are pressed
        btn_key_t raw = btn_scan(); 
        if (raw & BTN_UP) {
            p->state = 2; // High Punch
            p->anim_frame = 8;
            buzzer_beep(1800, 20);
            if (abs(p->x - e->x) < 20) {
                e->health -= 12;
                e->x += 8 * p->dir; // Knockback
                e->state = 4;
                e->anim_frame = 5;
                buzzer_beep(900, 40);
            }
        } else if (raw & BTN_DOWN) {
            p->state = 3; // Low Kick
            p->anim_frame = 10;
            buzzer_beep(1200, 25);
            if (abs(p->x - e->x) < 22) {
                e->health -= 10;
                e->x += 5 * p->dir; 
                e->state = 4;
                e->anim_frame = 4;
                buzzer_beep(700, 40);
            }
        } else {
            p->state = 2; // Normal Punch
            p->anim_frame = 6;
            buzzer_beep(1500, 20);
            if (abs(p->x - e->x) < 18) {
                e->health -= 6;
                e->x += 3 * p->dir;
                e->state = 4;
                e->anim_frame = 4;
                buzzer_beep(800, 40);
            }
        }
    }
}

/* ═══════════════════════════════════════════════════════════════
   Hill Climb Racing — Aggressive Physics Engine
   • 5 cars, 2 game modes, 4 challenge types
   • Wheelie / suspension / bounce / slope boost
   • Flip physics + weight balance
   • Endless mode (no cap) + Challenge mode (goals)
   ═══════════════════════════════════════════════════════════════ */
#define HILL_CAR_SCREEN_X   30
#define HILL_WHEEL_BASE      8.0f
#define HILL_GRAVITY         0.8f
#define HILL_FRICTION        0.975f
#define HILL_MAX_ANGLE       1.3f

#define HILL_MODE_ENDLESS      0
#define HILL_MODE_CHALLENGE    1

#define HILL_CHALL_DISTANCE    0   /* reach 2000m */
#define HILL_CHALL_COINS       1   /* collect 40 coins */
#define HILL_CHALL_NOFLIP      2   /* survive 1500m without flipping */
#define HILL_CHALL_SPEED       3   /* keep avg speed > 50 for 800m */

static const char *HILL_MODE_NAMES[] = {"Endless", "Challenge"};
static const char *HILL_CHALL_NAMES[] = {"Distance", "Coins", "NoFlip", "Speed"};

/* ── Car stat table ────────────────────────────────────────── */
typedef struct {
    const char *name;
    float max_speed, max_rev;
    float accel, brake_force;
    float stability_deg;
    float jump_force;
    float wheelie_tendency;   // 0-1 how easily front lifts
    float sus_stiffness;      // 0-1 suspension firmness
    int   wheel_base;
    int   unlock_dist;
} car_def_t;

static const car_def_t CAR_STATS[CAR_COUNT] = {
    [CAR_JEEP]     = {"Jeep",      4.0f, 1.5f, 0.14f, 0.20f, 55.0f, 7.0f, 0.3f, 0.5f, 8,   0},
    [CAR_MOTOR]    = {"Moto",      5.8f, 2.2f, 0.22f, 0.12f, 28.0f, 9.5f, 0.8f, 0.2f, 10, 400},
    [CAR_MONSTER]  = {"Monster",   3.8f, 1.2f, 0.12f, 0.25f, 72.0f, 6.5f, 0.2f, 0.7f, 12, 800},
    [CAR_SPORTS]   = {"Sports",    7.0f, 2.5f, 0.26f, 0.32f, 35.0f, 5.0f, 0.5f, 0.4f, 10, 1300},
    [CAR_TANK]     = {"Tank",      2.8f, 1.0f, 0.07f, 0.38f, 88.0f, 4.0f, 0.0f, 0.9f, 14, 2000},
};

static int unlocked_cars = 1;

/* ── Terrain helpers ───────────────────────────────────────── */
static float hill_noise(float x, int seed)
{
    float t = x * 0.08f;
    float h = sinf(t * 1.1f + seed * 0.3f) * 7.0f
            + sinf(t * 2.7f + seed * 0.7f) * 4.0f
            + sinf(t * 0.4f + seed * 1.1f) * 9.0f;
    /* occasional steep sections */
    if (((int)(x / 80) % 3) == 1)
        h += sinf(t * 0.7f + seed) * 5.0f;
    return h;
}

static int hill_get_height(float x)
{
    int idx = (int)x;
    if (idx < 0) idx = 0;
    if (idx >= HILL_TERRAIN_LEN) idx = HILL_TERRAIN_LEN - 1;
    return hill_climb.terrain[idx];
}

static float hill_get_slope(int idx)
{
    if (idx < 1 || idx >= HILL_TERRAIN_LEN - 1) return 0;
    return (float)(hill_climb.terrain[idx + 1] - hill_climb.terrain[idx - 1]) * 0.5f;
}

/* ── Terrain generation ─────────────────────────────────────── */
static void hill_gen_terrain(int start, int count)
{
    for (int i = start; i < start + count && i < HILL_TERRAIN_LEN; i++) {
        float h = hill_noise((float)i, hill_climb.terrain_seed);
        int val = 46 - (int)h;
        if (val > 60) val = 60;
        if (val < 8)  val = 8;
        hill_climb.terrain[i] = val;
    }
}

static void hill_place_items(int start, int count)
{
    for (int i = start; i < start + count && i < HILL_TERRAIN_LEN; i++) {
        if ((i % 9) == 3 && hill_climb.coin_count < HILL_MAX_COINS) {
            int ci = hill_climb.coin_count++;
            hill_climb.coins[ci].x = (float)i;
            hill_climb.coins[ci].y = (float)hill_climb.terrain[i] - 5.0f;
            hill_climb.coins[ci].collected = false;
        }
        if ((i % 35) == 7 && i > 20 && hill_climb.fuel_count < HILL_MAX_FUEL) {
            int fi = hill_climb.fuel_count++;
            hill_climb.fuel_cans[fi].x = (float)i;
            hill_climb.fuel_cans[fi].y = (float)hill_climb.terrain[i] - 4.0f;
            hill_climb.fuel_cans[fi].collected = false;
        }
    }
}

/* ── Init ────────────────────────────────────────────────────── */
void hill_climb_game_init(void)
{
    memset(&hill_climb, 0, sizeof(hill_climb));
    hill_climb.terrain_seed = (int)(esp_random() % 1000);
    hill_climb.car_type = CAR_JEEP;
    hill_climb.selecting_car = true;
    hill_climb.car_select_idx = 0;
    hill_climb.game_state = GAME_PLAYING;
}

/* ── Start race (after mode selected) ──────────────────────── */
static void hill_start_race(void)
{
    hill_climb.selecting_car = false;
    hill_climb.selecting_mode = false;
    hill_climb.coin_count = 0;
    hill_climb.fuel_count = 0;
    hill_climb.fuel = 100;
    hill_climb.coins_collected = 0;
    hill_climb.distance = 0;
    hill_climb.pos_x = 5.0f;
    hill_climb.speed_x = 0.3f;
    hill_climb.angle = 0.0f;
    hill_climb.ang_vel = 0.0f;
    hill_climb.airborne = false;
    hill_climb.throttle = 0.0f;
    hill_climb.braking = false;
    hill_climb.reversing = false;
    hill_climb.jump_cooldown = 0;
    hill_climb.wheelie_angle = 0.0f;
    hill_climb.sus_compress = 0.0f;
    hill_climb.landing_impact = 0.0f;
    hill_climb.speed_phase = 0;
    hill_climb.challenge_progress = 0;
    hill_climb.challenge_frames = 0;

    /* challenge setup */
    if (hill_climb.mode_select_idx == HILL_MODE_CHALLENGE) {
        switch (hill_climb.challenge_type) {
            case HILL_CHALL_DISTANCE: hill_climb.challenge_target = 2000; break;
            case HILL_CHALL_COINS:    hill_climb.challenge_target = 40;   break;
            case HILL_CHALL_NOFLIP:   hill_climb.challenge_target = 1500; break;
            case HILL_CHALL_SPEED:    hill_climb.challenge_target = 800;  break;
        }
    }

    hill_gen_terrain(0, HILL_TERRAIN_LEN);
    hill_place_items(0, HILL_TERRAIN_LEN);

    float h = (float)hill_get_height((int)hill_climb.pos_x);
    hill_climb.pos_y = h;
    hill_climb.rear_wheel_y = h;
    hill_climb.front_wheel_y = h;

    hill_climb.game_state = GAME_PLAYING;
    buzzer_beep(600, 50);
}

/* ── Car select input ──────────────────────────────────────── */
static void hill_car_select_input(btn_key_t key)
{
    if (key & BTN_UP) {
        do { hill_climb.car_select_idx = (hill_climb.car_select_idx - 1 + CAR_COUNT) % CAR_COUNT; }
        while (!(unlocked_cars & (1 << hill_climb.car_select_idx)));
    }
    if (key & BTN_DOWN) {
        do { hill_climb.car_select_idx = (hill_climb.car_select_idx + 1) % CAR_COUNT; }
        while (!(unlocked_cars & (1 << hill_climb.car_select_idx)));
    }
    if (key & BTN_SELECT) {
        hill_climb.car_type = hill_climb.car_select_idx;
        hill_climb.selecting_car = false;
        hill_climb.selecting_mode = true;
        hill_climb.mode_select_idx = 0;
        hill_climb.challenge_type = 0;
        buzzer_beep(900, 40);
    }
}

/* ── Mode select input ─────────────────────────────────────── */
static void hill_mode_select_input(btn_key_t key)
{
    if (hill_climb.mode_select_idx == HILL_MODE_ENDLESS) {
        if (key & BTN_DOWN) { hill_climb.mode_select_idx = HILL_MODE_CHALLENGE; hill_climb.challenge_type = 0; return; }
        if (key & BTN_SELECT) { buzzer_beep(900, 40); hill_start_race(); return; }
    } else {
        if (key & BTN_UP) {
            hill_climb.challenge_type = (hill_climb.challenge_type + 3) % 4; // -1 mod 4
            return;
        }
        if (key & BTN_DOWN) {
            hill_climb.challenge_type = (hill_climb.challenge_type + 1) % 4;
            return;
        }
        if (key & BTN_SELECT) { buzzer_beep(900, 40); hill_start_race(); return; }
        if (key & BTN_BACK) { hill_climb.mode_select_idx = HILL_MODE_ENDLESS; return; }
    }
    if (key & BTN_BACK) { hill_climb.selecting_car = true; hill_climb.selecting_mode = false; }
}

/* ═════════════════════════════════════════════════════════════ */
/*  A G G R E S S I V E   P H Y S I C S                       */
/* ═════════════════════════════════════════════════════════════ */
void hill_climb_game_update(void)
{
    if (hill_climb.selecting_car || hill_climb.selecting_mode) return;
    if (hill_climb.game_state != GAME_PLAYING) return;

    const car_def_t *cs = &CAR_STATS[hill_climb.car_type];
    float old_x = hill_climb.pos_x;
    hill_climb.challenge_frames++;

    /* ── Fuel ── */
    if (hill_climb.fuel > 0 && fabsf(hill_climb.speed_x) > 0.1f)
        hill_climb.fuel--;

    /* ── Throttle / brake (ground only) ── */
    if (!hill_climb.airborne) {
        if (hill_climb.throttle > 0.01f) {
            float boost = 1.0f;
            /* slope boost — downhill gives extra speed */
            float slope = hill_get_slope((int)hill_climb.pos_x);
            if (slope > 2.0f) boost += slope * 0.03f;
            hill_climb.speed_x += cs->accel * hill_climb.throttle * boost;
            if (hill_climb.speed_x < 0) hill_climb.speed_x *= 0.85f;

            /* wheelie: hard acceleration on flat/gentle slope lifts front */
            if (cs->wheelie_tendency > 0.01f && hill_climb.speed_x < cs->max_speed * 0.6f
                && fabsf(slope) < 4.0f) {
                float target_wheelie = cs->wheelie_tendency * 0.25f;
                hill_climb.wheelie_angle += (target_wheelie - hill_climb.wheelie_angle) * 0.1f;
            }
        }
        if (hill_climb.braking) {
            if (hill_climb.speed_x > 0.3f) {
                hill_climb.speed_x -= cs->brake_force;
                /* nosedive when braking hard */
                hill_climb.wheelie_angle += (-0.15f - hill_climb.wheelie_angle) * 0.15f;
            } else if (hill_climb.speed_x < -0.2f)
                hill_climb.speed_x += cs->brake_force * 0.5f;
            else
                hill_climb.reversing = true;
        }
        if (!hill_climb.braking && hill_climb.throttle < 0.01f && !hill_climb.reversing) {
            hill_climb.reversing = false;
            hill_climb.wheelie_angle *= 0.9f;  // settle
        }
        if (hill_climb.reversing && !hill_climb.braking)
            hill_climb.speed_x -= cs->accel * 0.6f;
    }

    /* ── Slope influence ── */
    if (!hill_climb.airborne) {
        float slope = hill_get_slope((int)hill_climb.pos_x);
        float slope_effect = slope * 0.035f;  // stronger slope effect
        hill_climb.speed_x -= slope_effect;
    }

    /* ── Friction ── */
    if (!hill_climb.airborne)
        hill_climb.speed_x *= HILL_FRICTION;

    /* ── Clamp speed ── */
    if (hill_climb.speed_x > cs->max_speed) hill_climb.speed_x = cs->max_speed;
    if (hill_climb.speed_x < -cs->max_rev)  hill_climb.speed_x = -cs->max_rev;
    if (hill_climb.fuel <= 0 && hill_climb.speed_x > 0)
        hill_climb.speed_x *= 0.96f;

    /* ── Move ── */
    hill_climb.pos_x += hill_climb.speed_x;

    /* ── Terrain extension ── */
    if (hill_climb.pos_x > HILL_TERRAIN_LEN - 60) {
        int shift = HILL_TERRAIN_LEN / 2;
        memmove(hill_climb.terrain, hill_climb.terrain + shift,
                (HILL_TERRAIN_LEN - shift) * sizeof(int));
        hill_gen_terrain(HILL_TERRAIN_LEN - shift, shift);
        for (int i = 0; i < hill_climb.coin_count; i++)
            hill_climb.coins[i].x -= (float)shift;
        for (int i = 0; i < hill_climb.fuel_count; i++)
            hill_climb.fuel_cans[i].x -= (float)shift;
        hill_climb.pos_x -= (float)shift;
    }
    if (hill_climb.pos_x < 0) { hill_climb.pos_x = 0; hill_climb.speed_x = 0; }

    /* ══ AIRBORNE ══ */
    if (hill_climb.airborne) {
        hill_climb.speed_y += HILL_GRAVITY;
        hill_climb.pos_y += hill_climb.speed_y;
        hill_climb.angle += hill_climb.ang_vel;
        hill_climb.ang_vel *= 0.96f;

        int gnd = hill_get_height((int)hill_climb.pos_x);
        if (hill_climb.pos_y >= (float)gnd) {
            /* ── LANDING ── */
            hill_climb.landing_impact = fabsf(hill_climb.speed_y) * 0.3f
                                        + fabsf(hill_climb.ang_vel) * 0.5f;
            hill_climb.sus_compress = hill_climb.landing_impact;
            if (hill_climb.sus_compress > 1.0f) hill_climb.sus_compress = 1.0f;

            hill_climb.pos_y = (float)gnd;
            hill_climb.speed_y = 0;
            hill_climb.airborne = false;
            hill_climb.jump_cooldown = 10;

            /* crash landing check */
            float crash_angle = fabsf(hill_climb.angle);
            if (crash_angle > 0.6f || hill_climb.landing_impact > 1.2f) {
                if (crash_angle > 0.4f || hill_climb.landing_impact > 1.5f) {
                    hill_climb.game_state = GAME_OVER;
                    buzzer_beep(100, 500);
                    return;
                }
            }
            /* bounce on hard landing */
            if (hill_climb.landing_impact > 0.8f) {
                hill_climb.speed_y = -hill_climb.landing_impact * 1.5f;
                if (fabsf(hill_climb.speed_y) > 1.0f) {
                    hill_climb.airborne = true;  // bounce back up
                    hill_climb.ang_vel += (esp_random() % 100 - 50) * 0.002f;
                }
            } else {
                hill_climb.ang_vel *= 0.3f;
            }
        }
    } else {
        /* ══ GROUND PHYSICS ══ */
        float wb = (float)cs->wheel_base * 0.5f;
        int rear_idx = (int)(hill_climb.pos_x - wb);
        int front_idx = (int)(hill_climb.pos_x + wb);
        if (rear_idx < 0) rear_idx = 0;
        if (front_idx >= HILL_TERRAIN_LEN) front_idx = HILL_TERRAIN_LEN - 1;

        /* suspension stiffness per car */
        float lerp_rate = 0.15f + cs->sus_stiffness * 0.35f;
        float rear_h = (float)hill_climb.terrain[rear_idx];
        float front_h = (float)hill_climb.terrain[front_idx];

        hill_climb.rear_wheel_y += (rear_h - hill_climb.rear_wheel_y) * lerp_rate;
        hill_climb.front_wheel_y += (front_h - hill_climb.front_wheel_y) * lerp_rate;

        /* suspension compression rebound */
        hill_climb.sus_compress *= 0.92f;

        hill_climb.pos_y = (hill_climb.rear_wheel_y + hill_climb.front_wheel_y) * 0.5f
                           + hill_climb.sus_compress * 2.0f;

        /* angle = terrain angle + wheelie angle */
        float dx = (float)cs->wheel_base;
        float dy = hill_climb.front_wheel_y - hill_climb.rear_wheel_y;
        float terrain_angle = atan2f(dy, dx);
        // subtract wheelie (positive wheelie lifts front = negative angle addition)
        float target_angle = terrain_angle - hill_climb.wheelie_angle;
        hill_climb.angle += (target_angle - hill_climb.angle) * 0.25f;

        hill_climb.ang_vel *= 0.7f;

        /* ── Flip detection ── */
        float max_rad = cs->stability_deg * (M_PI / 180.0f);
        if (fabsf(hill_climb.angle) > max_rad) {
            hill_climb.game_state = GAME_OVER;
            buzzer_beep(100, 500);
            return;
        }
    }

    /* ── Fall oob ── */
    if (hill_climb.pos_y > 70) {
        hill_climb.game_state = GAME_OVER;
        buzzer_beep(100, 500);
        return;
    }

    if (hill_climb.jump_cooldown > 0) hill_climb.jump_cooldown--;

    /* ── Coins ── */
    for (int i = 0; i < hill_climb.coin_count; i++) {
        hill_item_t *c = &hill_climb.coins[i];
        if (!c->collected && fabsf(hill_climb.pos_x - c->x) < 3.0f) {
            c->collected = true;
            hill_climb.coins_collected++;
            buzzer_beep(1400, 20);
        }
    }

    /* ── Fuel ── */
    for (int i = 0; i < hill_climb.fuel_count; i++) {
        hill_item_t *f = &hill_climb.fuel_cans[i];
        if (!f->collected && fabsf(hill_climb.pos_x - f->x) < 3.0f) {
            f->collected = true;
            hill_climb.fuel += 30;
            if (hill_climb.fuel > 100) hill_climb.fuel = 100;
            buzzer_beep(800, 50);
        }
    }

    /* ── Distance ── */
    int dx = (int)((hill_climb.pos_x - old_x) * 10.0f);
    if (dx > 0) hill_climb.distance += dx;

    /* ── Speed lines animation timer ── */
    hill_climb.speed_phase++;

    /* ── Challenge logic ── */
    if (hill_climb.mode_select_idx == HILL_MODE_CHALLENGE) {
        int done = 0;
        switch (hill_climb.challenge_type) {
            case HILL_CHALL_DISTANCE:
                hill_climb.challenge_progress = hill_climb.distance;
                if (hill_climb.distance >= hill_climb.challenge_target) done = 1;
                break;
            case HILL_CHALL_COINS:
                hill_climb.challenge_progress = hill_climb.coins_collected;
                if (hill_climb.coins_collected >= hill_climb.challenge_target) done = 1;
                break;
            case HILL_CHALL_NOFLIP:
                hill_climb.challenge_progress = hill_climb.distance;
                if (hill_climb.distance >= hill_climb.challenge_target) done = 1;
                break;
            case HILL_CHALL_SPEED:
                /* maintain avg speed > threshold over distance */
                if (hill_climb.speed_x > 2.0f)
                    hill_climb.challenge_progress = hill_climb.distance;
                if (hill_climb.challenge_progress >= hill_climb.challenge_target) done = 1;
                break;
        }
        if (done) {
            hill_climb.game_state = GAME_WIN;
            buzzer_beep(1200, 500);
            return;
        }
    }

    /* ── Best distance ── */
    if (hill_climb.distance > hill_climb.best_distance)
        hill_climb.best_distance = hill_climb.distance;

    /* ── Unlock check (for next time) ── */
    for (int t = 0; t < CAR_COUNT; t++) {
        if (!(unlocked_cars & (1 << t)) && hill_climb.distance >= CAR_STATS[t].unlock_dist)
            unlocked_cars |= (1 << t);
    }
}

/* ═════════════════════════════════════════════════════════════ */
/*  R E N D E R                                               */
/* ═════════════════════════════════════════════════════════════ */
void hill_climb_game_render(void)
{
    ssd1306_fill_screen(0);

    /* ── Car select screen ── */
    if (hill_climb.selecting_car) {
        draw_centered_string(2, "SELECT CAR", 1, 1);
        int rows = 0;
        for (int t = 0; t < CAR_COUNT && rows < 5; t++) {
            if (!(unlocked_cars & (1 << t))) continue;
            int y = 14 + rows * 10;
            bool sel = (t == hill_climb.car_select_idx);
            const car_def_t *cs = &CAR_STATS[t];
            char line[22];
            snprintf(line, sizeof(line), "%c %s", sel ? '>' : ' ', cs->name);
            if (sel) ssd1306_fill_rect(2, y-1, 124, 9, 1);
            ssd1306_draw_string(6, y, line, 1, !sel);
            if (sel) {
                char stats[22];
                snprintf(stats, sizeof(stats), "Spd:%.1f Stb:%.0f", cs->max_speed, cs->stability_deg);
                draw_centered_string(y + 10, stats, 1, 1);
                char jump[22];
                snprintf(jump, sizeof(jump), "Jump:%.0f", cs->jump_force);
                draw_centered_string(y + 18, jump, 1, 1);
            }
            rows++;
        }
        draw_centered_string(58, "SEL: Next", 1, 1);
        ssd1306_display();
        return;
    }

    /* ── Mode select screen ── */
    if (hill_climb.selecting_mode) {
        draw_centered_string(2, "GAME MODE", 1, 1);

        if (hill_climb.mode_select_idx == HILL_MODE_ENDLESS) {
            ssd1306_fill_rect(2, 13, 124, 9, 1);
            ssd1306_draw_string(6, 14, "> Endless", 1, 0);
            ssd1306_draw_string(6, 24, "  Challenge", 1, 1);
            draw_centered_string(36, "No limit. Go as", 1, 1);
            draw_centered_string(44, "far as you can!", 1, 1);
        } else {
            ssd1306_draw_string(6, 14, "  Endless", 1, 1);
            ssd1306_fill_rect(2, 23, 124, 9, 1);
            ssd1306_draw_string(6, 24, "> Challenge", 1, 0);
            char ct[22];
            const char *ch_name = HILL_CHALL_NAMES[hill_climb.challenge_type];
            int ch_target = 0;
            switch (hill_climb.challenge_type) {
                case HILL_CHALL_DISTANCE: ch_target = 2000; break;
                case HILL_CHALL_COINS:    ch_target = 40;   break;
                case HILL_CHALL_NOFLIP:   ch_target = 1500; break;
                case HILL_CHALL_SPEED:    ch_target = 800;  break;
            }
            snprintf(ct, sizeof(ct), "%s  Goal: %d", ch_name, ch_target);
            draw_centered_string(36, ct, 1, 1);
            draw_centered_string(44, "UP/DN: change", 1, 1);
        }
        draw_centered_string(56, "SEL:Go  BACK:Car", 1, 1);
        ssd1306_display();
        return;
    }

    const car_def_t *cs = &CAR_STATS[hill_climb.car_type];
    int center_idx = (int)hill_climb.pos_x;

    /* ── Terrain ── */
    for (int x = 0; x < 128; x++) {
        int idx = center_idx - HILL_CAR_SCREEN_X + x;
        if (idx < 0) idx = 0;
        if (idx >= HILL_TERRAIN_LEN) idx = HILL_TERRAIN_LEN - 1;
        int h = hill_climb.terrain[idx];
        if (h < 63) ssd1306_fill_rect(x, h + 1, 1, 64 - h - 1, 1);
        if (h > 0 && h < 64) ssd1306_draw_pixel(x, h, 1);
    }

    /* ── Items ── */
    for (int i = 0; i < hill_climb.coin_count; i++) {
        hill_item_t *c = &hill_climb.coins[i];
        if (c->collected) continue;
        int sx = HILL_CAR_SCREEN_X + (int)(c->x - hill_climb.pos_x);
        if (sx < 0 || sx > 127) continue;
        int sy = (int)c->y;
        if (sy < 2 || sy > 62) continue;
        ssd1306_draw_circle(sx, sy, 2, 1);
    }
    for (int i = 0; i < hill_climb.fuel_count; i++) {
        hill_item_t *f = &hill_climb.fuel_cans[i];
        if (f->collected) continue;
        int sx = HILL_CAR_SCREEN_X + (int)(f->x - hill_climb.pos_x);
        if (sx < 0 || sx > 127) continue;
        int sy = (int)f->y;
        if (sy < 2 || sy > 62) continue;
        ssd1306_fill_rect(sx - 2, sy - 2, 4, 4, 1);
        ssd1306_draw_pixel(sx, sy, 0);
    }

    /* ── Speed lines (aggressive feel) ── */
    float abs_spd = fabsf(hill_climb.speed_x);
    if (abs_spd > 1.5f) {
        int density = (int)((abs_spd - 1.5f) * 4);
        if (density > 8) density = 8;
        for (int i = 0; i < density; i++) {
            int lx = (hill_climb.speed_phase * 3 + i * 17) % 128;
            int ly = (i % 2 == 0) ? 2 : 60;
            ssd1306_draw_pixel(lx, ly, 1);
            ssd1306_draw_pixel(lx + 1, ly, 1);
        }
    }

    /* ── Car rendering ── */
    int cx = HILL_CAR_SCREEN_X;
    int cy = (int)(hill_climb.pos_y - hill_climb.sus_compress * 3.0f);
    int ang_deg = (int)(hill_climb.angle * 57.2958f);
    int tilt = ang_deg / 4;
    if (tilt > 8) tilt = 8;
    if (tilt < -8) tilt = -8;

    int wb2 = cs->wheel_base / 2;

    /* different car shapes */
    int car_type = hill_climb.car_type;

    /* wheels */
    int ws = (car_type == CAR_TANK) ? 4 : 3;
    int rwx = cx - wb2;
    int rwy = cy - 1 + tilt;
    ssd1306_fill_rect(rwx, rwy, ws, ws, 1);
    int fwx = cx + wb2 - (ws - 3);
    int fwy = cy - 1 - tilt;
    ssd1306_fill_rect(fwx, fwy, ws, ws, 1);

    /* body height / shape per car */
    int body_h = 3;
    int cabin_h = 4;
    int cabin_y_off = -4;
    int body_y_off = -2;

    if (car_type == CAR_MOTOR) {
        body_h = 2; cabin_h = 3; cabin_y_off = -3; body_y_off = -1;
        /* motorcycle — rider visible */
        ssd1306_draw_pixel(cx, cy - 5 + tilt/2, 1);
        ssd1306_draw_pixel(cx, cy - 6 + tilt/2, 1);
    } else if (car_type == CAR_MONSTER) {
        body_h = 4; cabin_h = 5; cabin_y_off = -5; body_y_off = -3;
    } else if (car_type == CAR_SPORTS) {
        body_h = 2; cabin_h = 3; cabin_y_off = -3; body_y_off = -1;
    } else if (car_type == CAR_TANK) {
        body_h = 5; cabin_h = 3; cabin_y_off = -5; body_y_off = -4;
    }

    /* car body — split halves with tilt */
    int bw = wb2 + 1;
    ssd1306_fill_rect(cx - bw, cy + body_y_off + tilt, bw, body_h, 1);
    ssd1306_fill_rect(cx, cy + body_y_off - tilt, bw, body_h, 1);

    /* cabin */
    int ct = tilt / 2;
    ssd1306_fill_rect(cx - 2, cy + cabin_y_off + ct, 5, cabin_h, 1);

    /* driver head */
    int head_y = cy + cabin_y_off - 1 + ct;
    if (car_type == CAR_SPORTS) head_y -= 1;
    ssd1306_draw_pixel(cx, head_y, 1);

    /* exhaust / details */
    if (car_type == CAR_TANK) {
        /* treads markers */
        ssd1306_draw_pixel(rwx - 1, cy + tilt, 1);
        ssd1306_draw_pixel(fwx + ws, cy - tilt, 1);
    } else {
        ssd1306_fill_rect(cx - bw - 1, cy + body_y_off + tilt, 2, 2, 1);
    }

    /* flame from exhaust when accelerating hard */
    if (hill_climb.throttle > 0.5f && hill_climb.speed_x > 1.0f && !hill_climb.airborne) {
        int fl = (hill_climb.speed_phase / 4) % 2;
        if (fl) ssd1306_fill_rect(cx - bw - 2, cy + body_y_off + tilt + 1, 2, 1, 1);
    }

    /* ══ HUD ══ */
    char buf[22];

    int spd = (int)(fabsf(hill_climb.speed_x) * 25.0f);
    const char *gear = "N";
    if (hill_climb.speed_x > 0.3f) gear = "F";
    else if (hill_climb.speed_x < -0.3f) gear = "R";

    /* line 1 — mode + speed */
    const char *mode_name = HILL_MODE_NAMES[hill_climb.mode_select_idx];
    const char *car_name = cs->name;
    snprintf(buf, sizeof(buf), "%s %s", car_name, mode_name);
    ssd1306_draw_string(2, 2, buf, 1, 1);

    /* line 2 — speed + gear */
    snprintf(buf, sizeof(buf), "%3dkm/h [%s]", spd, gear);
    ssd1306_draw_string(2, 10, buf, 1, 1);

    /* fuel bar */
    ssd1306_draw_rect(104, 2, 22, 8, 1);
    int fuel_w = (hill_climb.fuel * 20) / 100;
    if (fuel_w > 0) ssd1306_fill_rect(105, 3, fuel_w, 6, 1);
    ssd1306_draw_string(106, 12, "F", 1, 1);

    /* challenge progress bar */
    if (hill_climb.mode_select_idx == HILL_MODE_CHALLENGE && hill_climb.challenge_target > 0) {
        int pct = (hill_climb.challenge_progress * 100) / hill_climb.challenge_target;
        if (pct > 100) pct = 100;
        ssd1306_draw_rect(2, 18, 124, 5, 1);
        if (pct > 0) ssd1306_fill_rect(3, 19, (pct * 122) / 100, 3, 1);
        char pct_str[8];
        snprintf(pct_str, sizeof(pct_str), "%d%%", pct);
        ssd1306_draw_string(52, 18, pct_str, 1, 1);
        /* challenge name */
        const char *cn = HILL_CHALL_NAMES[hill_climb.challenge_type];
        snprintf(buf, sizeof(buf), "%s %d/%d", cn,
                 hill_climb.challenge_progress, hill_climb.challenge_target);
        ssd1306_draw_string(2, 24, buf, 1, 1);
    } else {
        /* distance & coins */
        snprintf(buf, sizeof(buf), "D:%d C:%d", hill_climb.distance, hill_climb.coins_collected);
        ssd1306_draw_string(2, 18, buf, 1, 1);
    }

    /* speed bar */
    int max_spd = (int)(cs->max_speed * 25.0f);
    int bars = (spd * 48) / (max_spd > 0 ? max_spd : 1);
    if (bars > 48) bars = 48;
    ssd1306_draw_rect(20, 10, 48, 6, 1);
    ssd1306_fill_rect(21, 11, bars, 4, 1);

    /* ── Overlays ── */
    if (hill_climb.game_state == GAME_OVER) {
        ssd1306_fill_rect(0, 20, 128, 32, 1);
        draw_centered_string(24, "CRASHED!", 2, 0);
        char dist[22];
        snprintf(dist, sizeof(dist), "Dist: %d  Best: %d",
                 hill_climb.distance, hill_climb.best_distance);
        draw_centered_string(38, dist, 1, 0);
        draw_centered_string(48, "SEL:Retry  BACK:Quit", 1, 0);
    } else if (hill_climb.game_state == GAME_WIN) {
        ssd1306_fill_rect(0, 18, 128, 36, 1);
        draw_centered_string(22, "CHALLENGE WON!", 1, 0);
        char dist[22];
        snprintf(dist, sizeof(dist), "Dist: %d  Coins: %d",
                 hill_climb.distance, hill_climb.coins_collected);
        draw_centered_string(34, dist, 1, 0);

        /* show new unlock */
        for (int t = 0; t < CAR_COUNT; t++) {
            if (!(unlocked_cars & (1 << t)) && hill_climb.distance >= CAR_STATS[t].unlock_dist) {
                snprintf(dist, sizeof(dist), "UNLOCKED: %s!", CAR_STATS[t].name);
                draw_centered_string(46, dist, 1, 0);
                break;
            }
        }
        draw_centered_string(56, "SEL:Retry  BACK:Quit", 1, 0);
    }

    if (hill_climb.airborne) {
        draw_centered_string(56, "AIR", 1, 1);
    }

    /* ── Low fuel warning ── */
    if (hill_climb.fuel < 20 && hill_climb.fuel > 0 && (hill_climb.speed_phase / 8) % 2) {
        ssd1306_draw_string(105, 2, "!", 1, 1);
    }

    ssd1306_display();
}

/* ═════════════════════════════════════════════════════════════ */
/*  I N P U T                                                 */
/* ═════════════════════════════════════════════════════════════ */
void hill_climb_game_handle_input(btn_key_t key)
{
    if (hill_climb.selecting_car) { hill_car_select_input(key); return; }
    if (hill_climb.selecting_mode) { hill_mode_select_input(key); return; }

    if (hill_climb.game_state != GAME_PLAYING) {
        if (key & BTN_SELECT) {
            buzzer_beep(500, 30);
            /* restart preserving car choice + mode */
            int prev_car = hill_climb.car_type;
            int prev_mode = hill_climb.mode_select_idx;
            int prev_chall = hill_climb.challenge_type;
            int prev_unlock = unlocked_cars;
            hill_climb_game_init();
            hill_climb.car_type = prev_car;
            hill_climb.car_select_idx = prev_car;
            hill_climb.mode_select_idx = prev_mode;
            hill_climb.challenge_type = prev_chall;
            unlocked_cars = prev_unlock;
            hill_start_race();
        }
        if (key & BTN_BACK) game_engine_stop();
        return;
    }

    const car_def_t *cs = &CAR_STATS[hill_climb.car_type];

    if (key & BTN_UP) {
        hill_climb.throttle = 1.0f;
        hill_climb.braking = false;
        hill_climb.reversing = false;
        /* airborne lean */
        if (hill_climb.airborne) hill_climb.ang_vel -= 0.12f;
    }
    if (key & BTN_DOWN) {
        if (hill_climb.speed_x > 0.3f && !hill_climb.airborne) {
            hill_climb.braking = true;
            hill_climb.throttle = 0;
        } else {
            hill_climb.reversing = true;
            hill_climb.braking = false;
            hill_climb.throttle = 0;
        }
        if (hill_climb.airborne) hill_climb.ang_vel += 0.12f;
    }
    /* release — coast */
    if (!(key & BTN_UP) && !(key & BTN_DOWN)) {
        if (!hill_climb.airborne) {
            hill_climb.throttle = 0;
            hill_climb.braking = false;
        }
    }

    /* Jump */
    if (key & BTN_SELECT) {
        if (!hill_climb.airborne && hill_climb.jump_cooldown == 0) {
            hill_climb.airborne = true;
            hill_climb.speed_y = -cs->jump_force;
            hill_climb.ang_vel += (float)(esp_random() % 100 - 50) * 0.003f; // spin on jump
            buzzer_beep(900, 30);
        }
    }

    if (key & BTN_BACK) game_engine_stop();
}
