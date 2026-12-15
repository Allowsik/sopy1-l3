#ifndef TRACKS_H
#define TRACKS_H
// Dane testowe. Ostatni element każdego tekstu musi być NULL.
// Odpowiednik songs.h bez drugiej definicji msleep.
#include <stddef.h>
typedef struct { const char *title; const char *lines[5]; } Song;
enum { SONG_COUNT = 8 };
static const Song songs[SONG_COUNT] = {
    {"Night Bus", {"Last bus at nine", "I walked the line", NULL}},
    {"Red Light", {"Traffic slows", "The river glows", NULL}},
    {"Paper Moon", {"Paper moon", "Cardboard sky", "Hold the ladder", NULL}},
    {"North", {"One small compass", "Two lost friends", NULL}},
    {"Rain", {"Rain on the roof", "Rain on the keys", NULL}},
    {"Echo", {"Call my name", "Once", "Twice", "Again", NULL}},
    {"Daybreak", {"Lights go out", "Day rolls in", NULL}},
    {"Tickets", {"Row thirteen", "Seat sixteen", NULL}}
};
#endif
