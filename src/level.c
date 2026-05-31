#include "../include/level.h"

#include <stdio.h>
#include <string.h>

typedef struct {
    int x;
    int y;
    int width;
    int height;
} GridRect;

static const GridRect LEVEL_ONE_CUP = {61, 82, 26, 23};
static const GridRect LEVEL_TWO_WOOD_PLANK = {40, 58, 80, 5};
static const GridRect LEVEL_THREE_CUP_WALLS = {110, 82, 26, 25};
static const GridRect LEVEL_THREE_CUP = {113, 86, 20, 18};

/* Water source container: left wall, right wall (full), floor — gap left open at bottom center */
static const GridRect LEVEL_THREE_SOURCE_LEFT_WALL  = {10, 28, 3, 34};   /* left wall to floor */
static const GridRect LEVEL_THREE_SOURCE_RIGHT_WALL = {40, 28, 3, 34};   /* right wall to floor */
static const GridRect LEVEL_THREE_SOURCE_ROOF       = {10, 28, 33, 3};   /* top cap */
static const GridRect LEVEL_THREE_SOURCE_FLOOR_L    = {10, 59, 10, 3};   /* floor left of gap */
static const GridRect LEVEL_THREE_SOURCE_FLOOR_R    = {33, 59, 10, 3};   /* floor right of gap */
/* Wood plank plugging the bottom gap (fire burns this to release water) */
static const GridRect LEVEL_THREE_WOOD_PLUG         = {20, 59, 13, 3};
static const GridRect LEVEL_THREE_SOURCE_WATER      = {13, 31, 27, 27};  /* water inside container */
/* Stone channel below the container guiding water right — intentionally short (gap ~20 cells wide) */
static const GridRect LEVEL_THREE_CHANNEL_LEFT      = {13, 68, 47, 3};   /* left part of channel floor */
static const GridRect LEVEL_THREE_CHANNEL_WALL_L    = {13, 62, 3, 8};    /* left channel wall */
/* Gap from x=60 to x=79 — player must bridge this */
static const GridRect LEVEL_THREE_CHANNEL_RIGHT     = {80, 68, 33, 3};   /* right part of channel floor */
static const GridRect LEVEL_THREE_CHANNEL_WALL_R    = {110, 65, 3, 5};   /* right channel wall leading to cup */
static const GridRect LEVEL_FOUR_CUP = {64, 90, 24, 15};
static const GridRect LEVEL_FOUR_FUSE_SHELF = {48, 55, 14, 3};
static const GridRect LEVEL_FOUR_FUSE = {50, 52, 10, 3};
static const GridRect LEVEL_FOUR_BLAST_SHELF = {60, 59, 18, 3};
static const GridRect LEVEL_FOUR_BLAST_CHARGE = {62, 56, 14, 3};
static const GridRect LEVEL_FOUR_WOOD_PLATFORM = {60, 52, 48, 4};
/* Sand hill with wide stable base — triangle shape avoids spawn-time avalanche */
static const GridRect LEVEL_FOUR_SAND_BASE   = {55, 49, 58, 3};  /* wide base row */
static const GridRect LEVEL_FOUR_SAND_MID    = {60, 45, 48, 4};  /* middle rows */
static const GridRect LEVEL_FOUR_SAND_TOP    = {63, 42, 42, 3};  /* top rows */
/* Stone wall separating sand source from cup — forces chain reaction route */
static const GridRect LEVEL_FOUR_BLOCKER_WALL = {60, 62, 3, 35}; /* vertical wall left of cup */
static const GridRect LEVEL_FIVE_WATER_ZONE = {13, 26, 24, 18};
static const GridRect LEVEL_FIVE_SAND_ZONE = {123, 26, 24, 18};
static const GridRect LEVEL_FIVE_FIRE_ZONE = {18, 78, 26, 14};
static const GridRect LEVEL_FIVE_ACID_ZONE = {117, 76, 20, 16};
static const int LEVEL_TWO_BURN_GOAL = 380;
static const int LEVEL_THREE_WATER_GOAL = 90;
static const int LEVEL_THREE_MIN_STONE = 150;
static const int LEVEL_FOUR_SAND_GOAL = 120;
static const int LEVEL_FIVE_WATER_GOAL = 90;
static const int LEVEL_FIVE_SAND_GOAL = 90;
static const int LEVEL_FIVE_FIRE_GOAL = 300;
static const int LEVEL_FIVE_ACID_GOAL = 180;

