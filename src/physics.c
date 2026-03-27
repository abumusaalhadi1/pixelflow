#include "../include/physics.h"

#include <stdbool.h>
#include <stdlib.h>

#include "../include/audio.h"

typedef void (*UpdateFunc)(Grid *, int, int, bool[GRID_HEIGHT][GRID_WIDTH]);

static void updateSand(Grid *grid, int x, int y, bool updated[GRID_HEIGHT][GRID_WIDTH]);
static void updateWater(Grid *grid, int x, int y, bool updated[GRID_HEIGHT][GRID_WIDTH]);
static void updateFire(Grid *grid, int x, int y, bool updated[GRID_HEIGHT][GRID_WIDTH]);
static void updateSmoke(Grid *grid, int x, int y, bool updated[GRID_HEIGHT][GRID_WIDTH]);
static void updateAcid(Grid *grid, int x, int y, bool updated[GRID_HEIGHT][GRID_WIDTH]);
static void updateOil(Grid *grid, int x, int y, bool updated[GRID_HEIGHT][GRID_WIDTH]);
static void updateSteam(Grid *grid, int x, int y, bool updated[GRID_HEIGHT][GRID_WIDTH]);
static void updateLava(Grid *grid, int x, int y, bool updated[GRID_HEIGHT][GRID_WIDTH]);
static void updateGunpowder(Grid *grid, int x, int y, bool updated[GRID_HEIGHT][GRID_WIDTH]);
static void updateIce(Grid *grid, int x, int y, bool updated[GRID_HEIGHT][GRID_WIDTH]);
static void explodeGunpowder(Grid *grid, int centerX, int centerY, bool updated[GRID_HEIGHT][GRID_WIDTH]);
static bool igniteGunpowderFuse(Grid *grid, int x, int y, bool updated[GRID_HEIGHT][GRID_WIDTH]);

static const UpdateFunc updateFunctions[PARTICLE_COUNT] = {
    [PARTICLE_EMPTY] = NULL,
    [PARTICLE_SAND] = updateSand,
    [PARTICLE_WATER] = updateWater,
    [PARTICLE_STONE] = NULL,
    [PARTICLE_FIRE] = updateFire,
    [PARTICLE_SMOKE] = updateSmoke,
    [PARTICLE_WOOD] = NULL,
    [PARTICLE_ACID] = updateAcid,
    [PARTICLE_OIL] = updateOil,
    [PARTICLE_STEAM] = updateSteam,
    [PARTICLE_LAVA] = updateLava,
    [PARTICLE_GUNPOWDER] = updateGunpowder,
    [PARTICLE_ICE] = updateIce
};

/*
 * markUpdated flags a cell as handled only when inside grid bounds.
 */
static void markUpdated(const Grid *grid, bool updated[GRID_HEIGHT][GRID_WIDTH], int x, int y) {
    if (!inBounds(grid, x, y)) {
        return;
    }

    updated[y][x] = true;
}

/*
 * replaceParticle writes a fresh particle value into one grid cell.
 */
static void replaceParticle(Grid *grid, int x, int y, ParticleType type, bool updated[GRID_HEIGHT][GRID_WIDTH]) {
    if (!inBounds(grid, x, y)) {
        return;
    }

    if (type == PARTICLE_EMPTY) {
        setParticle(grid, x, y, createEmptyParticle());
    } else {
        setParticle(grid, x, y, createParticle(type));
    }

    markUpdated(grid, updated, x, y);
}

/*
 * isFlammable returns true for materials that can ignite.
 */
static bool isFlammable(ParticleType type) {
    return type == PARTICLE_WOOD || type == PARTICLE_OIL || type == PARTICLE_GUNPOWDER;
}

/*
 * hasIgnitionSourceNearby checks for fire or lava within a square radius.
 */
