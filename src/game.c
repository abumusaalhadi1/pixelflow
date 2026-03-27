#include "../include/game.h"

#include <stdio.h>
#include <string.h>

#include "raylib.h"

#include "../include/audio.h"
#include "../include/level.h"
#include "../include/physics.h"
#include "../include/render.h"

#define HUD_HEIGHT 112

/*
 * pointInRect returns true when the mouse is inside one UI rectangle.
 */
static bool pointInRect(Vector2 point, Rectangle rect) {
    return CheckCollisionPointRec(point, rect);
}

/*
 * drawTextCentered renders one label centered inside a rectangle.
 */
static void drawTextCentered(Rectangle rect, const char *text, int fontSize, Color color) {
    int textWidth = measureUIHeadingText(text, fontSize);
    int x = (int)(rect.x + (rect.width - (float)textWidth) * 0.5f);
    int y = (int)(rect.y + (rect.height - (float)fontSize) * 0.5f);

    drawUIHeadingText(text, x, y, fontSize, color);
}

/*
 * copyTrimmedSpan copies one substring while trimming edge spaces.
 */
static int copyTrimmedSpan(char *dest, size_t destSize, const char *src, int start, int end) {
    int length;

    if (destSize == 0) {
        return 0;
    }

    while (start < end && src[start] == ' ') {
        start++;
    }

    while (end > start && src[end - 1] == ' ') {
        end--;
    }

    length = end - start;
    if (length < 0) {
        length = 0;
    }

    if ((size_t)length >= destSize) {
        length = (int)destSize - 1;
    }

    if (length > 0) {
        memcpy(dest, src + start, (size_t)length);
    }
    dest[length] = '\0';
    return length;
}

/*
 * wrappedLineBreak returns the next safe word-wrapped break index.
 */
static int wrappedLineBreak(const char *text, int start, int fontSize, int maxWidth) {
    char segment[512];
    int length = (int)strlen(text);
    int lastSpace = -1;
    int end;

    if (maxWidth <= 0) {
        return start;
    }

    for (end = start; end < length; end++) {
        if (text[end] == '\n') {
            return end;
        }

        if (text[end] == ' ') {
            lastSpace = end;
        }

        copyTrimmedSpan(segment, sizeof(segment), text, start, end + 1);
        if (measureUIFontText(segment, fontSize) > maxWidth) {
            if (lastSpace >= start) {
                return lastSpace;
            }

            if (end > start) {
                return end;
            }

            return end + 1;
        }
    }

    return length;
}

/*
 * drawWrappedText renders multiline wrapped text inside a bounding box.
 */
static int drawWrappedText(Rectangle bounds, const char *text, int fontSize, int lineSpacing, Color color) {
    char line[512];
    int start = 0;
    int length = (int)strlen(text);
    int y = (int)bounds.y;

    while (start < length) {
        int end;

        while (start < length && text[start] == ' ') {
            start++;
        }

        if (start >= length) {
            break;
        }

        if (text[start] == '\n') {
            start++;
            y += fontSize + lineSpacing;
            continue;
        }

        end = wrappedLineBreak(text, start, fontSize, (int)bounds.width);
        if (end <= start) {
            break;
        }

        copyTrimmedSpan(line, sizeof(line), text, start, end);
        if (line[0] != '\0') {
            if (y + fontSize > (int)(bounds.y + bounds.height)) {
                break;
            }

            drawUIFontText(line, (int)bounds.x, y, fontSize, color);
            y += fontSize + lineSpacing;
        }

        start = end;
        if (start < length && text[start] == '\n') {
            start++;
        }
    }

    return y - (int)bounds.y;
}

/*
 * particlePreviewColor returns one simple color per particle for HUD buttons.
 */
static Color particlePreviewColor(ParticleType type) {
    if (type == PARTICLE_SAND) {
        return (Color){200, 184, 132, 255};
    }
    if (type == PARTICLE_WATER) {
        return (Color){70, 150, 255, 255};
    }
    if (type == PARTICLE_STONE) {
        return (Color){120, 120, 120, 255};
    }
    if (type == PARTICLE_FIRE) {
        return (Color){255, 120, 20, 255};
    }
    if (type == PARTICLE_WOOD) {
        return (Color){148, 88, 40, 255};
    }
    if (type == PARTICLE_ACID) {
        return (Color){70, 210, 80, 255};
    }
    if (type == PARTICLE_OIL) {
        return (Color){150, 110, 30, 255};
    }
    if (type == PARTICLE_STEAM) {
        return (Color){220, 225, 235, 255};
    }
    if (type == PARTICLE_LAVA) {
        return (Color){255, 70, 25, 255};
    }
    if (type == PARTICLE_GUNPOWDER) {
        return (Color){90, 80, 100, 255};
    }
    if (type == PARTICLE_ICE) {
        return (Color){190, 235, 255, 255};
    }

    return RAYWHITE;
}

/*
 * particleShortLabel returns a compact 3-letter label for tight HUD buttons.
 */
static const char *particleShortLabel(ParticleType type) {
    if (type == PARTICLE_SAND) {
        return "SAN";
    }
    if (type == PARTICLE_WATER) {
        return "WAT";
    }
    if (type == PARTICLE_STONE) {
        return "STN";
    }
    if (type == PARTICLE_FIRE) {
        return "FIR";
    }
    if (type == PARTICLE_WOOD) {
        return "WOD";
    }
    if (type == PARTICLE_ACID) {
        return "ACD";
    }
    if (type == PARTICLE_OIL) {
        return "OIL";
    }
    if (type == PARTICLE_STEAM) {
        return "STM";
    }
    if (type == PARTICLE_LAVA) {
        return "LAV";
    }
    if (type == PARTICLE_GUNPOWDER) {
        return "GUN";
    }
    if (type == PARTICLE_ICE) {
        return "ICE";
    }

    return "ER";
}

