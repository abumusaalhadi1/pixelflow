#include "../include/audio.h"

#include <stdlib.h>
#include <string.h>

#include "raylib.h"

typedef enum {
    SOUND_EFFECT_NONE = -1,
    SOUND_EFFECT_PLACE_SAND = 0,
    SOUND_EFFECT_PLACE_WATER,
    SOUND_EFFECT_PLACE_STONE,
    SOUND_EFFECT_PLACE_WOOD,
    SOUND_EFFECT_PLACE_ACID,
    SOUND_EFFECT_PLACE_OIL,
    SOUND_EFFECT_PLACE_STEAM,
    SOUND_EFFECT_PLACE_ICE,
    SOUND_EFFECT_REACTION_ACID_DISSOLVE,
    SOUND_EFFECT_REACTION_GUNPOWDER_FUSE,
    SOUND_EFFECT_REACTION_GUNPOWDER_EXPLOSION,
    SOUND_EFFECT_REACTION_STEAM_RELEASE,
    SOUND_EFFECT_REACTION_WOOD_IGNITE,
    SOUND_EFFECT_REACTION_OIL_IGNITE,
    SOUND_EFFECT_REACTION_ICE_MELT,
    SOUND_EFFECT_REACTION_WATER_DRIP,
    SOUND_EFFECT_ERASE,
    SOUND_EFFECT_COUNT
} SoundEffectId;

typedef enum {
    LOOP_EFFECT_FIRE = 0,
    LOOP_EFFECT_LAVA,
    LOOP_EFFECT_COUNT
} LoopEffectId;

typedef struct {
    const char *path;
    float baseVolume;
    float cooldownSeconds;
    float pitchBase;
    float pitchJitter;
    Sound sound;
    bool loaded;
    double lastPlayedAt;
} SoundEffect;

typedef struct {
    const char *path;
    float maxVolume;
    float currentVolume;
    float targetVolume;
    Music music;
    bool loaded;
} LoopEffect;

static SoundEffect g_soundEffects[SOUND_EFFECT_COUNT] = {
    [SOUND_EFFECT_PLACE_SAND] = {
        "resources/audio/sfx_sand.wav", 0.18f, 0.045f, 1.00f, 0.04f, {0}, false, -1.0
    },
    [SOUND_EFFECT_PLACE_WATER] = {
        "resources/audio/sfx_water.wav", 0.18f, 0.060f, 1.00f, 0.05f, {0}, false, -1.0
    },
    [SOUND_EFFECT_PLACE_STONE] = {
        "resources/audio/sfx_stone.wav", 0.21f, 0.085f, 1.00f, 0.03f, {0}, false, -1.0
    },
    [SOUND_EFFECT_PLACE_WOOD] = {
        "resources/audio/sfx_wood_place.wav", 0.20f, 0.085f, 1.00f, 0.04f, {0}, false, -1.0
    },
    [SOUND_EFFECT_PLACE_ACID] = {
        "resources/audio/sfx_acid.wav", 0.17f, 0.080f, 1.04f, 0.05f, {0}, false, -1.0
    },
    [SOUND_EFFECT_PLACE_OIL] = {
        "resources/audio/sfx_oil.wav", 0.18f, 0.100f, 0.96f, 0.04f, {0}, false, -1.0
    },
    [SOUND_EFFECT_PLACE_STEAM] = {
        "resources/audio/sfx_steam.wav", 0.15f, 0.090f, 1.05f, 0.05f, {0}, false, -1.0
    },
    [SOUND_EFFECT_PLACE_ICE] = {
        "resources/audio/sfx_ice.wav", 0.18f, 0.090f, 1.00f, 0.04f, {0}, false, -1.0
    },
    [SOUND_EFFECT_REACTION_ACID_DISSOLVE] = {
        "resources/audio/sfx_acid.wav", 0.21f, 0.080f, 1.08f, 0.06f, {0}, false, -1.0
    },
    [SOUND_EFFECT_REACTION_GUNPOWDER_FUSE] = {
        "resources/audio/sfx_steam.wav", 0.16f, 0.070f, 0.92f, 0.05f, {0}, false, -1.0
    },
    [SOUND_EFFECT_REACTION_GUNPOWDER_EXPLOSION] = {
        "resources/audio/sfx_gunpowder_explode.wav", 0.42f, 0.180f, 1.00f, 0.03f, {0}, false, -1.0
    },
    [SOUND_EFFECT_REACTION_STEAM_RELEASE] = {
        "resources/audio/sfx_steam.wav", 0.22f, 0.060f, 1.02f, 0.05f, {0}, false, -1.0
    },
    [SOUND_EFFECT_REACTION_WOOD_IGNITE] = {
        "resources/audio/sfx_wood_burn.wav", 0.24f, 0.090f, 1.00f, 0.05f, {0}, false, -1.0
    },
    [SOUND_EFFECT_REACTION_OIL_IGNITE] = {
        "resources/audio/sfx_wood_burn.wav", 0.26f, 0.090f, 0.92f, 0.04f, {0}, false, -1.0
    },
    [SOUND_EFFECT_REACTION_ICE_MELT] = {
        "resources/audio/sfx_ice.wav", 0.16f, 0.080f, 0.96f, 0.05f, {0}, false, -1.0
    },
    [SOUND_EFFECT_REACTION_WATER_DRIP] = {
        "resources/audio/sfx_water_drip.wav", 0.12f, 0.900f, 1.10f, 0.04f, {0}, false, -1.0
    },
    [SOUND_EFFECT_ERASE] = {
        "resources/audio/sfx_stone.wav", 0.15f, 0.050f, 0.88f, 0.02f, {0}, false, -1.0
    }
};

