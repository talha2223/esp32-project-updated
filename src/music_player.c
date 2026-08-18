#include "music_player.h"
#include "hardware.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"

static const char *TAG = "MUSIC_PLAYER";

static music_track_t current_track = MUSIC_NONE;
static int music_position = 0;
static bool music_playing = false;
static uint32_t last_note_time = 0;

// Note frequencies in Hz
#define NOTE_C4  262
#define NOTE_CS4 277
#define NOTE_D4  294
#define NOTE_DS4 311
#define NOTE_E4  330
#define NOTE_F4  349
#define NOTE_FS4 370
#define NOTE_G4  392
#define NOTE_GS4 415
#define NOTE_A4  440
#define NOTE_AS4 466
#define NOTE_B4  494
#define NOTE_C5  523
#define NOTE_CS5 554
#define NOTE_D5  587
#define NOTE_DS5 622
#define NOTE_E5  659
#define NOTE_F5  698
#define NOTE_FS5 740
#define NOTE_G5  784
#define NOTE_GS5 831
#define NOTE_A5  880
#define NOTE_AS5 932
#define NOTE_B5  988
#define NOTE_C6  1047
#define NOTE_D6  1175
#define NOTE_E6  1319
#define NOTE_F6  1397
#define NOTE_G6  1568
#define NOTE_A6  1760
#define NOTE_B6  1976
#define NOTE_P   0   // Pause

// Pirates of Caribbean Theme (from Arduino_Melodies)
static const note_t pirates_melody[] = {
    {330,125},{392,125},{440,250},{440,125},{0,125},{440,125},{494,125},{523,250},{523,125},{0,125},
    {523,125},{587,125},{494,250},{494,125},{0,125},{440,125},{392,125},{440,375},{0,125},
    {330,125},{392,125},{440,250},{440,125},{0,125},{440,125},{494,125},{523,250},{523,125},{0,125},
    {523,125},{587,125},{494,250},{494,125},{0,125},{440,125},{392,125},{440,375},{0,125},
    {330,125},{392,125},{440,250},{440,125},{0,125},{440,125},{523,125},{587,250},{587,125},{0,125},
    {587,125},{659,125},{698,250},{698,125},{0,125},{659,125},{587,125},{659,125},{440,250},{0,125},
    {440,125},{494,125},{523,250},{523,125},{0,125},{587,250},{659,125},{440,250},{0,125},
    {440,125},{523,125},{494,250},{494,125},{0,125},{523,125},{440,125},{494,375},{0,375},
    {440,250},{440,125},
    {440,125},{494,125},{523,250},{523,125},{0,125},{523,125},{587,125},{494,250},{494,125},{0,125},
    {440,125},{392,125},{440,375},{0,125},
    {330,125},{392,125},{440,250},{440,125},{0,125},{440,125},{494,125},{523,250},{523,125},{0,125},
    {523,125},{587,125},{494,250},{494,125},{0,125},{440,125},{392,125},{440,375},{0,125},
    {330,125},{392,125},{440,250},{440,125},{0,125},{440,125},{523,125},{587,250},{587,125},{0,125},
    {587,125},{659,125},{698,250},{698,125},{0,125},{659,125},{587,125},{659,125},{440,250},{0,125},
    {440,125},{494,125},{523,250},{523,125},{0,125},{587,250},{659,125},{440,250},{0,125},
    {440,125},{523,125},{494,250},{494,125},{0,125},{523,125},{440,125},{494,375},{0,375},
    {659,250},{0,125},{0,375},{698,250},{0,125},{0,375},
    {659,125},{659,125},{0,125},{784,125},{0,125},{659,125},{587,125},{0,125},{0,375},
    {587,250},{0,125},{0,375},{523,250},{0,125},{0,375},
    {494,125},{523,125},{0,125},{494,125},{0,125},{440,500},
    {659,250},{0,125},{0,375},{698,250},{0,125},{0,375},
    {659,125},{659,125},{0,125},{784,125},{0,125},{659,125},{587,125},{0,125},{0,375},
    {587,250},{0,125},{0,375},{523,250},{0,125},{0,375},
    {494,125},{523,125},{0,125},{494,125},{0,125},{440,500}
};