/*
 * particleHotkeyLabel returns the matching keyboard shortcut for a particle.
 */
static const char *particleHotkeyLabel(ParticleType type) {
    if (type == PARTICLE_SAND) {
        return "1";
    }
    if (type == PARTICLE_WATER) {
        return "2";
    }
    if (type == PARTICLE_STONE) {
        return "3";
    }
    if (type == PARTICLE_FIRE) {
        return "4";
    }
    if (type == PARTICLE_WOOD) {
        return "5";
    }
    if (type == PARTICLE_ACID) {
        return "6";
    }
    if (type == PARTICLE_OIL) {
        return "7";
    }
    if (type == PARTICLE_STEAM) {
        return "8";
    }
    if (type == PARTICLE_LAVA) {
        return "9";
    }
    if (type == PARTICLE_GUNPOWDER) {
        return "G";
    }
    if (type == PARTICLE_ICE) {
        return "I";
    }

    return "0";
}

/*
 * toolbarButtonRect returns one compact challenge toolbar button rectangle.
 */
static Rectangle toolbarButtonRect(int slotIndex) {
    return (Rectangle){352.0f + (float)slotIndex * 58.0f, 54.0f, 54.0f, 44.0f};
}

/*
 * drawParticleLegend renders wrapped particle chips inside one panel section.
 */
static void drawParticleLegend(Rectangle bounds, const ParticleType *types) {
    int x = (int)bounds.x;
    int y = (int)bounds.y;
    int i;

    for (i = 0; i < MAX_LEVEL_PARTICLES; i++) {
        const char *label;
        Rectangle chip;
        int chipWidth;
        ParticleType type = types[i];

        if (type == PARTICLE_EMPTY) {
            continue;
        }

        label = particleTypeLabel(type);
        chipWidth = measureUIFontText(label, 16) + 42;
        if (x + chipWidth > (int)(bounds.x + bounds.width)) {
            x = (int)bounds.x;
            y += 38;
        }

        chip = (Rectangle){(float)x, (float)y, (float)chipWidth, 28.0f};
        DrawRectangleRounded(chip, 0.24f, 6, (Color){34, 46, 62, 220});
        DrawRectangleRoundedLinesEx(chip, 0.24f, 6, 2.0f, Fade(RAYWHITE, 0.22f));
        DrawCircle(x + 14, y + 14, 7, particlePreviewColor(type));
        drawUIFontText(label, x + 27, y + 6, 16, RAYWHITE);
        x += chipWidth + 10;
    }
}

/*
 * buttonClicked returns true when a button rectangle is clicked.
 */
static bool buttonClicked(Rectangle rect) {
    return pointInRect(GetMousePosition(), rect) && IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
}

/*
 * drawButton draws one clickable button.
 */
static void drawButton(Rectangle rect, const char *label, Color fill, Color border, Color textColor) {
    bool hovered = pointInRect(GetMousePosition(), rect);

    DrawRectangleRounded(rect, 0.18f, 8, hovered ? Fade(fill, 0.95f) : fill);
    DrawRectangleRoundedLinesEx(rect, 0.18f, 8, 2.0f, border);
    drawTextCentered(rect, label, 22, textColor);
}

/*
 * backButtonRect returns the shared small back button rectangle.
 */
static Rectangle backButtonRect(void) {
    return (Rectangle){704.0f, 16.0f, 78.0f, 30.0f};
}

/*
 * quitGameButtonRect returns the challenge HUD quit button rectangle.
 */
static Rectangle quitGameButtonRect(void) {
    return (Rectangle){676.0f, 12.0f, 108.0f, 32.0f};
}

/*
 * resultPanelRect returns the shared win/fail panel bounds.
 */
static Rectangle resultPanelRect(void) {
    return (Rectangle){80.0f, 88.0f, 640.0f, 420.0f};
}

/*
 * resultActionButtonRect centers the outcome buttons within the result panel.
 */
static Rectangle resultActionButtonRect(bool isWin, int actionIndex) {
    const float widths[3] = {170.0f, 210.0f, 170.0f};
    const float gap = 24.0f;
    Rectangle panel = resultPanelRect();
    float totalWidth = widths[0] + widths[1] + gap;
    float x;
    int i;

    if (isWin) {
        totalWidth += widths[2] + gap;
    }

    x = panel.x + (panel.width - totalWidth) * 0.5f;
    for (i = 0; i < actionIndex; i++) {
        x += widths[i] + gap;
    }

    return (Rectangle){x, panel.y + panel.height - 78.0f, widths[actionIndex], 48.0f};
}

/*
 * drawSmallButton draws a compact UI button.
 */
static void drawSmallButton(Rectangle rect, const char *label, Color fill, Color border, Color textColor) {
    bool hovered = pointInRect(GetMousePosition(), rect);

    DrawRectangleRounded(rect, 0.20f, 6, hovered ? Fade(fill, 0.95f) : fill);
    DrawRectangleRoundedLinesEx(rect, 0.20f, 6, 2.0f, border);
    drawTextCentered(rect, label, 16, textColor);
}