static bool hasIgnitionSourceNearby(const Grid *grid, int x, int y, int radius) {
    int dx;
    int dy;

    for (dy = -radius; dy <= radius; dy++) {
        for (dx = -radius; dx <= radius; dx++) {
            Particle neighbour;

            if (dx == 0 && dy == 0) {
                continue;
            }

            if (!inBounds(grid, x + dx, y + dy)) {
                continue;
            }

            neighbour = getParticle(grid, x + dx, y + dy);
            if (neighbour.type == PARTICLE_FIRE || neighbour.type == PARTICLE_LAVA) {
                return true;
            }
        }
    }

    return false;
}

/*
 * tryMoveParticle moves a particle when the destination is empty.
 */
static bool tryMoveParticle(
    Grid *grid,
    int fromX,
    int fromY,
    int toX,
    int toY,
    bool updated[GRID_HEIGHT][GRID_WIDTH]
) {
    Particle destination;
    Particle source;

    if (!inBounds(grid, toX, toY) || !inBounds(grid, fromX, fromY)) {
        return false;
    }

    destination = getParticle(grid, toX, toY);
    source = getParticle(grid, fromX, fromY);

    if (destination.type != PARTICLE_EMPTY) {
        return false;
    }

    setParticle(grid, toX, toY, source);
    setParticle(grid, fromX, fromY, createEmptyParticle());
    recordParticleMotion(source.type, toX - fromX, toY - fromY);
    markUpdated(grid, updated, toX, toY);
    return true;
}

/*
 * tryDissolveWithAcid applies material-specific acid reactions.
 */
static bool tryDissolveWithAcid(
    Grid *grid,
    int acidX,
    int acidY,
    int targetX,
    int targetY,
    bool updated[GRID_HEIGHT][GRID_WIDTH]
) {
    Particle acid;
    Particle target;
    int reactionChance;

    if (!inBounds(grid, acidX, acidY) || !inBounds(grid, targetX, targetY)) {
        return false;
    }

    acid = getParticle(grid, acidX, acidY);
    target = getParticle(grid, targetX, targetY);

    if (acid.type != PARTICLE_ACID) {
        return false;
    }

    if (target.type == PARTICLE_EMPTY || target.type == PARTICLE_ACID) {
        return false;
    }

    reactionChance = 24;

    if (target.type == PARTICLE_WOOD) {
        reactionChance = 45;
    } else if (target.type == PARTICLE_STONE) {
        reactionChance = 10;
    } else if (target.type == PARTICLE_WATER) {
        reactionChance = 18;
    } else if (target.type == PARTICLE_OIL) {
        reactionChance = 28;
    } else if (target.type == PARTICLE_ICE) {
        reactionChance = 50;
    } else if (target.type == PARTICLE_GUNPOWDER) {
        reactionChance = 40;
    }

    if ((rand() % 100) >= reactionChance) {
        return false;
    }

    if (target.type == PARTICLE_STONE) {
        replaceParticle(grid, targetX, targetY, PARTICLE_SMOKE, updated);
    } else if (target.type == PARTICLE_WATER || target.type == PARTICLE_ICE) {
        replaceParticle(grid, targetX, targetY, PARTICLE_STEAM, updated);
    } else if (target.type == PARTICLE_OIL) {
        replaceParticle(grid, targetX, targetY, PARTICLE_FIRE, updated);
        playParticleReactionSound(AUDIO_EVENT_OIL_IGNITE, 1);
    } else if (target.type == PARTICLE_GUNPOWDER) {
        igniteGunpowderFuse(grid, targetX, targetY, updated);
    } else if ((rand() % 3) == 0) {
        replaceParticle(grid, targetX, targetY, PARTICLE_SMOKE, updated);
    } else {
        replaceParticle(grid, targetX, targetY, PARTICLE_EMPTY, updated);
    }

    if ((rand() % 100) < 12) {
        replaceParticle(grid, acidX, acidY, PARTICLE_EMPTY, updated);
    }

    playParticleReactionSound(AUDIO_EVENT_ACID_DISSOLVE, 1);
    return true;
}

