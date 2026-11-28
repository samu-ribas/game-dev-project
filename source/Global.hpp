#ifndef GAME_GLOBAL_HPP
#define GAME_GLOBAL_HPP

/**
 * @file Global.hpp
 * @brief Project-wide identifiers, constants and representation conventions.
 *
 * This file will be the single source of reference for the project;
 *   no other file should redefine values listed here; 
 *   all files must always refer to symbols defined here.
 *
 * ---------------------------------------------------------------------------
 * COORDINATE CONVENTIONS (for the whole project)
 * ---------------------------------------------------------------------------
 *  - World, physical, coordinates are continuous, measured in PIXELS, stored
 *    as float. The Y axis grows DOWNWARD (screen convention).
 *  - The tile grid is discrete. The cell containing a world position is
 *        col = floor(world.x / TILE_SIZE),  row = floor(world.y / TILE_SIZE).
 *    The world position is the reference; a cell index is always derived from
 *    it and never stored as an independent second copy of a position.
 *  - The centre of tile (col,row) in world coordinates is
 *        ( (col + 0.5) * TILE_SIZE , (row + 0.5) * TILE_SIZE ).
 *
 * ---------------------------------------------------------------------------
 * TILE MATRIX REPRESENTATION (used by TileMap and its CSV files)
 * ---------------------------------------------------------------------------
 *  - One integer per cell. EMPTY_TILE marks a free cell, WALL_TILE a solid one.
 */

#define MAX(a, b) (((a) > (b)) ? (a) : (b))
#define MIN(a, b) (((a) < (b)) ? (a) : (b))

#define ARRAY_LEN(arr) (sizeof(arr) / sizeof(arr[0]))

#define CLAMP(val, min, max) (((val) < (min)) ? (min) : (((val) > (max)) ? (max) : (val)))

#define CEIL(x) ((int)(x) + ((x) > (int)(x)))

#define FLOAT_MAX 3.40282346638528859811704183484516925e+38F

#define ABS(x) (((x) < 0) ? -(x) : (x))

#define FLOOR(x) ([](auto val) constexpr noexcept -> int { \
    int i = static_cast<int>(val); \
    return i - (val < i); \
}(x))

/// Integer type used for every entity identifier.
using EntityId = int;

// --- Reserved entity identifiers ------------------------------------------
/// Identifier reserved for the single player entity. It is below the
/// auto-generated range, so it can never collide with a generated id.
constexpr EntityId PLAYER_ID = 100;
/// First identifier handed out to automatically numbered entities.
constexpr EntityId INITIAL_ENTITY_ID = 1000;

// --- Tile matrix legend ----------------------------------------------------
constexpr int EMPTY_TILE = 0;   ///< A free, walkable cell.
constexpr int WALL_TILE  = 1;   ///< A solid cell (blocks movement).

// --- Spatial constants -----------------------------------------------------
/// Common default size, in pixels, of a tile, a sprite and an NPC: they are
/// all the same, 64 x 64.
constexpr float TILE_SIZE = 64.0f;

// --- Numeric tolerance -----------------------------------------------------
/// Tolerance used in floating-point comparisons.
constexpr float EPSILON = 0.0001f;

// bullet configuration
constexpr float BULLET_SPEED    = 500.0f;
constexpr float BULLET_RADIUS   = 8.0f;
constexpr float BULLET_LIFETIME = 1.5f;
constexpr int MAX_PLAYER_PROJECTILES = 32;
constexpr int MAX_COLLISION_ENTITIES = 256;

// map configuration
constexpr int MAP_WIDTH  = 72;
constexpr int MAP_HEIGHT = 54;
constexpr float MAP_ZOOM = 0.2f; //1.0 por padrão
constexpr int SEED 		 = 42;

// collision configuration
constexpr float COLLISION_SKIN = 0.05f;
constexpr float GRID_CELL_SIZE = TILE_SIZE * 4.0f;

// screen configuration
constexpr int FRAME_RATE 		= 60;
constexpr int RESOLUTION_WIDTH 	= 800;
constexpr int RESOLUTION_HEIGHT = 600;

// player configuration
constexpr float DEFAULT_PLAYER_SPEED  = 220.0f;
constexpr float DEFAULT_PLAYER_VISION = 240.0f; 
constexpr float DEFAULT_PLAYER_HP 	  = 100.0f;

constexpr float DEFAULT_VISION_RADIUS = 205.0f;

// enemy configuration
constexpr int   MAX_ENEMIES = 20;
constexpr float DEFAULT_ENEMY_SPEED = 195.0f;
constexpr float ENEMY_ATTACK_DAMAGE = 10.0f;
constexpr float PLAYER_PROJECTILE_DAMAGE = 25.0f;
constexpr float ENEMY_ATTACK_COOLDOWN = 0.75f;
constexpr float ENEMY_PATROL_OFFSET_TILES = 2.0f;
constexpr float ENEMY_PATROL_TARGET_EPSILON = 8.0f;
constexpr float ENEMY_PATROL_WAYPOINT_TIMEOUT = 2.0f;
constexpr const char* PLAYER_VISIBLE = "PlayerVisible";
constexpr const char* PLAYER_CLOSE = "PlayerClose";


constexpr float FIXED_DT = 1.0f / 60.0f;

constexpr const char* FLOOR_TEX       = "floor.png";
constexpr const char* WALL_TEX        = "TileSet.png";
constexpr const char* PLAYER_TEX      = "player.png";
constexpr const char* ENEMY_TEX      = "enemy.png";
// constexpr const char* PLAY_BTN_TEX    = "playButton.png";
// constexpr const char* OPTIONS_BTN_TEX = "optionsButton.png";
// constexpr const char* CREDITS_BTN_TEX = "creditsButton.png";
// constexpr const char* EXIT_BTN_TEX    = "exitButton.png";
// constexpr const char* BACK_BTN_TEX    = "backButton.png";
constexpr const char* MENU_FONT       = "crazyFont.otf";

#endif // GAME_GLOBAL_HPP