/*
 * drawBackButton draws the shared small back button.
 */
static void drawBackButton(void) {
    drawSmallButton(backButtonRect(), "< Back", (Color){46, 52, 64, 255}, GRAY, RAYWHITE);
}

/*
 * drawQuitGameButton draws the in-level quit action.
 */
static void drawQuitGameButton(void) {
    drawSmallButton(
        quitGameButtonRect(),
        "Quit Game",
        (Color){96, 52, 44, 255},
        ORANGE,
        RAYWHITE);
}

/*
 * buildLockedCells marks initial level geometry so players cannot erase it.
 */
static void buildLockedCells(GameState *game) {
    int x;
    int y;

    for (y = 0; y < GRID_HEIGHT; y++) {
        for (x = 0; x < GRID_WIDTH; x++) {
            game->lockedCells[y][x] = (game->grid.cells[y][x].type != PARTICLE_EMPTY);
        }
    }
}

/*
 * gridSignature hashes the current grid so we can detect when a level settles.
 */
static uint64_t gridSignature(const Grid *grid) {
    uint64_t hash = 1469598103934665603ULL;
    int x;
    int y;

    for (y = 0; y < grid->height; y++) {
        for (x = 0; x < grid->width; x++) {
            const Particle *cell = &grid->cells[y][x];
            uint32_t packed = (uint32_t)cell->type |
                ((uint32_t)cell->colorVariant << 8) |
                ((uint32_t)cell->lifetime << 16);

            hash ^= (uint64_t)packed;
            hash *= 1099511628211ULL;
        }
    }

    return hash;
}

/*
 * resetChallengeTracking re-arms the gameplay click guard and stability tracker.
 */
static void resetChallengeTracking(GameState *game) {
    game->challengeArmed = false;
    game->challengeStarted = false;
    game->stableFrames = 0;
    game->lastGridSignature = gridSignature(&game->grid);
}

/*
 * armGameplayAfterRelease waits for the transition click to be released.
 */
static bool armGameplayAfterRelease(GameState *game) {
    if (game->challengeArmed) {
        return true;
    }

    if (IsMouseButtonDown(MOUSE_BUTTON_LEFT) || IsMouseButtonDown(MOUSE_BUTTON_RIGHT)) {
        return false;
    }

    game->challengeArmed = true;
    if (!game->sandboxMode) {
        game->lastGridSignature = gridSignature(&game->grid);
        game->stableFrames = 0;
    }

    return true;
}

/*
 * updateChallengeStability tracks how long the grid has remained unchanged.
 */
static void updateChallengeStability(GameState *game) {
    uint64_t currentSignature = gridSignature(&game->grid);

    if (currentSignature == game->lastGridSignature) {
        game->stableFrames++;
        return;
    }

    game->lastGridSignature = currentSignature;
    game->stableFrames = 0;
}

/*
 * totalBudget returns the starting budget for the active level.
 */
static int totalBudget(const GameState *game) {
    const LevelDef *level = getLevel(game->activeLevel);
    int total = 0;
    int type;

    if (level == NULL) {
        return 0;
    }

    for (type = 0; type < PARTICLE_COUNT; type++) {
        total += level->initialBudgets[type];
    }

    return total;
}

/*
 * remainingBudget returns the remaining placeable particles for the level.
 */
static int remainingBudget(const GameState *game) {
    int total = 0;
    int type;

    for (type = 0; type < PARTICLE_COUNT; type++) {
        total += game->budgetsRemaining[type];
    }

    return total;
}

/*
 * firstSelectableParticle returns the first allowed type with budget.
 */
static ParticleType firstSelectableParticle(const GameState *game) {
    const LevelDef *level;
    int i;

    if (game->sandboxMode) {
        return PARTICLE_SAND;
    }

    level = getLevel(game->activeLevel);
    if (level == NULL) {
        return PARTICLE_SAND;
    }

    for (i = 0; i < MAX_LEVEL_PARTICLES; i++) {
        ParticleType type = level->allowedParticles[i];
        if (type != PARTICLE_EMPTY && game->budgetsRemaining[type] > 0) {
            return type;
        }
    }

    return PARTICLE_EMPTY;
}

/*
 * isParticleAllowed returns true when a level permits one particle type.
 */
static bool isParticleAllowed(const GameState *game, ParticleType type) {
    const LevelDef *level;
    int i;

    if (type == PARTICLE_EMPTY) {
        return true;
    }

    if (game->sandboxMode) {
        return true;
    }

    level = getLevel(game->activeLevel);
    if (level == NULL) {
        return false;
    }

    for (i = 0; i < MAX_LEVEL_PARTICLES; i++) {
        if (level->allowedParticles[i] == type) {
            return game->budgetsRemaining[type] > 0;
        }
    }

    return false;
}

/*
 * sanitizeSelection keeps the currently selected particle valid.
 */
static void sanitizeSelection(GameState *game) {
    if (!isParticleAllowed(game, game->ui.selectedType)) {
        game->ui.selectedType = firstSelectableParticle(game);
    }
}

/*
 * startSandbox enters free-form sandbox mode.
 */
static void startSandbox(GameState *game) {
    game->sandboxMode = true;
    game->currentScreen = SCREEN_GAME;
    game->elapsedFrames = 0;
    game->activeLevel = -1;
    game->lastEarnedStars = 0;
    game->challengeArmed = false;
    game->stableFrames = 0;
    initGrid(&game->grid);
    game->lastGridSignature = gridSignature(&game->grid);
    initUI(&game->ui);
    memset(game->lockedCells, 0, sizeof(game->lockedCells));
}