/*
 * trySwapParticle handles density-based swaps and acid reactions.
 */
static bool trySwapParticle(
    Grid *grid,
    int fromX,
    int fromY,
    int toX,
    int toY,
    bool updated[GRID_HEIGHT][GRID_WIDTH]
) {
    Particle destination;
    Particle source;

    if (!inBounds(grid, toX, toY) || !inBounds(grid, fromX, fromY)) {
        return false;
    }

    destination = getParticle(grid, toX, toY);
    source = getParticle(grid, fromX, fromY);

    if (source.type == PARTICLE_SAND &&
        (destination.type == PARTICLE_WATER || destination.type == PARTICLE_OIL)) {
        setParticle(grid, toX, toY, source);
        setParticle(grid, fromX, fromY, destination);
        recordParticleMotion(source.type, toX - fromX, toY - fromY);
        recordParticleMotion(destination.type, fromX - toX, fromY - toY);
        markUpdated(grid, updated, toX, toY);
        markUpdated(grid, updated, fromX, fromY);
        return true;
    }

    if (source.type == PARTICLE_WATER && destination.type == PARTICLE_OIL) {
        setParticle(grid, toX, toY, source);
        setParticle(grid, fromX, fromY, destination);
        recordParticleMotion(source.type, toX - fromX, toY - fromY);
        recordParticleMotion(destination.type, fromX - toX, fromY - toY);
        markUpdated(grid, updated, toX, toY);
        markUpdated(grid, updated, fromX, fromY);
        return true;
    }

    if (source.type == PARTICLE_OIL && destination.type == PARTICLE_WATER) {
        setParticle(grid, toX, toY, source);
        setParticle(grid, fromX, fromY, destination);
        recordParticleMotion(source.type, toX - fromX, toY - fromY);
        recordParticleMotion(destination.type, fromX - toX, fromY - toY);
        markUpdated(grid, updated, toX, toY);
        markUpdated(grid, updated, fromX, fromY);
        return true;
    }

    if (source.type == PARTICLE_ACID) {
        return tryDissolveWithAcid(grid, fromX, fromY, toX, toY, updated);
    }

    return false;
}

static bool igniteGunpowderFuse(Grid *grid, int x, int y, bool updated[GRID_HEIGHT][GRID_WIDTH]) {
    Particle gunpowder;

    if (!inBounds(grid, x, y)) {
        return false;
    }

    gunpowder = getParticle(grid, x, y);
    if (gunpowder.type != PARTICLE_GUNPOWDER) {
        return false;
    }

    if (gunpowder.lifetime == 0) {
        gunpowder.lifetime = 6 + (rand() % 8);
        setParticle(grid, x, y, gunpowder);
        playParticleReactionSound(AUDIO_EVENT_GUNPOWDER_FUSE, 1);
    }

    markUpdated(grid, updated, x, y);
    return true;
}

/*
 * explodeGunpowder creates a local blast that spreads fire.
 */
static void explodeGunpowder(Grid *grid, int centerX, int centerY, bool updated[GRID_HEIGHT][GRID_WIDTH]) {
    int dx;
    int dy;
    const int radius = 4;

    playParticleReactionSound(AUDIO_EVENT_GUNPOWDER_EXPLOSION, 3);

    for (dy = -radius; dy <= radius; dy++) {
        for (dx = -radius; dx <= radius; dx++) {
            Particle target;
            int targetX = centerX + dx;
            int targetY = centerY + dy;

            if (!inBounds(grid, targetX, targetY)) {
                continue;
            }

            if ((dx * dx) + (dy * dy) > radius * radius) {
                continue;
            }

            target = getParticle(grid, targetX, targetY);

            if (target.type == PARTICLE_STONE) {
                continue;
            }

            if (target.type == PARTICLE_WATER || target.type == PARTICLE_ICE) {
                replaceParticle(grid, targetX, targetY, PARTICLE_STEAM, updated);
                continue;
            }

            if (target.type == PARTICLE_GUNPOWDER && !(targetX == centerX && targetY == centerY)) {
                igniteGunpowderFuse(grid, targetX, targetY, updated);
                continue;
            }

            if (target.type == PARTICLE_EMPTY) {
                if ((rand() % 100) < 60) {
                    replaceParticle(grid, targetX, targetY, PARTICLE_FIRE, updated);
                }
                continue;
            }

            replaceParticle(grid, targetX, targetY, PARTICLE_FIRE, updated);
        }
    }

    replaceParticle(grid, centerX, centerY, PARTICLE_FIRE, updated);
}

