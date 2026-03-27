#ifndef LEVEL_H
#define LEVEL_H

#include <stddef.h>
#include <stdbool.h>

#include "grid.h"

#define LEVEL_COUNT 5
#define MAX_LEVEL_PARTICLES 6

typedef struct {
    int levelNumber;
    const char *name;
    const char *difficulty;
    const char *description;
    int timerSeconds;
    int initialBudgets[PARTICLE_COUNT];
    ParticleType allowedParticles[MAX_LEVEL_PARTICLES];
} LevelDef;

typedef struct {
    bool won;
    bool failed;
    int progressValue;
    int progressGoal;
    const char *progressLabel;
    char failureReason[64];
    char summary[128];
} LevelProgress;

const LevelDef *getLevel(int index);
int getLevelCount(void);
void setupLevel(int index, Grid *grid);
void evaluateLevelProgress(int index, const Grid *grid, int elapsedFrames, LevelProgress *progress);

#endif
