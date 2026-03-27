#include "../include/ui.h"

#include <stdlib.h>

#include "raylib.h"

#include "../include/audio.h"

#define UI_BODY_FONT_PATH "resources/fonts/NotoSans-Regular.ttf"
#define UI_STRONG_FONT_PATH "resources/fonts/NotoSans-Bold.ttf"
#define UI_HEADING_FONT_PATH "resources/fonts/Rajdhani-SemiBold.ttf"
#define UI_FONT_BASE_SIZE 64

static Font g_uiBodyFont;
static Font g_uiStrongFont;
static Font g_uiHeadingFont;
static bool g_uiBodyFontLoaded = false;
static bool g_uiStrongFontLoaded = false;
static bool g_uiHeadingFontLoaded = false;

/*
 * uiBodyFont returns the loaded body font or the Raylib default fallback.
 */
static Font uiBodyFont(void) {
    if (g_uiBodyFontLoaded) {
        return g_uiBodyFont;
    }

    return GetFontDefault();
}

/*
 * uiStrongFont returns the bold body font with body-font fallback.
 */
static Font uiStrongFont(void) {
    if (g_uiStrongFontLoaded) {
        return g_uiStrongFont;
    }

    if (g_uiBodyFontLoaded) {
        return g_uiBodyFont;
    }

    return GetFontDefault();
}

/*
 * uiHeadingFont returns the heading font with a body-font fallback.
 */
static Font uiHeadingFont(void) {
    if (g_uiHeadingFontLoaded) {
        return g_uiHeadingFont;
    }

    if (g_uiBodyFontLoaded) {
        return g_uiBodyFont;
    }

    return GetFontDefault();
}

/*
 * uiBodyFontSpacing keeps body copy readable without blurry tracking.
 */
static float uiBodyFontSpacing(int fontSize) {
    float spacing = (float)((fontSize + 12) / 24);

    if (spacing < 1.0f) {
        spacing = 1.0f;
    }

    return spacing;
}

/*
 * uiHeadingFontSpacing gives Rajdhani a little extra room at title sizes.
 */
static float uiHeadingFontSpacing(int fontSize) {
    if (fontSize >= 34) {
        return 2.0f;
    }

    return 1.0f;
}

/*
 * countFilledCells returns how many cells currently contain particles.
 */
static int countFilledCells(const Grid *grid) {
    int x;
    int y;
    int count = 0;

    for (y = 0; y < grid->height; y++) {
        for (x = 0; x < grid->width; x++) {
            if (grid->cells[y][x].type != PARTICLE_EMPTY) {
                count++;
            }
        }
    }

    return count;
}

/*
 * paintOneCell places one particle and reports whether the visible type changed.
 */
static bool paintOneCell(Grid *grid, int x, int y, ParticleType type) {
    Particle current;

    if (!inBounds(grid, x, y)) {
        return false;
    }

    current = getParticle(grid, x, y);
    setParticle(grid, x, y, createParticle(type));
    return current.type != type;
}

/*
 * eraseOneCell clears one particle and reports whether anything was removed.
 */
static bool eraseOneCell(Grid *grid, int x, int y) {
    Particle current;

    if (!inBounds(grid, x, y)) {
        return false;
    }

    current = getParticle(grid, x, y);
    if (current.type == PARTICLE_EMPTY) {
        return false;
    }

    setParticle(grid, x, y, createEmptyParticle());
    return true;
}

/*
 * loadOneFont loads one TTF asset and sharpens it for pixel rendering.
 */
static bool loadOneFont(const char *path, Font *font) {
    if (!FileExists(path)) {
        return false;
    }

    *font = LoadFontEx(path, UI_FONT_BASE_SIZE, NULL, 0);
    if (font->texture.id == 0) {
        return false;
    }

    SetTextureFilter(font->texture, TEXTURE_FILTER_POINT);
    return true;
}

/*
 * selectParticleFromKeyboard changes selected particle by number keys.
 */
