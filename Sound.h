#ifndef SOUND_H
#define SOUND_H
#include <stdbool.h>
#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
  NOTE_OFF = 0,
  NOTE_C4 = 1,
  NOTE_E4 = 2,
  NOTE_G4 = 3 
} piano_note_t;;

bool Sound_Init(void);
void Sound_Play(piano_note_t note);

#ifdef __cplusplus
}
#endif
#endif