static LoopEffect g_loopEffects[LOOP_EFFECT_COUNT] = {
    [LOOP_EFFECT_FIRE] = {"resources/audio/sfx_fire_loop.ogg", 0.34f, 0.0f, 0.0f, {0}, false},
    [LOOP_EFFECT_LAVA] = {"resources/audio/sfx_lava_loop.ogg", 0.38f, 0.0f, 0.0f, {0}, false}
};

static const SoundEffectId g_placementEffectByParticle[PARTICLE_COUNT] = {
    [PARTICLE_EMPTY] = SOUND_EFFECT_NONE,
    [PARTICLE_SAND] = SOUND_EFFECT_PLACE_SAND,
    [PARTICLE_WATER] = SOUND_EFFECT_PLACE_WATER,
    [PARTICLE_STONE] = SOUND_EFFECT_PLACE_STONE,
    [PARTICLE_FIRE] = SOUND_EFFECT_NONE,
    [PARTICLE_SMOKE] = SOUND_EFFECT_NONE,
    [PARTICLE_WOOD] = SOUND_EFFECT_PLACE_WOOD,
    [PARTICLE_ACID] = SOUND_EFFECT_PLACE_ACID,
    [PARTICLE_OIL] = SOUND_EFFECT_PLACE_OIL,
    [PARTICLE_STEAM] = SOUND_EFFECT_PLACE_STEAM,
    [PARTICLE_LAVA] = SOUND_EFFECT_NONE,
    [PARTICLE_GUNPOWDER] = SOUND_EFFECT_NONE,
    [PARTICLE_ICE] = SOUND_EFFECT_PLACE_ICE
};

static const SoundEffectId g_reactionEffectByEvent[AUDIO_EVENT_COUNT] = {
    [AUDIO_EVENT_ACID_DISSOLVE] = SOUND_EFFECT_REACTION_ACID_DISSOLVE,
    [AUDIO_EVENT_GUNPOWDER_FUSE] = SOUND_EFFECT_REACTION_GUNPOWDER_FUSE,
    [AUDIO_EVENT_GUNPOWDER_EXPLOSION] = SOUND_EFFECT_REACTION_GUNPOWDER_EXPLOSION,
    [AUDIO_EVENT_STEAM_RELEASE] = SOUND_EFFECT_REACTION_STEAM_RELEASE,
    [AUDIO_EVENT_WOOD_IGNITE] = SOUND_EFFECT_REACTION_WOOD_IGNITE,
    [AUDIO_EVENT_OIL_IGNITE] = SOUND_EFFECT_REACTION_OIL_IGNITE,
    [AUDIO_EVENT_ICE_MELT] = SOUND_EFFECT_REACTION_ICE_MELT,
    [AUDIO_EVENT_WATER_DRIP] = SOUND_EFFECT_REACTION_WATER_DRIP
};

static int g_frameMotion[PARTICLE_COUNT];
static bool g_audioInitialized = false;
static bool g_audioReady = false;

/*
 * clamp01 keeps one control value inside the 0-1 range.
 */
static float clamp01(float value) {
    if (value < 0.0f) {
        return 0.0f;
    }

    if (value > 1.0f) {
        return 1.0f;
    }

    return value;
}

/*
 * clampRange keeps one floating-point value inside a custom range.
 */
static float clampRange(float value, float minimum, float maximum) {
    if (value < minimum) {
        return minimum;
    }

    if (value > maximum) {
        return maximum;
    }

    return value;
}