// Mario Theme
static const note_t mario_melody[] = {
    {NOTE_E5, 125}, {NOTE_P, 125}, {NOTE_E5, 125}, {NOTE_P, 125},
    {NOTE_E5, 125}, {NOTE_P, 125}, {NOTE_C5, 125}, {NOTE_E5, 125},
    {NOTE_G5, 125}, {NOTE_P, 125}, {NOTE_P, 250}, {NOTE_G4, 125},
    {NOTE_P, 250}, {NOTE_C5, 125}, {NOTE_P, 125}, {NOTE_P, 125},
    {NOTE_G4, 125}, {NOTE_P, 125}, {NOTE_E4, 125}, {NOTE_P, 125},
    {NOTE_A4, 125}, {NOTE_P, 125}, {NOTE_B4, 125}, {NOTE_P, 125},
    {NOTE_AS4, 125}, {NOTE_A4, 125}, {NOTE_P, 125}, {NOTE_G4, 125},
    {NOTE_E5, 125}, {NOTE_G5, 125}, {NOTE_A5, 125}, {NOTE_F5, 125},
    {NOTE_G5, 125}, {NOTE_P, 125}, {NOTE_P, 250}, {NOTE_E5, 125},
    {NOTE_C5, 125}, {NOTE_D5, 125}, {NOTE_B4, 125}, {NOTE_P, 125}
};

// Tetris Theme
static const note_t tetris_melody[] = {
    {NOTE_E4, 250}, {NOTE_B4, 250}, {NOTE_C5, 250}, {NOTE_D5, 250},
    {NOTE_C5, 250}, {NOTE_B4, 250}, {NOTE_A4, 250}, {NOTE_A4, 250},
    {NOTE_C4, 250}, {NOTE_E4, 250}, {NOTE_A4, 250}, {NOTE_B4, 250},
    {NOTE_C5, 250}, {NOTE_D5, 250}, {NOTE_E5, 250}, {NOTE_C5, 250},
    {NOTE_A4, 250}, {NOTE_A4, 250}, {NOTE_D4, 250}, {NOTE_F4, 250},
    {NOTE_A4, 250}, {NOTE_B4, 250}, {NOTE_C5, 250}, {NOTE_D5, 250},
    {NOTE_E5, 250}, {NOTE_C5, 250}, {NOTE_A4, 250}, {NOTE_A4, 250}
};

// Star Wars Theme
static const note_t starwars_melody[] = {
    {NOTE_F4, 250}, {NOTE_F4, 250}, {NOTE_F4, 250}, {NOTE_AS4, 175},
    {NOTE_F5, 125}, {NOTE_DS5, 250}, {NOTE_D5, 250}, {NOTE_C5, 250},
    {NOTE_AS4, 125}, {NOTE_A4, 125}, {NOTE_GS4, 250}, {NOTE_G4, 250},
    {NOTE_F4, 250}, {NOTE_AS4, 175}, {NOTE_A4, 125}, {NOTE_GS4, 250},
    {NOTE_G4, 250}, {NOTE_DS4, 250}, {NOTE_D4, 250}, {NOTE_C4, 250}
};

// Happy Birthday
static const note_t birthday_melody[] = {
    {NOTE_C4, 125}, {NOTE_C4, 125}, {NOTE_D4, 250}, {NOTE_C4, 250},
    {NOTE_F4, 250}, {NOTE_E4, 500}, {NOTE_C4, 125}, {NOTE_C4, 125},
    {NOTE_D4, 250}, {NOTE_C4, 250}, {NOTE_G4, 250}, {NOTE_F4, 500},
    {NOTE_C4, 125}, {NOTE_C4, 125}, {NOTE_C5, 250}, {NOTE_A4, 250},
    {NOTE_F4, 250}, {NOTE_E4, 250}, {NOTE_D4, 250}, {NOTE_AS4, 125},
    {NOTE_AS4, 125}, {NOTE_A4, 250}, {NOTE_F4, 250}, {NOTE_G4, 250},
    {NOTE_F4, 500}
};