/*
 * startLevel resets the grid and begins one challenge level.
 */
static void startLevel(GameState *game, int levelIndex) {
    const LevelDef *level = getLevel(levelIndex);
    int type;

    if (level == NULL) {
        return;
    }

    game->sandboxMode = false;
    game->currentScreen = SCREEN_GAME;
    game->activeLevel = levelIndex;
    game->elapsedFrames = 0;
    game->lastEarnedStars = 0;
    initUI(&game->ui);
    setupLevel(levelIndex, &game->grid);

    for (type = 0; type < PARTICLE_COUNT; type++) {
        game->budgetsRemaining[type] = level->initialBudgets[type];
    }

    buildLockedCells(game);
    game->ui.selectedType = firstSelectableParticle(game);
    resetChallengeTracking(game);
}

/*
 * starsForLevel calculates a simple 1-3 star rating.
 */
static int starsForLevel(const GameState *game) {
    const LevelDef *level = getLevel(game->activeLevel);
    int stars = 1;
    int initialBudget = totalBudget(game);
    int budgetLeft = remainingBudget(game);

    if (level == NULL) {
        return 1;
    }

    if (level->timerSeconds == 0 || game->elapsedFrames < (level->timerSeconds * 60 * 3) / 4) {
        stars++;
    }

    if (initialBudget > 0 && budgetLeft >= initialBudget / 3) {
        stars++;
    }

    if (stars > 3) {
        stars = 3;
    }

    return stars;
}

/*
 * completeCurrentLevel records completion and unlocks the next level.
 */
static void completeCurrentLevel(GameState *game, const char *summary) {
    int stars = starsForLevel(game);

    game->completed[game->activeLevel] = true;
    if (stars > game->stars[game->activeLevel]) {
        game->stars[game->activeLevel] = stars;
    }
    if (game->activeLevel + 1 < LEVEL_COUNT) {
        game->unlocked[game->activeLevel + 1] = true;
    }

    game->lastEarnedStars = stars;
    snprintf(game->resultText, sizeof(game->resultText), "%s", summary);
    game->currentScreen = SCREEN_WIN;
}

/*
 * failCurrentLevel stores the reason for a failed run.
 */
static void failCurrentLevel(GameState *game, const char *reason, const char *summary) {
    snprintf(game->resultText, sizeof(game->resultText), "%s %s", reason, summary);
    game->currentScreen = SCREEN_FAIL;
}

/*
 * selectParticleFromKeyboard handles quick particle selection.
 */
static void selectParticleFromKeyboard(GameState *game) {
    if (IsKeyPressed(KEY_ONE) && isParticleAllowed(game, PARTICLE_SAND)) {
        game->ui.selectedType = PARTICLE_SAND;
    } else if (IsKeyPressed(KEY_TWO) && isParticleAllowed(game, PARTICLE_WATER)) {
        game->ui.selectedType = PARTICLE_WATER;
    } else if (IsKeyPressed(KEY_THREE) && isParticleAllowed(game, PARTICLE_STONE)) {
        game->ui.selectedType = PARTICLE_STONE;
    } else if (IsKeyPressed(KEY_FOUR) && isParticleAllowed(game, PARTICLE_FIRE)) {
        game->ui.selectedType = PARTICLE_FIRE;
    } else if (IsKeyPressed(KEY_FIVE) && isParticleAllowed(game, PARTICLE_WOOD)) {
        game->ui.selectedType = PARTICLE_WOOD;
    } else if (IsKeyPressed(KEY_SIX) && isParticleAllowed(game, PARTICLE_ACID)) {
        game->ui.selectedType = PARTICLE_ACID;
    } else if (IsKeyPressed(KEY_SEVEN) && isParticleAllowed(game, PARTICLE_OIL)) {
        game->ui.selectedType = PARTICLE_OIL;
    } else if (IsKeyPressed(KEY_EIGHT) && isParticleAllowed(game, PARTICLE_STEAM)) {
        game->ui.selectedType = PARTICLE_STEAM;
    } else if (IsKeyPressed(KEY_NINE) && isParticleAllowed(game, PARTICLE_LAVA)) {
        game->ui.selectedType = PARTICLE_LAVA;
    } else if (IsKeyPressed(KEY_G) && isParticleAllowed(game, PARTICLE_GUNPOWDER)) {
        game->ui.selectedType = PARTICLE_GUNPOWDER;
    } else if (IsKeyPressed(KEY_I) && isParticleAllowed(game, PARTICLE_ICE)) {
        game->ui.selectedType = PARTICLE_ICE;
    } else if (IsKeyPressed(KEY_ZERO)) {
        game->ui.selectedType = PARTICLE_EMPTY;
    }
}

/*
 * placeOneCell writes or erases one editable cell in challenge mode.
 */
static bool placeOneCell(GameState *game, int x, int y, ParticleType type) {
    Particle current;

    if (!inBounds(&game->grid, x, y)) {
        return false;
    }

    if (game->lockedCells[y][x]) {
        return false;
    }

    current = getParticle(&game->grid, x, y);

    if (type == PARTICLE_EMPTY) {
        if (current.type == PARTICLE_EMPTY) {
            return false;
        }
        setParticle(&game->grid, x, y, createEmptyParticle());
        return true;
    }

    if (!isParticleAllowed(game, type) || game->budgetsRemaining[type] <= 0) {
        return false;
    }

    if (current.type != PARTICLE_EMPTY) {
        return false;
    }

    setParticle(&game->grid, x, y, createParticle(type));
    game->budgetsRemaining[type]--;
    return true;
}