/*
 * clearFrameActivity forgets per-frame motion after each audio update.
 */
static void clearFrameActivity(void) {
    memset(g_frameMotion, 0, sizeof(g_frameMotion));
}

/*
 * scaledVolume grows gently with intensity while keeping sounds controlled.
 */
static float scaledVolume(const SoundEffect *effect, int intensity) {
    float multiplier;

    if (intensity < 1) {
        intensity = 1;
    }

    multiplier = 1.0f + ((float)(intensity - 1) * 0.12f);
    if (multiplier > 1.6f) {
        multiplier = 1.6f;
    }

    return clamp01(effect->baseVolume * multiplier);
}

/*
 * randomPitch adds a little variation so repeated samples feel less robotic.
 */
static float randomPitch(const SoundEffect *effect) {
    float offset = 0.0f;

    if (effect->pitchJitter > 0.0f) {
        offset = (((float)rand() / (float)RAND_MAX) * 2.0f) - 1.0f;
        offset *= effect->pitchJitter;
    }

    return clampRange(effect->pitchBase + offset, 0.75f, 1.25f);
}

/*
 * readyToPlay enforces one cooldown window for repeated sounds.
 */
static bool readyToPlay(double *lastPlayedAt, float cooldownSeconds) {
    double now;

    if (!g_audioReady) {
        return false;
    }

    now = GetTime();
    if (*lastPlayedAt >= 0.0 && (now - *lastPlayedAt) < cooldownSeconds) {
        return false;
    }

    *lastPlayedAt = now;
    return true;
}

/*
 * loadSoundEffect loads one recorded one-shot if the asset file is present.
 */
static void loadSoundEffect(SoundEffect *effect) {
    effect->loaded = false;
    effect->lastPlayedAt = -1.0;

    if (effect->path == NULL || !FileExists(effect->path)) {
        return;
    }

    effect->sound = LoadSound(effect->path);
    effect->loaded = (effect->sound.frameCount > 0);

    if (effect->loaded) {
        SetSoundVolume(effect->sound, effect->baseVolume);
    }
}

/*
 * unloadSoundEffect frees one recorded one-shot.
 */
static void unloadSoundEffect(SoundEffect *effect) {
    if (!effect->loaded) {
        return;
    }

    UnloadSound(effect->sound);
    effect->sound = (Sound){0};
    effect->loaded = false;
    effect->lastPlayedAt = -1.0;
}

/*
 * loadLoopEffect loads one loopable ambience stream when the asset exists.
 */
static void loadLoopEffect(LoopEffect *effect) {
    effect->loaded = false;
    effect->currentVolume = 0.0f;
    effect->targetVolume = 0.0f;

    if (effect->path == NULL || !FileExists(effect->path)) {
        return;
    }

    effect->music = LoadMusicStream(effect->path);
    effect->loaded = (effect->music.frameCount > 0);

    if (effect->loaded) {
        effect->music.looping = true;
        SetMusicVolume(effect->music, 0.0f);
        PlayMusicStream(effect->music);
    }
}

/*
 * unloadLoopEffect stops and frees one loopable ambience stream.
 */
static void unloadLoopEffect(LoopEffect *effect) {
    if (!effect->loaded) {
        return;
    }

    StopMusicStream(effect->music);
    UnloadMusicStream(effect->music);
    effect->music = (Music){0};
    effect->loaded = false;
    effect->currentVolume = 0.0f;
    effect->targetVolume = 0.0f;
}

/*
 * playSoundEffect plays one recorded sample with per-effect cooldown handling.
 */
static void playSoundEffect(SoundEffectId effectId, int intensity) {
    SoundEffect *effect;

    if (effectId < 0 || effectId >= SOUND_EFFECT_COUNT) {
        return;
    }

    effect = &g_soundEffects[effectId];
    if (!effect->loaded || !readyToPlay(&effect->lastPlayedAt, effect->cooldownSeconds)) {
        return;
    }

    SetSoundPitch(effect->sound, randomPitch(effect));
    SetSoundVolume(effect->sound, scaledVolume(effect, intensity));
    PlaySound(effect->sound);
}

/*
 * updateLoopEffect keeps one recorded loop playing and smoothly fades volume.
 */
static void updateLoopEffect(LoopEffect *effect) {
    if (!g_audioReady || !effect->loaded) {
        return;
    }

    if (!IsMusicStreamPlaying(effect->music)) {
        PlayMusicStream(effect->music);
    }

    UpdateMusicStream(effect->music);
    effect->currentVolume += (effect->targetVolume - effect->currentVolume) * 0.12f;

    if (effect->currentVolume < 0.001f && effect->targetVolume < 0.001f) {
        effect->currentVolume = 0.0f;
    }

    SetMusicVolume(effect->music, effect->currentVolume);
}