/*
 * updateSand applies sand movement rules for one cell.
 */
static void updateSand(Grid *grid, int x, int y, bool updated[GRID_HEIGHT][GRID_WIDTH]) {
    int direction;

    if (tryMoveParticle(grid, x, y, x, y + 1, updated)) {
        return;
    }

    if (trySwapParticle(grid, x, y, x, y + 1, updated)) {
        return;
    }

    direction = (rand() % 2 == 0) ? -1 : 1;
    if (tryMoveParticle(grid, x, y, x + direction, y + 1, updated)) {
        return;
    }

    if (trySwapParticle(grid, x, y, x + direction, y + 1, updated)) {
        return;
    }

    if (tryMoveParticle(grid, x, y, x - direction, y + 1, updated)) {
        return;
    }

    trySwapParticle(grid, x, y, x - direction, y + 1, updated);
}

/*
 * updateWater applies water movement and steam generation.
 */
static void updateWater(Grid *grid, int x, int y, bool updated[GRID_HEIGHT][GRID_WIDTH]) {
    int direction;
    static const int offsetX[4] = {0, 1, 0, -1};
    static const int offsetY[4] = {-1, 0, 1, 0};
    int i;

    for (i = 0; i < 4; i++) {
        Particle neighbour = getParticle(grid, x + offsetX[i], y + offsetY[i]);
        if (neighbour.type == PARTICLE_FIRE || neighbour.type == PARTICLE_LAVA) {
            replaceParticle(grid, x, y, PARTICLE_STEAM, updated);
            playParticleReactionSound(AUDIO_EVENT_STEAM_RELEASE, 1);
            if (neighbour.type == PARTICLE_FIRE && (rand() % 100) < 30) {
                replaceParticle(grid, x + offsetX[i], y + offsetY[i], PARTICLE_SMOKE, updated);
            }
            return;
        }
    }

    if (tryMoveParticle(grid, x, y, x, y + 1, updated)) {
        return;
    }

    if (trySwapParticle(grid, x, y, x, y + 1, updated)) {
        return;
    }

    direction = (rand() % 2 == 0) ? -1 : 1;
    if (tryMoveParticle(grid, x, y, x + direction, y, updated)) {
        return;
    }

    if (tryMoveParticle(grid, x, y, x + direction, y + 1, updated)) {
        return;
    }

    if (trySwapParticle(grid, x, y, x + direction, y + 1, updated)) {
        return;
    }

    if (tryMoveParticle(grid, x, y, x - direction, y + 1, updated)) {
        return;
    }

    trySwapParticle(grid, x, y, x - direction, y + 1, updated);
}

/*
 * updateOil applies oil movement and buoyancy over water.
 */
static void updateOil(Grid *grid, int x, int y, bool updated[GRID_HEIGHT][GRID_WIDTH]) {
    int direction;

    if (trySwapParticle(grid, x, y, x, y - 1, updated)) {
        return;
    }

    direction = (rand() % 2 == 0) ? -1 : 1;
    if (trySwapParticle(grid, x, y, x + direction, y - 1, updated)) {
        return;
    }

    if (tryMoveParticle(grid, x, y, x, y + 1, updated)) {
        return;
    }

    if (tryMoveParticle(grid, x, y, x + direction, y, updated)) {
        return;
    }

    if (tryMoveParticle(grid, x, y, x + direction, y + 1, updated)) {
        return;
    }

    tryMoveParticle(grid, x, y, x - direction, y + 1, updated);
}

