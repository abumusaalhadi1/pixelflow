#ifndef AUDIO_H
#define AUDIO_H

#include <stdbool.h>

#include "grid.h"

typedef enum {
    AUDIO_EVENT_ACID_DISSOLVE = 0,
    AUDIO_EVENT_GUNPOWDER_FUSE,
    AUDIO_EVENT_GUNPOWDER_EXPLOSION,
    AUDIO_EVENT_STEAM_RELEASE,
    AUDIO_EVENT_WOOD_IGNITE,
    AUDIO_EVENT_OIL_IGNITE,
    AUDIO_EVENT_ICE_MELT,
    AUDIO_EVENT_WATER_DRIP,
    AUDIO_EVENT_COUNT
} AudioEventType;

/*
 * initAudioSystem sets up the shared audio device and recorded sound assets.
 */
bool initAudioSystem(void);

/*
 * shutdownAudioSystem frees loaded sounds and closes the audio device.
 */
void shutdownAudioSystem(void);

/*
 * playParticlePlacementSound plays the selected particle tool sound once.
 */
void playParticlePlacementSound(ParticleType type, int changedCells);

/*
 * playEraseSound plays the erase tool sound once.
 */
void playEraseSound(int changedCells);

/*
 * recordParticleMotion records one successful particle move for looped ambience.
 */
void recordParticleMotion(ParticleType type, int deltaX, int deltaY);

/*
 * playParticleReactionSound plays one non-placement reaction event.
 */
void playParticleReactionSound(AudioEventType eventType, int intensity);

/*
 * updateAmbientParticleAudio refreshes movement-driven particle ambience from the grid.
 */
void updateAmbientParticleAudio(const Grid *grid);

#endif
