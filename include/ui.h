#ifndef UI_H
#define UI_H

#include "raylib.h"

#include "grid.h"

/*
 * UIState stores current tool settings selected by the user.
 */
typedef struct {
    ParticleType selectedType;
    bool isPaused;
} UIState;

/*
 * initUI sets default UI state.
 */
void initUI(UIState *ui);

/*
 * handleUIInput reads keyboard and mouse input and paints particles.
 */
void handleUIInput(UIState *ui, Grid *grid);

/*
 * drawUI draws simple controls and current particle selection.
 */
void drawUI(const UIState *ui);

/*
 * loadUIFont loads the packaged heading and body fonts with safe fallbacks.
 */
bool loadUIFont(void);

/*
 * unloadUIFont frees the packaged UI font before shutdown.
 */
void unloadUIFont(void);

/*
 * drawUIFontText renders one string using the shared UI font.
 */
void drawUIFontText(const char *text, int x, int y, int fontSize, Color color);

/*
 * drawUIHeadingText renders one string using the shared heading font.
 */
void drawUIHeadingText(const char *text, int x, int y, int fontSize, Color color);

/*
 * drawUIStrongText renders one string using the shared bold body font.
 */
void drawUIStrongText(const char *text, int x, int y, int fontSize, Color color);

/*
 * measureUIFontText returns the width of one string in the shared UI font.
 */
int measureUIFontText(const char *text, int fontSize);

/*
 * measureUIHeadingText returns the width of one string in the shared heading font.
 */
int measureUIHeadingText(const char *text, int fontSize);

/*
 * particleTypeLabel returns a short readable label for UI text.
 */
const char *particleTypeLabel(ParticleType type);

#endif