/*
 * paintChallengeGrid applies the current brush while respecting budgets.
 */
static bool paintChallengeGrid(GameState *game) {
    Vector2 mouse = GetMousePosition();
    int centerX;
    int centerY;
    int dx;
    int dy;
    int changedCells = 0;
    bool leftDown;
    bool rightDown;
    bool erasing;

    if (!IsCursorOnScreen() || mouse.y < HUD_HEIGHT) {
        return false;
    }

    leftDown = IsMouseButtonDown(MOUSE_BUTTON_LEFT);
    rightDown = IsMouseButtonDown(MOUSE_BUTTON_RIGHT);
    if (!leftDown && !rightDown) {
        return false;
    }

    centerX = (int)(mouse.x / CELL_SIZE);
    centerY = (int)(mouse.y / CELL_SIZE);
    erasing = rightDown || game->ui.selectedType == PARTICLE_EMPTY;

    for (dy = -1; dy <= 1; dy++) {
        for (dx = -1; dx <= 1; dx++) {
            if ((dx * dx) + (dy * dy) > 1) {
                continue;
            }

            if (erasing) {
                if (placeOneCell(game, centerX + dx, centerY + dy, PARTICLE_EMPTY)) {
                    changedCells++;
                }
            } else {
                if (placeOneCell(game, centerX + dx, centerY + dy, game->ui.selectedType)) {
                    changedCells++;
                }
            }
        }
    }

    if (erasing) {
        playEraseSound(changedCells);
    } else {
        playParticlePlacementSound(game->ui.selectedType, changedCells);
    }

    return changedCells > 0;
}

/*
 * handleToolbarClicks selects particles from the challenge HUD.
 */
static void handleToolbarClicks(GameState *game) {
    const LevelDef *level = getLevel(game->activeLevel);
    int i;

    if (level == NULL) {
        return;
    }

    for (i = 0; i < MAX_LEVEL_PARTICLES; i++) {
        ParticleType type = level->allowedParticles[i];
        Rectangle button = toolbarButtonRect(i);

        if (type == PARTICLE_EMPTY) {
            continue;
        }

        if (buttonClicked(button) && game->budgetsRemaining[type] > 0) {
            game->ui.selectedType = type;
        }
    }
}

/*
 * updateMenu processes the main menu controls.
 */
static void updateMenu(GameState *game) {
    if (buttonClicked((Rectangle){70, 190, 220, 54})) {
        game->currentScreen = SCREEN_LEVEL_SELECT;
    }

    if (buttonClicked((Rectangle){70, 260, 220, 54})) {
        startSandbox(game);
    }

    if (buttonClicked((Rectangle){70, 330, 220, 54})) {
        game->showHowToPlay = !game->showHowToPlay;
    }
}

/*
 * updateLevelSelect handles level card selection and play/back buttons.
 */
static void updateLevelSelect(GameState *game) {
    int i;
    Vector2 mouse = GetMousePosition();

    if (buttonClicked(backButtonRect())) {
        game->currentScreen = SCREEN_MENU;
        return;
    }

    for (i = 0; i < LEVEL_COUNT; i++) {
        Rectangle card = {32.0f + (float)i * 148.0f, 110.0f, 128.0f, 140.0f};
        if (pointInRect(mouse, card) && IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && game->unlocked[i]) {
            game->selectedLevel = i;
        }
    }

    if (game->unlocked[game->selectedLevel] &&
        buttonClicked((Rectangle){560, 500, 180, 48})) {
        startLevel(game, game->selectedLevel);
    }
}

/*
 * updateChallengeGame handles level gameplay and screen transitions.
 */
static void updateChallengeGame(GameState *game) {
    LevelProgress progress;
    bool editedLevel;

    if (buttonClicked(quitGameButtonRect())) {
        game->currentScreen = SCREEN_LEVEL_SELECT;
        return;
    }

    if (IsKeyPressed(KEY_ESCAPE)) {
        game->currentScreen = SCREEN_LEVEL_SELECT;
        return;
    }

    if (IsKeyPressed(KEY_SPACE)) {
        game->ui.isPaused = !game->ui.isPaused;
    }

    if (IsKeyPressed(KEY_R)) {
        startLevel(game, game->activeLevel);
        return;
    }

    if (!armGameplayAfterRelease(game)) {
        return;
    }

    selectParticleFromKeyboard(game);
    handleToolbarClicks(game);
    sanitizeSelection(game);
    editedLevel = paintChallengeGrid(game);

    if (editedLevel && !game->challengeStarted) {
        game->challengeStarted = true;
        game->lastGridSignature = gridSignature(&game->grid);
        game->stableFrames = 0;
    }

    if (game->challengeStarted && !game->ui.isPaused) {
        updatePhysics(&game->grid);
        game->elapsedFrames++;
        updateChallengeStability(game);
    }

    evaluateLevelProgress(game->activeLevel, &game->grid, game->elapsedFrames, &progress);
    if (progress.won) {
        completeCurrentLevel(game, progress.summary);
    } else if (progress.failed) {
        failCurrentLevel(game, progress.failureReason, progress.summary);
    } else if (remainingBudget(game) == 0 && game->stableFrames >= 20) {
        failCurrentLevel(
            game,
            "Out of particles.",
            "You used every available particle before finishing the objective.");
    }
}