static const LevelDef levels[LEVEL_COUNT] = {
    {
        1,
        "Fill the Cup",
        "Easy",
        "Pour water until the entire stone cup is full.",
        0,
        {
            [PARTICLE_WATER] = 720,
            [PARTICLE_STONE] = 80
        },
        {PARTICLE_WATER, PARTICLE_STONE, PARTICLE_EMPTY, PARTICLE_EMPTY, PARTICLE_EMPTY, PARTICLE_EMPTY}
    },
    {
        2,
        "Fire Starter",
        "Easy",
        "Burn the full wooden plank before time runs out.",
        25,
        {
            [PARTICLE_FIRE] = 2000
        },
        {PARTICLE_FIRE, PARTICLE_EMPTY, PARTICLE_EMPTY, PARTICLE_EMPTY, PARTICLE_EMPTY, PARTICLE_EMPTY}
    },
    {
        3,
        "Fire Path",
        "Medium",
        "Burn the wooden barrier, then guide water into the cup.",
        0,
        {
            [PARTICLE_FIRE] = 600,
            [PARTICLE_STONE] = 180
        },
        {PARTICLE_FIRE, PARTICLE_STONE, PARTICLE_EMPTY, PARTICLE_EMPTY, PARTICLE_EMPTY, PARTICLE_EMPTY}
    },
    {
        4,
        "Chain Reaction",
        "Hard",
        "Trigger the gunpowder fuse so the sand drops into the cup.",
        30,
        {
            [PARTICLE_FIRE] = 600
        },
        {PARTICLE_FIRE, PARTICLE_EMPTY, PARTICLE_EMPTY, PARTICLE_EMPTY, PARTICLE_EMPTY, PARTICLE_EMPTY}
    },
    {
        5,
        "Elemental Balance",
        "Expert",
        "Complete all four zones with water, sand, fire, and acid.",
        35,
        {
            [PARTICLE_WATER] = 700,
            [PARTICLE_SAND] = 700,
            [PARTICLE_FIRE] = 1500,
            [PARTICLE_ACID] = 500
        },
        {PARTICLE_WATER, PARTICLE_SAND, PARTICLE_FIRE, PARTICLE_ACID, PARTICLE_EMPTY, PARTICLE_EMPTY}
    }
};

/*
 * fillRect writes one material into a rectangular region.
 */
static void fillRect(Grid *grid, GridRect rect, ParticleType type) {
    int x;
    int y;

    for (y = rect.y; y < rect.y + rect.height; y++) {
        for (x = rect.x; x < rect.x + rect.width; x++) {
            setParticle(grid, x, y, createParticle(type));
        }
    }
}

/*
 * buildCup creates a U-shaped container using one wall material.
 */
static void buildCup(Grid *grid, int x, int y, int width, int height, int thickness, ParticleType wallType) {
    fillRect(grid, (GridRect){x, y, thickness, height}, wallType);
    fillRect(grid, (GridRect){x + width - thickness, y, thickness, height}, wallType);
    fillRect(grid, (GridRect){x, y + height - thickness, width, thickness}, wallType);
}

/*
 * countParticlesInRect returns how many matching particles exist in one area.
 */
static int countParticlesInRect(const Grid *grid, GridRect rect, ParticleType type) {
    int count = 0;
    int x;
    int y;

    for (y = rect.y; y < rect.y + rect.height; y++) {
        for (x = rect.x; x < rect.x + rect.width; x++) {
            if (getParticle(grid, x, y).type == type) {
                count++;
            }
        }
    }

    return count;
}

/*
 * countNonParticlesInRect returns how many cells differ from one particle type.
 */
static int countNonParticlesInRect(const Grid *grid, GridRect rect, ParticleType type) {
    int count = 0;
    int x;
    int y;

    for (y = rect.y; y < rect.y + rect.height; y++) {
        for (x = rect.x; x < rect.x + rect.width; x++) {
            if (getParticle(grid, x, y).type != type) {
                count++;
            }
        }
    }

    return count;
}

