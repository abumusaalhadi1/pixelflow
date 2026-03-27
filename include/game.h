#ifndef GAME_H
#define GAME_H

#include <stdint.h>

#include "grid.h"
#include "level.h"
#include "ui.h"

typedef enum {
    SCREEN_MENU,
    SCREEN_LEVEL_SELECT,
    SCREEN_GAME,
    SCREEN_WIN,
    SCREEN_FAIL
} ScreenState;

typedef struct {
    Grid grid;
    UIState ui;
    ScreenState currentScreen;
    bool showHowToPlay;
    bool sandboxMode;
    int selectedLevel;
    int activeLevel;
    int elapsedFrames;
    int budgetsRemaining[PARTICLE_COUNT];
    bool lockedCells[GRID_HEIGHT][GRID_WIDTH];
    bool unlocked[LEVEL_COUNT];
    bool completed[LEVEL_COUNT];
    int stars[LEVEL_COUNT];
    int lastEarnedStars;
    bool challengeArmed;
    bool challengeStarted;
    int stableFrames;
    uint64_t lastGridSignature;
    char resultText[160];
} GameState;

void initGame(GameState *game);
void updateGame(GameState *game);
void drawGame(const GameState *game);

#endif