/*
 * updateWinOrFail handles retry/next/select actions after a level ends.
 */
static void updateWinOrFail(GameState *game) {
    bool isWin = (game->currentScreen == SCREEN_WIN);

    if (buttonClicked(backButtonRect())) {
        game->currentScreen = SCREEN_LEVEL_SELECT;
        return;
    }

    if (buttonClicked(resultActionButtonRect(isWin, 0))) {
        startLevel(game, game->activeLevel);
        return;
    }

    if (buttonClicked(resultActionButtonRect(isWin, 1))) {
        game->currentScreen = SCREEN_LEVEL_SELECT;
        return;
    }

    if (isWin && game->activeLevel + 1 < LEVEL_COUNT &&
        buttonClicked(resultActionButtonRect(true, 2))) {
        startLevel(game, game->activeLevel + 1);
    }
}

/*
 * drawMenu renders the main menu screen.
 */
static void drawMenu(const GameState *game) {
    static const ParticleType decorative[6] = {
        PARTICLE_SAND, PARTICLE_WATER, PARTICLE_FIRE, PARTICLE_ACID, PARTICLE_LAVA, PARTICLE_ICE
    };
    static const char *helpText =
        "1. Choose Challenge Mode for puzzle levels or Sandbox Mode for free play.\n"
        "2. Pick a material with the toolbar buttons or number keys.\n"
        "3. Paint below the HUD area to solve the objective.\n"
        "4. Right click or press 0 to erase editable cells.";
    int i;

    DrawRectangleGradientV(0, 0, GRID_WIDTH * CELL_SIZE, GRID_HEIGHT * CELL_SIZE, (Color){18, 24, 32, 255}, (Color){36, 54, 72, 255});
    drawUIHeadingText("PixelFlow", 66, 68, 58, RAYWHITE);
    drawUIFontText("A real-time particle simulation where elements interact, evolve, and react.", 70, 132, 24, (Color){200, 212, 226, 255});

    for (i = 0; i < 6; i++) {
        DrawCircle(420 + i * 48, 216, 16, particlePreviewColor(decorative[i]));
    }

    drawButton((Rectangle){70, 190, 220, 54}, "Challenge Mode", (Color){33, 74, 102, 255}, SKYBLUE, RAYWHITE);
    drawButton((Rectangle){70, 260, 220, 54}, "Sandbox Mode", (Color){80, 95, 52, 255}, LIME, RAYWHITE);
    drawButton((Rectangle){70, 330, 220, 54}, "How to Play", (Color){96, 63, 38, 255}, ORANGE, RAYWHITE);

    if (game->showHowToPlay) {
        Rectangle panel = {324.0f, 238.0f, 448.0f, 254.0f};

        DrawRectangleRounded(panel, 0.12f, 8, Fade(BLACK, 0.82f));
        DrawRectangleRoundedLinesEx(panel, 0.12f, 8, 2.0f, SKYBLUE);
        drawUIHeadingText("How to Play", 348, 262, 28, RAYWHITE);
        drawWrappedText((Rectangle){348.0f, 314.0f, 400.0f, 150.0f}, helpText, 20, 8, RAYWHITE);
    }
}

/*
 * drawLevelSelect renders the level cards and detail panel.
 */
static void drawLevelSelect(const GameState *game) {
    const LevelDef *selected = getLevel(game->selectedLevel);
    char timerText[32];
    int i;

    DrawRectangleGradientV(0, 0, GRID_WIDTH * CELL_SIZE, GRID_HEIGHT * CELL_SIZE, (Color){22, 26, 34, 255}, (Color){44, 56, 76, 255});
    drawUIHeadingText("Choose a level", 160, 28, 36, RAYWHITE);
    drawBackButton();

    for (i = 0; i < LEVEL_COUNT; i++) {
        const LevelDef *level = getLevel(i);
        Rectangle card = {32.0f + (float)i * 148.0f, 110.0f, 128.0f, 140.0f};
        Color fill = game->unlocked[i] ? (Color){44, 62, 88, 255} : (Color){40, 40, 46, 255};
        Color border = (i == game->selectedLevel) ? YELLOW : GRAY;

        DrawRectangleRounded(card, 0.12f, 8, fill);
        DrawRectangleRoundedLinesEx(card, 0.12f, 8, 2.0f, border);
        drawUIHeadingText(TextFormat("Level %d", level->levelNumber), (int)card.x + 16, (int)card.y + 16, 22, RAYWHITE);
        drawWrappedText(
            (Rectangle){card.x + 16.0f, card.y + 48.0f, card.width - 32.0f, 38.0f},
            level->name,
            18,
            2,
            (Color){210, 220, 232, 255});
        drawUIFontText(level->difficulty, (int)card.x + 16, (int)card.y + 90, 18, (Color){170, 196, 220, 255});
        if (!game->unlocked[i]) {
            drawUIHeadingText("LOCKED", (int)card.x + 16, (int)card.y + 114, 18, LIGHTGRAY);
        } else if (game->completed[i]) {
            drawUIHeadingText(
                TextFormat("%d star%s", game->stars[i], game->stars[i] == 1 ? "" : "s"),
                (int)card.x + 16,
                (int)card.y + 114,
                18,
                GOLD);
        } else {
            drawUIHeadingText("READY", (int)card.x + 16, (int)card.y + 114, 18, GREEN);
        }
    }

    if (selected != NULL) {
        if (selected->timerSeconds > 0) {
            snprintf(timerText, sizeof(timerText), "Timer: %d s", selected->timerSeconds);
        } else {
            snprintf(timerText, sizeof(timerText), "Timer: none");
        }

        DrawRectangleRounded((Rectangle){40, 292, 720, 260}, 0.08f, 8, Fade(BLACK, 0.62f));
        DrawRectangleRoundedLinesEx((Rectangle){40, 292, 720, 260}, 0.08f, 8, 2.0f, Fade(RAYWHITE, 0.25f));
        drawUIHeadingText(selected->name, 60, 316, 32, RAYWHITE);
        drawUIFontText(selected->difficulty, 62, 356, 22, SKYBLUE);
        drawUIHeadingText("Objective", 62, 394, 20, (Color){214, 224, 236, 255});
        drawWrappedText((Rectangle){62.0f, 420.0f, 254.0f, 76.0f}, selected->description, 22, 6, RAYWHITE);
        drawUIFontText(timerText, 62, 504, 20, LIGHTGRAY);
        drawUIFontText(TextFormat("Best stars: %d", game->stars[game->selectedLevel]), 208, 504, 20, LIGHTGRAY);
        drawUIHeadingText("Allowed particles", 360, 356, 22, RAYWHITE);
        drawParticleLegend((Rectangle){360.0f, 390.0f, 184.0f, 120.0f}, selected->allowedParticles);

        if (game->unlocked[game->selectedLevel]) {
            drawButton((Rectangle){560, 500, 180, 48}, "Play Game", (Color){31, 98, 71, 255}, GREEN, RAYWHITE);
        }
    }
}