/*
 * updateSteam applies fast upward gas movement and lets steam dissipate fully.
 */
static void updateSteam(Grid *grid, int x, int y, bool updated[GRID_HEIGHT][GRID_WIDTH]) {
    Particle steam = getParticle(grid, x, y);
    int direction;

    if (steam.lifetime > 0) {
        steam.lifetime--;
        setParticle(grid, x, y, steam);
    } else {
        replaceParticle(grid, x, y, PARTICLE_EMPTY, updated);
        return;
    }

    direction = (rand() % 2 == 0) ? -1 : 1;
    if (tryMoveParticle(grid, x, y, x, y - 1, updated)) {
        return;
    }

    if (tryMoveParticle(grid, x, y, x + direction, y - 1, updated)) {
        return;
    }

    if (tryMoveParticle(grid, x, y, x + direction, y, updated)) {
        return;
    }

    tryMoveParticle(grid, x, y, x - direction, y - 1, updated);
}

/*
 * updateFire applies upward fire motion and local ignition.
 */
static void updateFire(Grid *grid, int x, int y, bool updated[GRID_HEIGHT][GRID_WIDTH]) {
    Particle fire = getParticle(grid, x, y);
    int dx;
    int dy;
    int direction;

    if (fire.lifetime > 0) {
        fire.lifetime--;
    } else {
        replaceParticle(grid, x, y, PARTICLE_SMOKE, updated);
        return;
    }

    setParticle(grid, x, y, fire);

    for (dy = -1; dy <= 1; dy++) {
        for (dx = -1; dx <= 1; dx++) {
            Particle neighbour;
            int neighbourX = x + dx;
            int neighbourY = y + dy;

            if (dx == 0 && dy == 0) {
                continue;
            }

            if (!inBounds(grid, neighbourX, neighbourY)) {
                continue;
            }

            neighbour = getParticle(grid, neighbourX, neighbourY);
            if (neighbour.type == PARTICLE_EMPTY) {
                continue;
            }

            if (neighbour.type == PARTICLE_WATER || neighbour.type == PARTICLE_ICE) {
                if ((rand() % 100) < 18) {
                    replaceParticle(grid, neighbourX, neighbourY, PARTICLE_STEAM, updated);
                    playParticleReactionSound(AUDIO_EVENT_STEAM_RELEASE, 1);
                }
                continue;
            }

            if (neighbour.type == PARTICLE_GUNPOWDER && (rand() % 100) < 60) {
                igniteGunpowderFuse(grid, neighbourX, neighbourY, updated);
                continue;
            }

            if (neighbour.type == PARTICLE_WOOD) {
                if (dx == 0 && dy == -1 && (rand() % 10) < 2) {
                    replaceParticle(grid, neighbourX, neighbourY, PARTICLE_FIRE, updated);
                    playParticleReactionSound(AUDIO_EVENT_WOOD_IGNITE, 1);
                }
                continue;
            }

            if (neighbour.type == PARTICLE_OIL && (rand() % 100) < 25) {
                replaceParticle(grid, neighbourX, neighbourY, PARTICLE_FIRE, updated);
                playParticleReactionSound(AUDIO_EVENT_OIL_IGNITE, 1);
                continue;
            }
        }
    }

    direction = (rand() % 2 == 0) ? -1 : 1;
    if (tryMoveParticle(grid, x, y, x, y - 1, updated)) {
        return;
    }

    if (tryMoveParticle(grid, x, y, x + direction, y - 1, updated)) {
        return;
    }

    if ((rand() % 100) < 6) {
        replaceParticle(grid, x, y, PARTICLE_SMOKE, updated);
    }
}