static void selectParticleFromKeyboard(UIState *ui) {
    if (IsKeyPressed(KEY_ONE)) {
        ui->selectedType = PARTICLE_SAND;
    } else if (IsKeyPressed(KEY_TWO)) {
        ui->selectedType = PARTICLE_WATER;
    } else if (IsKeyPressed(KEY_THREE)) {
        ui->selectedType = PARTICLE_STONE;
    } else if (IsKeyPressed(KEY_FOUR)) {
        ui->selectedType = PARTICLE_FIRE;
    } else if (IsKeyPressed(KEY_FIVE)) {
        ui->selectedType = PARTICLE_WOOD;
    } else if (IsKeyPressed(KEY_SIX)) {
        ui->selectedType = PARTICLE_ACID;
    } else if (IsKeyPressed(KEY_SEVEN)) {
        ui->selectedType = PARTICLE_OIL;
    } else if (IsKeyPressed(KEY_EIGHT)) {
        ui->selectedType = PARTICLE_STEAM;
    } else if (IsKeyPressed(KEY_NINE)) {
        ui->selectedType = PARTICLE_LAVA;
    } else if (IsKeyPressed(KEY_G)) {
        ui->selectedType = PARTICLE_GUNPOWDER;
    } else if (IsKeyPressed(KEY_I)) {
        ui->selectedType = PARTICLE_ICE;
    } else if (IsKeyPressed(KEY_ZERO)) {
        ui->selectedType = PARTICLE_EMPTY;
    }
}

/*
 * paintAtMouse writes particles into cells under the mouse brush.
 */
static void paintAtMouse(const UIState *ui, Grid *grid) {
    if (!IsCursorOnScreen()) {
        return;
    }

    Vector2 mouse = GetMousePosition();
    int centerX = (int)(mouse.x / CELL_SIZE);
    int centerY = (int)(mouse.y / CELL_SIZE);
    const int brushRadius = 1;
    int changedCells = 0;
    bool leftDown = IsMouseButtonDown(MOUSE_BUTTON_LEFT);
    bool rightDown = IsMouseButtonDown(MOUSE_BUTTON_RIGHT);

    if (!leftDown && !rightDown) {
        return;
    }

    if (!inBounds(grid, centerX, centerY)) {
        return;
    }

    if (leftDown) {
        if (ui->selectedType == PARTICLE_FIRE) {
            // Approximate a 0.5-sized brush on integer cells: center always, plus one
            // adjacent cell half the time.
            if (paintOneCell(grid, centerX, centerY, ui->selectedType)) {
                changedCells++;
            }
            if (rand() % 2 == 0) {
                int dir = rand() % 4;
                int offsetX[4] = {1, -1, 0, 0};
                int offsetY[4] = {0, 0, 1, -1};
                if (paintOneCell(grid, centerX + offsetX[dir], centerY + offsetY[dir], ui->selectedType)) {
                    changedCells++;
                }
            }

            playParticlePlacementSound(ui->selectedType, changedCells);
            return;
        }

        int dx, dy;
        for (dy = -brushRadius; dy <= brushRadius; dy++) {
            for (dx = -brushRadius; dx <= brushRadius; dx++) {
                if (dx * dx + dy * dy <= brushRadius * brushRadius) {
                    if (paintOneCell(grid, centerX + dx, centerY + dy, ui->selectedType)) {
                        changedCells++;
                    }
                }
            }
        }

        playParticlePlacementSound(ui->selectedType, changedCells);
    }

    if (rightDown) {
        int dx, dy;
        changedCells = 0;
        for (dy = -brushRadius; dy <= brushRadius; dy++) {
            for (dx = -brushRadius; dx <= brushRadius; dx++) {
                if (dx * dx + dy * dy <= brushRadius * brushRadius) {
                    if (eraseOneCell(grid, centerX + dx, centerY + dy)) {
                        changedCells++;
                    }
                }
            }
        }

        playEraseSound(changedCells);
    }
}

/*
 * particleTypeLabel returns a short readable label for UI text.
 */
const char *particleTypeLabel(ParticleType type) {
    if (type == PARTICLE_SAND) {
        return "SAND";
    }

    if (type == PARTICLE_WATER) {
        return "WATER";
    }

    if (type == PARTICLE_STONE) {
        return "STONE";
    }
    
    if (type == PARTICLE_FIRE) {
        return "FIRE";
    }
    
    if (type == PARTICLE_WOOD) {
        return "WOOD";
    }
    
    if (type == PARTICLE_ACID) {
        return "ACID";
    }
    
    if (type == PARTICLE_OIL) {
        return "OIL";
    }

    if (type == PARTICLE_STEAM) {
        return "STEAM";
    }

    if (type == PARTICLE_LAVA) {
        return "LAVA";
    }

    if (type == PARTICLE_GUNPOWDER) {
        return "GUNPOWDER";
    }

    if (type == PARTICLE_ICE) {
        return "ICE";
    }

    return "EMPTY";
}

/*
 * loadUIFont loads the packaged heading and body fonts with safe fallbacks.
 */