/*
 * drawProgressBar renders one horizontal level progress bar.
 */
static void drawProgressBar(int x, int y, int width, int height, int value, int goal) {
    int filledWidth = 0;

    if (goal > 0) {
        filledWidth = (width * value) / goal;
        if (filledWidth > width) {
            filledWidth = width;
        }
    }

    DrawRectangle(x, y, width, height, Fade(WHITE, 0.14f));
    DrawRectangle(x, y, filledWidth, height, (Color){80, 180, 120, 255});
    DrawRectangleLines(x, y, width, height, Fade(RAYWHITE, 0.4f));
}

/*
 * drawParticleToolbar renders selectable particles and remaining budgets.
 */
static void drawParticleToolbar(const GameState *game) {
    const LevelDef *level = getLevel(game->activeLevel);
    int i;

    if (level == NULL) {
        return;
    }

    for (i = 0; i < MAX_LEVEL_PARTICLES; i++) {
        ParticleType type = level->allowedParticles[i];
        Rectangle button;
        Color fill;
        Color border;
        const char *budgetText;
        const char *hotkeyLabel;
        int hotkeyWidth;

        if (type == PARTICLE_EMPTY) {
            continue;
        }

        button = toolbarButtonRect(i);
        fill = (game->budgetsRemaining[type] > 0) ? (Color){36, 48, 66, 255} : (Color){30, 30, 34, 255};
        border = (game->ui.selectedType == type) ? YELLOW : Fade(RAYWHITE, 0.35f);
        budgetText = TextFormat("%d", game->budgetsRemaining[type]);
        hotkeyLabel = particleHotkeyLabel(type);
        hotkeyWidth = measureUIHeadingText(hotkeyLabel, 10);

        DrawRectangleRounded(button, 0.14f, 6, fill);
        DrawRectangleRoundedLinesEx(button, 0.14f, 6, 2.0f, border);
        DrawCircle((int)button.x + 12, (int)button.y + 15, 6, particlePreviewColor(type));
        drawUIHeadingText(particleShortLabel(type), (int)button.x + 22, (int)button.y + 9, 11, RAYWHITE);
        drawUIHeadingText(hotkeyLabel, (int)(button.x + button.width) - hotkeyWidth - 5, (int)button.y + 5, 10, SKYBLUE);
        drawTextCentered(
            (Rectangle){button.x, button.y + 23.0f, button.width, 14.0f},
            budgetText,
            12,
            LIGHTGRAY);
    }
}

/*
 * drawChallengeHUD renders the in-game challenge HUD.
 */
static void drawChallengeHUD(const GameState *game) {
    const LevelDef *level = getLevel(game->activeLevel);
    LevelProgress progress;
    const char *stateText;
    Color stateColor;
    char timerText[32];
    int timerLeft = 0;

    if (level == NULL) {
        return;
    }

    evaluateLevelProgress(game->activeLevel, &game->grid, game->elapsedFrames, &progress);
    if (level->timerSeconds > 0) {
        timerLeft = level->timerSeconds - (game->elapsedFrames / 60);
        if (timerLeft < 0) {
            timerLeft = 0;
        }
        snprintf(timerText, sizeof(timerText), "Timer: %ds", timerLeft);
    } else {
        snprintf(timerText, sizeof(timerText), "Timer: none");
    }
    if (!game->challengeArmed) {
        stateText = "Release mouse to start";
        stateColor = ORANGE;
    } else if (game->ui.isPaused) {
        stateText = "Paused";
        stateColor = ORANGE;
    } else {
        stateText = "Running";
        stateColor = GREEN;
    }

    DrawRectangle(0, 0, GRID_WIDTH * CELL_SIZE, HUD_HEIGHT, Fade(BLACK, 0.72f));
    drawUIHeadingText(TextFormat("Level %d", level->levelNumber), 18, 12, 20, SKYBLUE);
    drawUIHeadingText(level->name, 18, 34, 28, RAYWHITE);
    drawUIFontText(TextFormat("Budget left: %d", remainingBudget(game)), 18, 72, 18, LIGHTGRAY);
    drawUIFontText(timerText, 170, 72, 18, LIGHTGRAY);
    drawUIFontText(stateText, 286, 72, 18, stateColor);
    drawUIFontText(TextFormat("%s %d / %d", progress.progressLabel, progress.progressValue, progress.progressGoal), 18, 92, 16, RAYWHITE);
    drawProgressBar(220, 92, 120, 12, progress.progressValue, progress.progressGoal);
    drawUIFontText(TextFormat("Selected: %s", particleTypeLabel(game->ui.selectedType)), 352, 16, 16, YELLOW);
    drawParticleToolbar(game);
    drawQuitGameButton();
}