/*
 * countTypeInWholeGrid counts one particle type across the entire grid.
 */
static int countTypeInWholeGrid(const Grid *grid, ParticleType type) {
    int count = 0;
    int x;
    int y;

    for (y = 0; y < grid->height; y++) {
        for (x = 0; x < grid->width; x++) {
            if (getParticle(grid, x, y).type == type) {
                count++;
            }
        }
    }

    return count;
}

/*
 * initializeProgress clears per-frame level progress output.
 */
static void initializeProgress(LevelProgress *progress) {
    memset(progress, 0, sizeof(*progress));
}

/*
 * setupLevelOne creates the fill-the-cup layout.
 */
static void setupLevelOne(Grid *grid) {
    buildCup(grid, 58, 82, 32, 26, 3, PARTICLE_STONE);
}

/*
 * setupLevelTwo creates the burning-plank layout.
 */
static void setupLevelTwo(Grid *grid) {
    fillRect(grid, LEVEL_TWO_WOOD_PLANK, PARTICLE_WOOD);
    fillRect(grid, (GridRect){36, 62, 6, 25}, PARTICLE_STONE);
    fillRect(grid, (GridRect){118, 62, 6, 25}, PARTICLE_STONE);
}

/*
 * setupLevelThree creates the fire-path puzzle.
 * The water source has a bottom gap plugged by wood; fire burns the plug,
 * releasing water into the channel below. The channel has an intentional gap
 * that the player must bridge with stone to reach the cup.
 */
static void setupLevelThree(Grid *grid) {
    /* Destination cup (right side) */
    buildCup(
        grid,
        LEVEL_THREE_CUP_WALLS.x,
        LEVEL_THREE_CUP_WALLS.y,
        LEVEL_THREE_CUP_WALLS.width,
        LEVEL_THREE_CUP_WALLS.height,
        3,
        PARTICLE_STONE);

    /* Water source container walls */
    fillRect(grid, LEVEL_THREE_SOURCE_LEFT_WALL,  PARTICLE_STONE);
    fillRect(grid, LEVEL_THREE_SOURCE_RIGHT_WALL, PARTICLE_STONE);
    fillRect(grid, LEVEL_THREE_SOURCE_ROOF,       PARTICLE_STONE);
    fillRect(grid, LEVEL_THREE_SOURCE_FLOOR_L,    PARTICLE_STONE);
    fillRect(grid, LEVEL_THREE_SOURCE_FLOOR_R,    PARTICLE_STONE);

    /* Wood plug at bottom gap — fire burns this to release water */
    fillRect(grid, LEVEL_THREE_WOOD_PLUG, PARTICLE_WOOD);

    /* Water inside the container */
    fillRect(grid, LEVEL_THREE_SOURCE_WATER, PARTICLE_WATER);

    /* Channel floor (two halves with a gap the player must bridge) */
    fillRect(grid, LEVEL_THREE_CHANNEL_WALL_L,  PARTICLE_STONE);
    fillRect(grid, LEVEL_THREE_CHANNEL_LEFT,    PARTICLE_STONE);
    fillRect(grid, LEVEL_THREE_CHANNEL_RIGHT,   PARTICLE_STONE);
    fillRect(grid, LEVEL_THREE_CHANNEL_WALL_R,  PARTICLE_STONE);
}

/*
 * setupLevelFour creates the chain-reaction puzzle.
 * Sand is shaped into a stable wide-base hill to prevent spawn-time avalanche.
 * A stone wall blocks direct sand-to-cup access; the only path is via the
 * gunpowder explosion clearing the wood platform.
 */