// Game of Thrones Theme
static const note_t got_melody[] = {
    {NOTE_G4, 400}, {NOTE_C5, 400}, {NOTE_G4, 400}, {NOTE_C5, 400},
    {NOTE_G4, 200}, {NOTE_F4, 200}, {NOTE_E4, 200}, {NOTE_D4, 200},
    {NOTE_E4, 200}, {NOTE_F4, 200}, {NOTE_G4, 400}, {NOTE_A4, 200},
    {NOTE_B4, 200}, {NOTE_C5, 200}, {NOTE_D5, 200}, {NOTE_E5, 200},
    {NOTE_F5, 200}, {NOTE_G5, 400}, {NOTE_F5, 200}, {NOTE_E5, 200},
    {NOTE_D5, 200}, {NOTE_C5, 400}, {NOTE_G4, 200}, {NOTE_C5, 600},
    {NOTE_P, 200}, {NOTE_C5, 200}, {NOTE_D5, 200}, {NOTE_E5, 400},
    {NOTE_F5, 200}, {NOTE_E5, 200}, {NOTE_D5, 200}, {NOTE_C5, 400},
    {NOTE_G4, 200}, {NOTE_C5, 600}
};

// Nokia Ringtone
static const note_t nokia_melody[] = {
    {NOTE_E5, 200}, {NOTE_D5, 200}, {NOTE_FS4, 200}, {NOTE_G4, 200},
    {NOTE_C5, 200}, {NOTE_B4, 200}, {NOTE_D4, 200}, {NOTE_E4, 200},
    {NOTE_B4, 400}, {NOTE_A4, 200}, {NOTE_C4, 200}, {NOTE_E4, 200},
    {NOTE_A4, 400}, {NOTE_P, 400},
    {NOTE_E5, 200}, {NOTE_D5, 200}, {NOTE_FS4, 200}, {NOTE_G4, 200},
    {NOTE_C5, 200}, {NOTE_B4, 200}, {NOTE_D4, 200}, {NOTE_E4, 200},
    {NOTE_B4, 400}, {NOTE_A4, 200}, {NOTE_C4, 200}, {NOTE_E4, 200},
    {NOTE_A4, 400}
};

// Megalovania (Undertale)
static const note_t megalovania_melody[] = {
    {NOTE_D5, 150}, {NOTE_D5, 100}, {NOTE_D5, 100}, {NOTE_D5, 200},
    {NOTE_D5, 100}, {NOTE_D5, 100}, {NOTE_D5, 100}, {NOTE_D5, 100},
    {NOTE_DS5, 200}, {NOTE_D5, 200}, {NOTE_C5, 200}, {NOTE_B4, 200},
    {NOTE_G4, 150}, {NOTE_B4, 150}, {NOTE_C5, 400},
    {NOTE_D5, 150}, {NOTE_D5, 100}, {NOTE_D5, 100}, {NOTE_D5, 200},
    {NOTE_D5, 100}, {NOTE_D5, 100}, {NOTE_D5, 100}, {NOTE_D5, 100},
    {NOTE_DS5, 200}, {NOTE_D5, 200}, {NOTE_C5, 200}, {NOTE_B4, 200},
    {NOTE_G4, 150}, {NOTE_B4, 150}, {NOTE_C5, 400},
    {NOTE_D5, 150}, {NOTE_D5, 100}, {NOTE_D5, 100}, {NOTE_D5, 200},
    {NOTE_D5, 100}, {NOTE_D5, 100}, {NOTE_D5, 100}, {NOTE_D5, 100},
    {NOTE_DS5, 200}, {NOTE_D5, 200}, {NOTE_C5, 200}, {NOTE_B4, 200},
    {NOTE_G4, 150}, {NOTE_B4, 150}, {NOTE_C5, 200}, {NOTE_DS5, 200},
    {NOTE_D5, 600}
};

