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

constexpr int EMPTY_TILE = 0;
constexpr int WALL_TILE  = 1;

constexpr float TILE_SIZE = 64.0f;

constexpr float EPSILON = 0.0001f;

// bullet configuration
constexpr float BULLET_SPEED    = 250.0f;
constexpr float BULLET_RADIUS   = 8.0f;
constexpr float BULLET_LIFETIME = 2.5f;
constexpr int MAX_PLAYER_PROJECTILES = 32;
constexpr int MAX_COLLISION_ENTITIES = 256;

// map configuration
constexpr int MAP_WIDTH  = 72;
constexpr int MAP_HEIGHT = 54;
constexpr float MAP_ZOOM = 1.5f; //1.0 por padrão
constexpr int SEED = 42;

// collision configuration
constexpr float COLLISION_SKIN = 0.05f;
constexpr float GRID_CELL_SIZE = TILE_SIZE * 4.0f;

// screen configuration
constexpr int FRAME_RATE = 60;
constexpr int RESOLUTION_WIDTH 	= 800;
constexpr int RESOLUTION_HEIGHT = 600;

// player configuration
constexpr float DEFAULT_PLAYER_SPEED  = 150.0f;
constexpr float DEFAULT_PLAYER_VISION = 0.0f; 
constexpr float DEFAULT_PLAYER_HP 	  = 100.0f;

constexpr float DEFAULT_VISION_RADIUS = 180.0f;
constexpr float DEFAULT_VISION_PLAYER = 300.0f;

constexpr const char* MENU_FONT = "crazyFont.otf";

// enemy configuration
constexpr int   MAX_ENEMIES = 20; 

constexpr float ENEMY_BUFFED_SPEED = 230.0f;
constexpr float ENEMY_BUFFED_DAMAGE = 10.0f;
constexpr float ENEMY_BUFFED_VISION = 800.0f;
constexpr float DEFAULT_ENEMY_SPEED = 140.0f;
constexpr float ENEMY_ATTACK_DAMAGE = 20.0f;
constexpr float PLAYER_PROJECTILE_DAMAGE = 25.0f;
constexpr float ENEMY_ATTACK_COOLDOWN = 1.0f;
constexpr float ENEMY_PATROL_OFFSET_TILES = 2.0f;
constexpr float ENEMY_PATROL_TARGET_EPSILON = 8.0f;
constexpr float ENEMY_PATROL_WAYPOINT_TIMEOUT = 2.0f;
constexpr const char* PLAYER_VISIBLE = "PlayerVisible";
constexpr const char* PLAYER_CLOSE = "PlayerClose";

constexpr float FIXED_DT = 1.0f / 60.0f;

constexpr int WALL_VARIANT_COUNT = 10;
constexpr const char* WALL_TEX[WALL_VARIANT_COUNT] = {
    "wall_assets/wall1.jpg", "wall_assets/wall2.jpg", "wall_assets/wall3.jpg",
    "wall_assets/wall4.jpg", "wall_assets/wall5.jpg", "wall_assets/wall6.jpg",
    "wall_assets/wall7.jpg", "wall_assets/wall8.jpg", "wall_assets/wall9.jpg",
    "wall_assets/wall10.jpg",
};

// --- player animation ---------------------------
enum class Direction4 : int { Down = 0, Left = 1, Right = 2, Up = 3 };

inline Direction4 directionFromVector(float x, float y) noexcept{
    if(ABS(x) >= ABS(y))
        return (x < 0.0f) ? Direction4::Left : Direction4::Right;
    return (y < 0.0f) ? Direction4::Up : Direction4::Down;
}
constexpr int PLAYER_DIRECTION_COUNT = 4;
constexpr int PLAYER_WALK_FRAMES     = 4;

constexpr const char* PLAYER_WALK_TEX[PLAYER_DIRECTION_COUNT][PLAYER_WALK_FRAMES] = {
    { "archer_assets/walk_down_1.png",  "archer_assets/walk_down_2.png",
      "archer_assets/walk_down_3.png",  "archer_assets/walk_down_4.png"  },
    { "archer_assets/walk_left_1.png",  "archer_assets/walk_left_2.png",
      "archer_assets/walk_left_3.png",  "archer_assets/walk_left_4.png"  },
    { "archer_assets/walk_right_1.png", "archer_assets/walk_right_2.png",
      "archer_assets/walk_right_3.png", "archer_assets/walk_right_4.png" },
    { "archer_assets/walk_up_1.png",    "archer_assets/walk_up_2.png",
      "archer_assets/walk_up_3.png",    "archer_assets/walk_up_4.png"    },
};

constexpr const char* ARROW_TEX        = "archer_assets/arrow_from_idle_64x64.png";
constexpr float PLAYER_WALK_FRAME_TIME = 0.12f; 
constexpr float ARROW_SPRITE_SCALE     = 1.49f;
constexpr float ARROW_ROTATION_OFFSET_DEG = 0.0f;

// --- enemy animation ---
constexpr int   ENEMY_DIRECTION_COUNT = 4;
constexpr int   ENEMY_WALK_FRAMES     = 4;
constexpr float ENEMY_WALK_FRAME_TIME = 0.14f;   

constexpr const char* ENEMY_WALK_TEX[ENEMY_DIRECTION_COUNT][ENEMY_WALK_FRAMES] = {
    { "orc_zumbi_assets/walk_down_frame_1_64x64.png",
      "orc_zumbi_assets/walk_down_frame_2_64x64.png",
      "orc_zumbi_assets/walk_down_frame_3_64x64.png",
      "orc_zumbi_assets/walk_down_frame_4_64x64.png" },
    { "orc_zumbi_assets/walk_left_frame_1_64x64.png",
      "orc_zumbi_assets/walk_left_frame_2_64x64.png",
      "orc_zumbi_assets/walk_left_frame_3_64x64.png",
      "orc_zumbi_assets/walk_left_frame_4_64x64.png" },
    { "orc_zumbi_assets/walk_right_frame_1_64x64.png",
      "orc_zumbi_assets/walk_right_frame_2_64x64.png",
      "orc_zumbi_assets/walk_right_frame_3_64x64.png",
      "orc_zumbi_assets/walk_right_frame_4_64x64.png" },
    { "orc_zumbi_assets/walk_up_frame_1_64x64.png",
      "orc_zumbi_assets/walk_up_frame_2_64x64.png",
      "orc_zumbi_assets/walk_up_frame_3_64x64.png",
      "orc_zumbi_assets/walk_up_frame_4_64x64.png" },
};

constexpr const char* PLAY_BTN_TEX = "playButton.png";
constexpr const char* EXIT_BTN_TEX = "exitButton.png";
constexpr const char* GAME_OVER_TEXT = "GAME OVER";
constexpr unsigned GAME_OVER_FONT_SIZE = 72;
constexpr float GAME_OVER_BUTTON_SCALE = 1.0f;
constexpr float GAME_OVER_BUTTON_GAP   = 24.0f;

#endif // GAME_GLOBAL_HPP