bool loadUIFont(void) {
    g_uiBodyFontLoaded = loadOneFont(UI_BODY_FONT_PATH, &g_uiBodyFont);
    g_uiStrongFontLoaded = loadOneFont(UI_STRONG_FONT_PATH, &g_uiStrongFont);
    g_uiHeadingFontLoaded = loadOneFont(UI_HEADING_FONT_PATH, &g_uiHeadingFont);
    return g_uiBodyFontLoaded || g_uiStrongFontLoaded || g_uiHeadingFontLoaded;
}

/*
 * unloadUIFont frees the packaged UI font before shutdown.
 */
void unloadUIFont(void) {
    if (g_uiHeadingFontLoaded) {
        UnloadFont(g_uiHeadingFont);
        g_uiHeadingFontLoaded = false;
    }

    if (g_uiStrongFontLoaded) {
        UnloadFont(g_uiStrongFont);
        g_uiStrongFontLoaded = false;
    }

    if (g_uiBodyFontLoaded) {
        UnloadFont(g_uiBodyFont);
        g_uiBodyFontLoaded = false;
    }
}

/*
 * drawUIFontText renders one string using the shared UI font.
 */
void drawUIFontText(const char *text, int x, int y, int fontSize, Color color) {
    DrawTextEx(
        uiBodyFont(),
        text,
        (Vector2){(float)x, (float)y},
        (float)fontSize,
        uiBodyFontSpacing(fontSize),
        color);
}

/*
 * drawUIHeadingText renders one string using the shared heading font.
 */
void drawUIHeadingText(const char *text, int x, int y, int fontSize, Color color) {
    DrawTextEx(
        uiHeadingFont(),
        text,
        (Vector2){(float)x, (float)y},
        (float)fontSize,
        uiHeadingFontSpacing(fontSize),
        color);
}

/*
 * drawUIStrongText renders one string using the shared bold body font.
 */
void drawUIStrongText(const char *text, int x, int y, int fontSize, Color color) {
    DrawTextEx(
        uiStrongFont(),
        text,
        (Vector2){(float)x, (float)y},
        (float)fontSize,
        uiBodyFontSpacing(fontSize),
        color);
}

/*
 * measureUIFontText returns the width of one string in the shared UI font.
 */
int measureUIFontText(const char *text, int fontSize) {
    return (int)MeasureTextEx(uiBodyFont(), text, (float)fontSize, uiBodyFontSpacing(fontSize)).x;
}

/*
 * measureUIHeadingText returns the width of one string in the shared heading font.
 */
int measureUIHeadingText(const char *text, int fontSize) {
    return (int)MeasureTextEx(uiHeadingFont(), text, (float)fontSize, uiHeadingFontSpacing(fontSize)).x;
}

/*
 * initUI sets default UI state.
 */
void initUI(UIState *ui) {
    ui->selectedType = PARTICLE_SAND;
    ui->isPaused = false;
}

/*
 * handleUIInput reads keyboard and mouse input and paints particles.
 */
void handleUIInput(UIState *ui, Grid *grid) {
    // Pause/Play toggle
    if (IsKeyPressed(KEY_SPACE)) {
        ui->isPaused = !ui->isPaused;
    }
    
    selectParticleFromKeyboard(ui);
    paintAtMouse(ui, grid);

    if (IsKeyPressed(KEY_C)) {
        int clearedCells = countFilledCells(grid);
        resetGrid(grid);
        playEraseSound(clearedCells);
    }
}

/*
 * drawUI draws simple controls and current particle selection.
 */
void drawUI(const UIState *ui) {
    // Background panel
    DrawRectangle(10, 10, 780, 146, (Color){0, 0, 0, 180});
    
    // Controls text
    drawUIStrongText("1:SAND 2:WATER 3:STONE 4:FIRE 5:WOOD 6:ACID 7:OIL", 20, 18, 20, RAYWHITE);
    drawUIStrongText("8:STEAM 9:LAVA G:GUNPOWDER I:ICE 0:ERASE", 20, 48, 20, RAYWHITE);
    drawUIStrongText("C:CLEAR SPACE:PAUSE", 20, 78, 20, RAYWHITE);
    
    // Selected particle
    drawUIStrongText(TextFormat("Selected: %s", particleTypeLabel(ui->selectedType)), 20, 114, 22, YELLOW);
    
    // Pause indicator
    if (ui->isPaused) {
        drawUIStrongText("PAUSED", 340, 114, 22, (Color){255, 100, 100, 255});
    }
    
    // FPS
    int fps = GetFPS();
    drawUIStrongText(TextFormat("FPS: %d", fps), 662, 116, 20, (Color){100, 255, 100, 255});
}