static void setupLevelFour(Grid *grid) {
    buildCup(grid, 61, 86, 30, 21, 3, PARTICLE_STONE);
    fillRect(grid, LEVEL_FOUR_FUSE_SHELF,    PARTICLE_STONE);
    fillRect(grid, LEVEL_FOUR_FUSE,          PARTICLE_GUNPOWDER);
    fillRect(grid, LEVEL_FOUR_BLAST_SHELF,   PARTICLE_STONE);
    fillRect(grid, LEVEL_FOUR_BLAST_CHARGE,  PARTICLE_GUNPOWDER);
    fillRect(grid, LEVEL_FOUR_WOOD_PLATFORM, PARTICLE_WOOD);
    fillRect(grid, LEVEL_FOUR_SAND_BASE, PARTICLE_SAND);
    fillRect(grid, LEVEL_FOUR_SAND_MID,  PARTICLE_SAND);
    fillRect(grid, LEVEL_FOUR_SAND_TOP,  PARTICLE_SAND);
    /* Stone wall — blocks direct drop into cup, forces chain reaction */
    fillRect(grid, LEVEL_FOUR_BLOCKER_WALL, PARTICLE_STONE);
}

/*
 * setupLevelFive creates the four-zone challenge layout.
 */
static void setupLevelFive(Grid *grid) {
    fillRect(grid, (GridRect){78, 0, 4, 120}, PARTICLE_STONE);
    fillRect(grid, (GridRect){0, 58, 160, 4}, PARTICLE_STONE);

    buildCup(grid, 10, 22, 30, 28, 3, PARTICLE_STONE);
    buildCup(grid, 120, 22, 30, 28, 3, PARTICLE_STONE);
    fillRect(grid, (GridRect){18, 78, 26, 14}, PARTICLE_WOOD);
    fillRect(grid, (GridRect){117, 76, 20, 16}, PARTICLE_STONE);
}

/*
 * evaluateLevelOne checks whether the cup has enough water.
 */
static void evaluateLevelOne(const Grid *grid, LevelProgress *progress) {
    progress->progressLabel = "Water in cup";
    progress->progressValue = countParticlesInRect(grid, LEVEL_ONE_CUP, PARTICLE_WATER);
    progress->progressGoal = LEVEL_ONE_CUP.width * LEVEL_ONE_CUP.height;
    progress->won = progress->progressValue >= progress->progressGoal;
    snprintf(progress->summary, sizeof(progress->summary), "Collected %d / %d water cells.", progress->progressValue, progress->progressGoal);
}

/*
 * evaluateLevelTwo checks how much wood remains.
 */
static void evaluateLevelTwo(const Grid *grid, int elapsedFrames, LevelProgress *progress) {
    int woodRemaining = countTypeInWholeGrid(grid, PARTICLE_WOOD);
    int woodBurned = (LEVEL_TWO_WOOD_PLANK.width * LEVEL_TWO_WOOD_PLANK.height) - woodRemaining;

    progress->progressLabel = "Wood burned";
    progress->progressValue = woodBurned;
    progress->progressGoal = LEVEL_TWO_BURN_GOAL;
    progress->won = woodBurned >= progress->progressGoal;
    progress->failed = (elapsedFrames >= 25 * 60) && !progress->won;
    snprintf(progress->failureReason, sizeof(progress->failureReason), "Time's up");
    snprintf(progress->summary, sizeof(progress->summary), "Burned %d / %d wood cells.", woodBurned, progress->progressGoal);
}

/*
 * evaluateLevelThree checks whether water reaches the cup without destroying it.
 */
static void evaluateLevelThree(const Grid *grid, LevelProgress *progress) {
    int cupWater = countParticlesInRect(grid, LEVEL_THREE_CUP, PARTICLE_WATER);
    int cupStone = countParticlesInRect(grid, LEVEL_THREE_CUP_WALLS, PARTICLE_STONE);

    progress->progressLabel = "Water delivered";
    progress->progressValue = cupWater;
    progress->progressGoal = LEVEL_THREE_WATER_GOAL;
    progress->won = cupWater >= progress->progressGoal;
    progress->failed = cupStone < LEVEL_THREE_MIN_STONE;
    snprintf(progress->failureReason, sizeof(progress->failureReason), "Cup damaged");
    snprintf(
        progress->summary,
        sizeof(progress->summary),
        "Cup water: %d / %d, cup wall cells: %d / %d.",
        cupWater,
        progress->progressGoal,
        cupStone,
        LEVEL_THREE_MIN_STONE);
}

/*
 * evaluateLevelFour checks whether enough sand reaches the cup.
 */
