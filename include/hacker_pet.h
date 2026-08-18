#ifndef _HACKER_PET_H_
#define _HACKER_PET_H_

#include <stdint.h>
#include <stdbool.h>

typedef enum {
    PET_MOOD_HAPPY,
    PET_MOOD_NEUTRAL,
    PET_MOOD_ANGRY,
    PET_MOOD_SLEEPY
} pet_mood_t;

typedef struct {
    uint32_t level;
    uint32_t exp;
    pet_mood_t mood;
    uint32_t last_interaction; // timestamp
} pet_state_t;

void pet_init(void);
void pet_add_exp(uint32_t amount);
void pet_save(void);
void pet_load(void);
pet_state_t* pet_get_state(void);

// UI helpers
void pet_render(int x, int y);

#endif
