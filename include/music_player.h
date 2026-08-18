#ifndef MUSIC_PLAYER_H
#define MUSIC_PLAYER_H

#include <stdint.h>
#include <stdbool.h>

typedef struct {
    uint16_t frequency;
    uint16_t duration;
} note_t;

typedef struct {
    const note_t *melody;
    int length;
    const char *name;
} music_song_t;

typedef enum {
    MUSIC_NONE = -1,
    MUSIC_PIRATES = 0,
    MUSIC_MARIO = 1,
    MUSIC_TETRIS = 2,
    MUSIC_STARWARS = 3,
    MUSIC_BIRTHDAY = 4,
    MUSIC_GOT = 5,
    MUSIC_NOKIA = 6,
    MUSIC_MEGALOVANIA = 7,
    MUSIC_TAKE_ON_ME = 8,
    MUSIC_DORAEMON = 9
} music_track_t;

// Music player functions
void music_player_init(void);
void music_player_play(music_track_t track);
void music_player_stop(void);
void music_player_pause(void);
void music_player_resume(void);
void music_player_next(void);
void music_player_previous(void);
void music_player_update(void);

bool music_player_is_playing(void);
music_track_t music_player_get_current_track(void);
const char* music_player_get_track_name(music_track_t track);
int music_player_get_track_count(void);
int music_player_get_position(void);
int music_player_get_track_length(void);

#endif // MUSIC_PLAYER_H