static void evaluateLevelFour(const Grid *grid, int elapsedFrames, LevelProgress *progress) {
    int sandInCup = countParticlesInRect(grid, LEVEL_FOUR_CUP, PARTICLE_SAND);

    progress->progressLabel = "Sand in cup";
    progress->progressValue = sandInCup;
    progress->progressGoal = LEVEL_FOUR_SAND_GOAL;
    progress->won = sandInCup >= progress->progressGoal;
    progress->failed = (elapsedFrames >= 30 * 60) && !progress->won;
    snprintf(progress->failureReason, sizeof(progress->failureReason), "Time's up");
    snprintf(progress->summary, sizeof(progress->summary), "Dropped %d / %d sand cells into the cup.", sandInCup, progress->progressGoal);
}

/*
 * evaluateLevelFive checks the four-zone expert objective.
 */
static void evaluateLevelFive(const Grid *grid, int elapsedFrames, LevelProgress *progress) {
    int waterCount = countParticlesInRect(grid, LEVEL_FIVE_WATER_ZONE, PARTICLE_WATER);
    int sandCount = countParticlesInRect(grid, LEVEL_FIVE_SAND_ZONE, PARTICLE_SAND);
    int woodRemaining = countParticlesInRect(grid, LEVEL_FIVE_FIRE_ZONE, PARTICLE_WOOD);
    int woodBurned = (LEVEL_FIVE_FIRE_ZONE.width * LEVEL_FIVE_FIRE_ZONE.height) - woodRemaining;
    int clearedCells = countNonParticlesInRect(grid, LEVEL_FIVE_ACID_ZONE, PARTICLE_STONE);
    int zonesComplete = 0;

    if (waterCount >= LEVEL_FIVE_WATER_GOAL) {
        zonesComplete++;
    }
    if (sandCount >= LEVEL_FIVE_SAND_GOAL) {
        zonesComplete++;
    }
    if (woodBurned >= LEVEL_FIVE_FIRE_GOAL) {
        zonesComplete++;
    }
    if (clearedCells >= LEVEL_FIVE_ACID_GOAL) {
        zonesComplete++;
    }

    progress->progressLabel = "Zones complete";
    progress->progressValue = zonesComplete;
    progress->progressGoal = 4;
    progress->won = zonesComplete == 4;
    progress->failed = (elapsedFrames >= 35 * 60) && !progress->won;
    snprintf(progress->failureReason, sizeof(progress->failureReason), "Time's up");
    snprintf(
        progress->summary,
        sizeof(progress->summary),
        "Water %d/%d  Sand %d/%d  Wood burned %d/%d  Acid cleared %d/%d",
        waterCount,
        LEVEL_FIVE_WATER_GOAL,
        sandCount,
        LEVEL_FIVE_SAND_GOAL,
        woodBurned,
        LEVEL_FIVE_FIRE_GOAL,
        clearedCells,
        LEVEL_FIVE_ACID_GOAL);
}

const LevelDef *getLevel(int index) {
    if (index < 0 || index >= LEVEL_COUNT) {
        return NULL;
    }

    return &levels[index];
}

int getLevelCount(void) {
    return LEVEL_COUNT;
}

void setupLevel(int index, Grid *grid) {
    resetGrid(grid);

    if (index == 0) {
        setupLevelOne(grid);
    } else if (index == 1) {
        setupLevelTwo(grid);
    } else if (index == 2) {
        setupLevelThree(grid);
    } else if (index == 3) {
        setupLevelFour(grid);
    } else if (index == 4) {
        setupLevelFive(grid);
    }
}

void evaluateLevelProgress(int index, const Grid *grid, int elapsedFrames, LevelProgress *progress) {
    initializeProgress(progress);

    if (index == 0) {
        evaluateLevelOne(grid, progress);
    } else if (index == 1) {
        evaluateLevelTwo(grid, elapsedFrames, progress);
    } else if (index == 2) {
        evaluateLevelThree(grid, progress);
    } else if (index == 3) {
        evaluateLevelFour(grid, elapsedFrames, progress);
    } else if (index == 4) {
        evaluateLevelFive(grid, elapsedFrames, progress);
    }
}