/*
 * updateSmoke applies smoke movement rules.
 */
static void updateSmoke(Grid *grid, int x, int y, bool updated[GRID_HEIGHT][GRID_WIDTH]) {
    Particle smoke = getParticle(grid, x, y);
    int direction;

    if (smoke.lifetime > 0) {
        smoke.lifetime--;
        setParticle(grid, x, y, smoke);
    } else {
        replaceParticle(grid, x, y, PARTICLE_EMPTY, updated);
        return;
    }

    direction = (rand() % 2 == 0) ? -1 : 1;
    if (tryMoveParticle(grid, x, y, x, y - 1, updated)) {
        return;
    }

    if (tryMoveParticle(grid, x, y, x + direction, y, updated)) {
        return;
    }

    tryMoveParticle(grid, x, y, x + direction, y - 1, updated);
}

/*
 * trySolidifyLava checks for water contact and cools lava into stone.
 */
static bool trySolidifyLava(Grid *grid, int x, int y, bool updated[GRID_HEIGHT][GRID_WIDTH]) {
    static const int offsetX[4] = {0, 1, 0, -1};
    static const int offsetY[4] = {-1, 0, 1, 0};
    int i;

    for (i = 0; i < 4; i++) {
        Particle neighbour = getParticle(grid, x + offsetX[i], y + offsetY[i]);
        if (neighbour.type == PARTICLE_WATER || neighbour.type == PARTICLE_ICE) {
            replaceParticle(grid, x + offsetX[i], y + offsetY[i], PARTICLE_STEAM, updated);
            replaceParticle(grid, x, y, PARTICLE_STONE, updated);
            playParticleReactionSound(AUDIO_EVENT_STEAM_RELEASE, 1);
            return true;
        }
    }

    return false;
}

/*
 * updateLava applies slow liquid movement and direct ignition reactions.
 */
static void updateLava(Grid *grid, int x, int y, bool updated[GRID_HEIGHT][GRID_WIDTH]) {
    Particle lava = getParticle(grid, x, y);
    int dx;
    int dy;
    int direction;

    if (trySolidifyLava(grid, x, y, updated)) {
        return;
    }

    for (dy = -1; dy <= 1; dy++) {
        for (dx = -1; dx <= 1; dx++) {
            Particle neighbour;

            if (dx == 0 && dy == 0) {
                continue;
            }

            neighbour = getParticle(grid, x + dx, y + dy);
            if (neighbour.type == PARTICLE_EMPTY) {
                continue;
            }

            if (isFlammable(neighbour.type) && (rand() % 100) < 45) {
                if (neighbour.type == PARTICLE_GUNPOWDER) {
                    igniteGunpowderFuse(grid, x + dx, y + dy, updated);
                } else {
                    replaceParticle(grid, x + dx, y + dy, PARTICLE_FIRE, updated);
                }
                if (neighbour.type == PARTICLE_WOOD) {
                    playParticleReactionSound(AUDIO_EVENT_WOOD_IGNITE, 1);
                } else if (neighbour.type == PARTICLE_OIL) {
                    playParticleReactionSound(AUDIO_EVENT_OIL_IGNITE, 1);
                }
            }
        }
    }

    if (lava.lifetime > 0) {
        lava.lifetime--;
        setParticle(grid, x, y, lava);
        return;
    }

    lava.lifetime = 2 + (rand() % 2);
    setParticle(grid, x, y, lava);

    if (tryMoveParticle(grid, x, y, x, y + 1, updated)) {
        return;
    }

    direction = (rand() % 2 == 0) ? -1 : 1;
    if (tryMoveParticle(grid, x, y, x + direction, y + 1, updated)) {
        return;
    }

    if (tryMoveParticle(grid, x, y, x + direction, y, updated)) {
        return;
    }

    tryMoveParticle(grid, x, y, x - direction, y, updated);
}

/*
 * updateGunpowder applies granular motion and explosive ignition.
 */