/*
 * countLoopParticles scans the grid for fire and lava so loops can react to density.
 */
static void countLoopParticles(const Grid *grid, int *fireCount, int *lavaCount) {
    int x;
    int y;

    *fireCount = 0;
    *lavaCount = 0;

    if (grid == NULL) {
        return;
    }

    for (y = 0; y < grid->height; y++) {
        for (x = 0; x < grid->width; x++) {
            ParticleType type = grid->cells[y][x].type;

            if (type == PARTICLE_FIRE) {
                (*fireCount)++;
            } else if (type == PARTICLE_LAVA) {
                (*lavaCount)++;
            }
        }
    }
}

/*
 * loopTargetVolume converts material density and motion into a loop volume target.
 */
static float loopTargetVolume(float maxVolume, int particleCount, float densityDivisor, int motionCount, float motionDivisor) {
    float densityLevel = clamp01((float)particleCount / densityDivisor);
    float motionLevel = clamp01((float)motionCount / motionDivisor);
    float combinedLevel = clamp01(densityLevel + (motionLevel * 0.40f));

    return combinedLevel * maxVolume;
}

bool initAudioSystem(void) {
    int i;

    if (g_audioInitialized) {
        return g_audioReady;
    }

    g_audioInitialized = true;
    clearFrameActivity();

    if (!IsAudioDeviceReady()) {
        InitAudioDevice();
    }

    g_audioReady = IsAudioDeviceReady();
    if (!g_audioReady) {
        return false;
    }

    SetMasterVolume(0.78f);

    for (i = 0; i < SOUND_EFFECT_COUNT; i++) {
        loadSoundEffect(&g_soundEffects[i]);
    }

    for (i = 0; i < LOOP_EFFECT_COUNT; i++) {
        loadLoopEffect(&g_loopEffects[i]);
    }

    return true;
}

void shutdownAudioSystem(void) {
    int i;

    if (!g_audioInitialized) {
        return;
    }

    if (g_audioReady) {
        for (i = 0; i < SOUND_EFFECT_COUNT; i++) {
            unloadSoundEffect(&g_soundEffects[i]);
        }

        for (i = 0; i < LOOP_EFFECT_COUNT; i++) {
            unloadLoopEffect(&g_loopEffects[i]);
        }
    }

    if (IsAudioDeviceReady()) {
        CloseAudioDevice();
    }

    clearFrameActivity();
    g_audioReady = false;
    g_audioInitialized = false;
}

void playParticlePlacementSound(ParticleType type, int changedCells) {
    if (type <= PARTICLE_EMPTY || type >= PARTICLE_COUNT || changedCells <= 0) {
        return;
    }

    playSoundEffect(g_placementEffectByParticle[type], changedCells);
}

void playEraseSound(int changedCells) {
    if (changedCells <= 0) {
        return;
    }

    playSoundEffect(SOUND_EFFECT_ERASE, changedCells);
}

void recordParticleMotion(ParticleType type, int deltaX, int deltaY) {
    if (type <= PARTICLE_EMPTY || type >= PARTICLE_COUNT) {
        return;
    }

    g_frameMotion[type] += abs(deltaX) + abs(deltaY);
}

void playParticleReactionSound(AudioEventType eventType, int intensity) {
    if (eventType < 0 || eventType >= AUDIO_EVENT_COUNT || intensity <= 0) {
        return;
    }

    playSoundEffect(g_reactionEffectByEvent[eventType], intensity);
}

void updateAmbientParticleAudio(const Grid *grid) {
    int fireCount;
    int lavaCount;

    countLoopParticles(grid, &fireCount, &lavaCount);

    g_loopEffects[LOOP_EFFECT_FIRE].targetVolume = loopTargetVolume(
        g_loopEffects[LOOP_EFFECT_FIRE].maxVolume,
        fireCount,
        180.0f,
        g_frameMotion[PARTICLE_FIRE],
        36.0f);

    g_loopEffects[LOOP_EFFECT_LAVA].targetVolume = loopTargetVolume(
        g_loopEffects[LOOP_EFFECT_LAVA].maxVolume,
        lavaCount,
        120.0f,
        g_frameMotion[PARTICLE_LAVA],
        12.0f);

    updateLoopEffect(&g_loopEffects[LOOP_EFFECT_FIRE]);
    updateLoopEffect(&g_loopEffects[LOOP_EFFECT_LAVA]);
    clearFrameActivity();
}