// Doraemon Theme (Doraemon no Uta)
static const note_t doraemon_melody[] = {
    {NOTE_C5, 200}, {NOTE_E5, 200}, {NOTE_G5, 200}, {NOTE_A5, 200},
    {NOTE_G5, 200}, {NOTE_E5, 200}, {NOTE_C5, 200}, {NOTE_D5, 200},
    {NOTE_E5, 200}, {NOTE_F5, 200}, {NOTE_G5, 400},
    {NOTE_A5, 200}, {NOTE_G5, 200}, {NOTE_F5, 200}, {NOTE_E5, 200},
    {NOTE_D5, 200}, {NOTE_C5, 400}, {NOTE_P, 200},
    {NOTE_C5, 200}, {NOTE_D5, 200}, {NOTE_E5, 200}, {NOTE_F5, 200},
    {NOTE_G5, 200}, {NOTE_F5, 200}, {NOTE_E5, 200}, {NOTE_D5, 200},
    {NOTE_C5, 200}, {NOTE_D5, 200}, {NOTE_E5, 200}, {NOTE_F5, 200},
    {NOTE_G5, 200}, {NOTE_A5, 400}, {NOTE_P, 200},
    {NOTE_E5, 200}, {NOTE_F5, 200}, {NOTE_G5, 200}, {NOTE_A5, 200},
    {NOTE_B5, 200}, {NOTE_C6, 400}, {NOTE_A5, 200}, {NOTE_G5, 200},
    {NOTE_E5, 200}, {NOTE_C5, 200}, {NOTE_D5, 200}, {NOTE_E5, 200},
    {NOTE_F5, 200}, {NOTE_G5, 200}, {NOTE_A5, 200}, {NOTE_G5, 200},
    {NOTE_F5, 200}, {NOTE_E5, 200}, {NOTE_D5, 200}, {NOTE_C5, 400}
};

// Take On Me (A-ha)
static const note_t take_on_me_melody[] = {
    {NOTE_F5, 150}, {NOTE_E5, 150}, {NOTE_D5, 150}, {NOTE_C5, 150},
    {NOTE_B4, 150}, {NOTE_A4, 150}, {NOTE_A4, 300}, {NOTE_B4, 150},
    {NOTE_C5, 150}, {NOTE_D5, 150}, {NOTE_E5, 150}, {NOTE_F5, 150},
    {NOTE_E5, 150}, {NOTE_D5, 150}, {NOTE_C5, 150}, {NOTE_B4, 150},
    {NOTE_A4, 150}, {NOTE_B4, 150}, {NOTE_C5, 150}, {NOTE_D5, 150},
    {NOTE_E5, 150}, {NOTE_F5, 150}, {NOTE_E5, 150}, {NOTE_D5, 150},
    {NOTE_C5, 300}, {NOTE_P, 200},
    {NOTE_F5, 150}, {NOTE_E5, 150}, {NOTE_D5, 150}, {NOTE_C5, 150},
    {NOTE_B4, 150}, {NOTE_A4, 150}, {NOTE_A4, 300}, {NOTE_B4, 150},
    {NOTE_C5, 150}, {NOTE_D5, 150}, {NOTE_E5, 150}, {NOTE_F5, 150},
    {NOTE_E5, 150}, {NOTE_D5, 150}, {NOTE_C5, 150}, {NOTE_B4, 150},
    {NOTE_A4, 150}, {NOTE_B4, 150}, {NOTE_C5, 150}, {NOTE_D5, 150},
    {NOTE_E5, 400}
};