static void updateGunpowder(Grid *grid, int x, int y, bool updated[GRID_HEIGHT][GRID_WIDTH]) {
    Particle gunpowder = getParticle(grid, x, y);
    int direction;

    if (gunpowder.lifetime > 0) {
        if (gunpowder.lifetime == 1) {
            explodeGunpowder(grid, x, y, updated);
            return;
        }

        gunpowder.lifetime--;
        setParticle(grid, x, y, gunpowder);
        markUpdated(grid, updated, x, y);

        if ((gunpowder.lifetime % 3) == 0) {
            playParticleReactionSound(AUDIO_EVENT_GUNPOWDER_FUSE, 1);
        }
        return;
    }

    if (hasIgnitionSourceNearby(grid, x, y, 1)) {
        igniteGunpowderFuse(grid, x, y, updated);
        return;
    }

    if (tryMoveParticle(grid, x, y, x, y + 1, updated)) {
        return;
    }

    direction = (rand() % 2 == 0) ? -1 : 1;
    if (tryMoveParticle(grid, x, y, x + direction, y + 1, updated)) {
        return;
    }

    tryMoveParticle(grid, x, y, x - direction, y + 1, updated);
}

/*
 * updateAcid applies downward flow and material-specific corrosion.
 */
static void updateAcid(Grid *grid, int x, int y, bool updated[GRID_HEIGHT][GRID_WIDTH]) {
    int direction;

    if (tryMoveParticle(grid, x, y, x, y + 1, updated)) {
        return;
    }

    if (trySwapParticle(grid, x, y, x, y + 1, updated)) {
        return;
    }

    direction = (rand() % 2 == 0) ? -1 : 1;
    if (tryMoveParticle(grid, x, y, x + direction, y, updated)) {
        return;
    }

    if (trySwapParticle(grid, x, y, x + direction, y, updated)) {
        return;
    }

    if (tryMoveParticle(grid, x, y, x + direction, y + 1, updated)) {
        return;
    }

    if (trySwapParticle(grid, x, y, x + direction, y + 1, updated)) {
        return;
    }

    trySwapParticle(grid, x, y, x - direction, y, updated);
}

/*
 * updateIce keeps ice static while slowly freezing adjacent water.
 */
static void updateIce(Grid *grid, int x, int y, bool updated[GRID_HEIGHT][GRID_WIDTH]) {
    static const int offsetX[4] = {0, 1, 0, -1};
    static const int offsetY[4] = {-1, 0, 1, 0};
    int i;

    if (hasIgnitionSourceNearby(grid, x, y, 2)) {
        replaceParticle(grid, x, y, PARTICLE_WATER, updated);
        playParticleReactionSound(AUDIO_EVENT_ICE_MELT, 1);
        return;
    }

    for (i = 0; i < 4; i++) {
        Particle neighbour = getParticle(grid, x + offsetX[i], y + offsetY[i]);
        if (neighbour.type == PARTICLE_WATER && (rand() % 100) < 4) {
            replaceParticle(grid, x + offsetX[i], y + offsetY[i], PARTICLE_ICE, updated);
        }
    }
}

/*
 * updatePhysics applies one simulation step to the whole grid.
 * Uses a dispatch table instead of a long if/else chain.
 */
void updatePhysics(Grid *grid) {
    bool updated[GRID_HEIGHT][GRID_WIDTH] = { false };
    int x;
    int y;

    for (y = grid->height - 1; y >= 0; y--) {
        for (x = 0; x < grid->width; x++) {
            Particle current;
            UpdateFunc updater;

            if (updated[y][x]) {
                continue;
            }

            current = grid->cells[y][x];
            if (current.type == PARTICLE_EMPTY) {
                continue;
            }

            if (current.type >= PARTICLE_COUNT) {
                continue;
            }

            updater = updateFunctions[current.type];
            if (updater != NULL) {
                updater(grid, x, y, updated);
            }
        }
    }
}