/*
 * drawWinOrFail renders the outcome screen.
 */
static void drawWinOrFail(const GameState *game) {
    bool isWin = (game->currentScreen == SCREEN_WIN);
    const char *title = isWin ? "Level Complete" : "Challenge Failed";
    Rectangle panel = resultPanelRect();
    int summaryHeight;
    int statsY;

    DrawRectangleGradientV(0, 0, GRID_WIDTH * CELL_SIZE, GRID_HEIGHT * CELL_SIZE, (Color){20, 24, 32, 255}, (Color){34, 42, 56, 255});
    DrawRectangleRounded(panel, 0.08f, 8, Fade(BLACK, 0.60f));
    DrawRectangleRoundedLinesEx(panel, 0.08f, 8, 2.0f, isWin ? Fade(GREEN, 0.70f) : Fade(ORANGE, 0.70f));
    drawUIHeadingText(title, 108, 114, 52, isWin ? GREEN : ORANGE);
    summaryHeight = drawWrappedText((Rectangle){110.0f, 188.0f, 580.0f, 118.0f}, game->resultText, 24, 8, RAYWHITE);
    statsY = 188 + summaryHeight + 16;

    if (isWin) {
        drawUIFontText(TextFormat("Stars earned: %d", game->lastEarnedStars), 110, statsY, 28, GOLD);
        drawUIFontText(TextFormat("Budget remaining: %d", remainingBudget(game)), 110, statsY + 42, 24, LIGHTGRAY);
        drawUIFontText(TextFormat("Time taken: %.1f s", (float)game->elapsedFrames / 60.0f), 110, statsY + 78, 24, LIGHTGRAY);
    } else {
        drawUIFontText(TextFormat("Budget remaining: %d", remainingBudget(game)), 110, statsY, 24, LIGHTGRAY);
        drawUIFontText(TextFormat("Elapsed: %.1f s", (float)game->elapsedFrames / 60.0f), 110, statsY + 36, 24, LIGHTGRAY);
    }

    drawBackButton();
    drawButton(resultActionButtonRect(isWin, 0), "Retry", (Color){70, 78, 88, 255}, GRAY, RAYWHITE);
    drawButton(resultActionButtonRect(isWin, 1), "Level Select", (Color){37, 74, 104, 255}, SKYBLUE, RAYWHITE);
    if (isWin && game->activeLevel + 1 < LEVEL_COUNT) {
        drawButton(resultActionButtonRect(true, 2), "Next Level", (Color){43, 108, 76, 255}, GREEN, RAYWHITE);
    }
}

void initGame(GameState *game) {
    memset(game, 0, sizeof(*game));
    initGrid(&game->grid);
    initUI(&game->ui);
    game->currentScreen = SCREEN_MENU;
    game->selectedLevel = 0;
    game->activeLevel = -1;
    game->unlocked[0] = true;
}

void updateGame(GameState *game) {
    if (game->currentScreen == SCREEN_MENU) {
        updateAmbientParticleAudio(NULL);
        updateMenu(game);
        return;
    }

    if (game->currentScreen == SCREEN_LEVEL_SELECT) {
        updateAmbientParticleAudio(NULL);
        updateLevelSelect(game);
        return;
    }

    if (game->currentScreen == SCREEN_GAME) {
        if (game->sandboxMode) {
            if (buttonClicked(backButtonRect())) {
                game->currentScreen = SCREEN_MENU;
                return;
            }

            if (IsKeyPressed(KEY_ESCAPE)) {
                game->currentScreen = SCREEN_MENU;
                return;
            }

            if (!armGameplayAfterRelease(game)) {
                updateAmbientParticleAudio(&game->grid);
                return;
            }

            handleUIInput(&game->ui, &game->grid);
            if (!game->ui.isPaused) {
                updatePhysics(&game->grid);
            }
        } else {
            updateChallengeGame(game);
        }

        updateAmbientParticleAudio(&game->grid);
        return;
    }

    updateAmbientParticleAudio(NULL);
    updateWinOrFail(game);
}

void drawGame(const GameState *game) {
    if (game->currentScreen == SCREEN_MENU) {
        drawMenu(game);
        return;
    }

    if (game->currentScreen == SCREEN_LEVEL_SELECT) {
        drawLevelSelect(game);
        return;
    }

    if (game->currentScreen == SCREEN_GAME) {
        ClearBackground((Color){18, 24, 32, 255});
        renderGrid(&game->grid);
        if (game->sandboxMode) {
            drawUI(&game->ui);
            drawBackButton();
        } else {
            drawChallengeHUD(game);
        }
        return;
    }

    drawWinOrFail(game);
}