static const music_song_t songs[] = {
    {pirates_melody, sizeof(pirates_melody)/sizeof(note_t), "Pirates Theme"},
    {mario_melody, sizeof(mario_melody)/sizeof(note_t), "Mario Theme"},
    {tetris_melody, sizeof(tetris_melody)/sizeof(note_t), "Tetris Theme"},
    {starwars_melody, sizeof(starwars_melody)/sizeof(note_t), "Star Wars"},
    {birthday_melody, sizeof(birthday_melody)/sizeof(note_t), "Happy Birthday"},
    {got_melody, sizeof(got_melody)/sizeof(note_t), "Game of Thrones"},
    {nokia_melody, sizeof(nokia_melody)/sizeof(note_t), "Nokia Ringtone"},
    {megalovania_melody, sizeof(megalovania_melody)/sizeof(note_t), "Megalovania"},
    {take_on_me_melody, sizeof(take_on_me_melody)/sizeof(note_t), "Take On Me"},
    {doraemon_melody, sizeof(doraemon_melody)/sizeof(note_t), "Doraemon Theme"}
};

#define SONG_COUNT (sizeof(songs)/sizeof(music_song_t))

void music_player_init(void)
{
    current_track = MUSIC_NONE;
    music_position = 0;
    music_playing = false;
    last_note_time = 0;
    ESP_LOGI(TAG, "Music player initialized");
}

void music_player_play(music_track_t track)
{
    if (track < 0 || track >= SONG_COUNT) {
        ESP_LOGE(TAG, "Invalid track: %d", track);
        return;
    }
    
    current_track = track;
    music_position = 0;
    music_playing = true;
    last_note_time = xTaskGetTickCount() * portTICK_PERIOD_MS;
    
    if (songs[track].melody[0].frequency > 0) {
        buzzer_on(songs[track].melody[0].frequency);
    } else {
        buzzer_off();
    }
    
    ESP_LOGI(TAG, "Playing track: %s", songs[track].name);
}

void music_player_stop(void)
{
    music_playing = false;
    current_track = MUSIC_NONE;
    music_position = 0;
    buzzer_off();
    ESP_LOGI(TAG, "Music stopped");
}

void music_player_pause(void)
{
    music_playing = false;
    buzzer_off();
    ESP_LOGI(TAG, "Music paused");
}

void music_player_resume(void)
{
    if (current_track != MUSIC_NONE) {
        music_playing = true;
        last_note_time = xTaskGetTickCount() * portTICK_PERIOD_MS;
        ESP_LOGI(TAG, "Music resumed");
    }
}

void music_player_next(void)
{
    if (current_track < SONG_COUNT - 1) {
        music_player_play(current_track + 1);
    } else {
        music_player_play(0); // Loop back to first song
    }
}

void music_player_previous(void)
{
    if (current_track > 0) {
        music_player_play(current_track - 1);
    } else {
        music_player_play(SONG_COUNT - 1); // Loop to last song
    }
}

void music_player_update(void)
{
    if (!music_playing || current_track == MUSIC_NONE) {
        return;
    }
    
    uint32_t current_time = xTaskGetTickCount() * portTICK_PERIOD_MS;
    const music_song_t *song = &songs[current_track];
    
    if (music_position >= song->length) {
        music_player_next();
        return;
    }
    
    const note_t *current_note = &song->melody[music_position];
    
    if (current_time - last_note_time >= current_note->duration) {
        last_note_time = current_time;
        music_position++;
        
        if (music_position < song->length) {
            const note_t *next_note = &song->melody[music_position];
            if (next_note->frequency > 0) {
                buzzer_on(next_note->frequency);
            } else {
                buzzer_off();
            }
        } else {
            buzzer_off();
        }
    }
}

bool music_player_is_playing(void)
{
    return music_playing;
}

music_track_t music_player_get_current_track(void)
{
    return current_track;
}

const char* music_player_get_track_name(music_track_t track)
{
    if (track < 0 || track >= SONG_COUNT) {
        return "Unknown";
    }
    return songs[track].name;
}

int music_player_get_track_count(void)
{
    return SONG_COUNT;
}

int music_player_get_position(void)
{
    if (current_track == MUSIC_NONE) return 0;
    return music_position;
}

int music_player_get_track_length(void)
{
    if (current_track == MUSIC_NONE) return 0;
    return songs[current_track].length;
}
