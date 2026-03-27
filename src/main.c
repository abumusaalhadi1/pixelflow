#include "raylib.h"

#include <stdlib.h>
#include <time.h>

#include "../include/audio.h"
#include "../include/grid.h"
#include "../include/game.h"

int main(void) {
    const int screenWidth = GRID_WIDTH * CELL_SIZE;
    const int screenHeight = GRID_HEIGHT * CELL_SIZE;
    GameState game;

    InitWindow(screenWidth, screenHeight, "PixelFlow");
    SetTargetFPS(60);
    srand((unsigned int)time(NULL));
    initAudioSystem();
    loadUIFont();
    initGame(&game);

    while (!WindowShouldClose()) {
        updateGame(&game);

        BeginDrawing();
        drawGame(&game);
        EndDrawing();
    }

    unloadUIFont();
    shutdownAudioSystem();
    CloseWindow();
    return 0;
}
