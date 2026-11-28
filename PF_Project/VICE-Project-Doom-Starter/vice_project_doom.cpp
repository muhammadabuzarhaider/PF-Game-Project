// ============================================================================
//  VICE: PROJECT DOOM
//  CS-1002 Programming Fundamentals - Fall 2026 project
//
//  The whole game is in this ONE file.  It only uses first-semester C++:
//  variables, arrays (parallel arrays with integer IDs), pointers, if/else,
//  switch, loops and ordinary functions.  There are no structs, classes,
//  strings or STL containers.
//
//  Compile (Ubuntu, SFML 2.6):
//      g++ -c main.cpp
//      g++ main.o -o vice-project-doom -lsfml-graphics -lsfml-audio -lsfml-window -lsfml-system
//  Run from the folder that contains Data/ and Assets/:
//      ./vice-project-doom
//
//  DEMO TIP: on the main menu press 2 or 3 to jump straight to level 2 or 3.
//
//  ENEMIES: they come one at a time (every 2.5 seconds), at most 3 on the
//  screen, and never two of the same type together.  See updateSpawning().
//
//  SFML functions that are NOT in "allowed SFML.pdf" but cannot be avoided
//  are marked in the code with the words  NOT IN ALLOWED LIST  :
//      window.pollEvent()     - the only way to receive an Event (Event::type is allowed)
//      Time::asSeconds()      - the only way to read the time a Clock returns
//      Music::openFromFile()  - SFML 2.6 has no Music::loadFromFile (the starter code uses this)
//      Music::play()          - music cannot be heard without it (the starter code uses this)
//      Sound::play()          - a sound effect cannot be heard without it
// ============================================================================

// ============================================================================
//  SECTION 1: HEADERS AND CONSTANTS
// ============================================================================
#include <iostream>
#include <cmath>
#include <cstdlib>
#include <ctime>
#include <SFML/Graphics.hpp>
#include <SFML/Audio.hpp>
#include <SFML/Window.hpp>

using namespace sf;
using namespace std;

// ---------------------------------------------------------------- screen ----
const int CELL = 64;                       // one level cell is 64 x 64 pixels
const int ROWS = 14;                       // rows in every level (row 0 is the HUD)
const int SCREEN_COLS = 18;                // cells in one flip-screen
const int SCREEN_W = CELL * SCREEN_COLS;   // 1152 pixels
const int SCREEN_H = CELL * ROWS;          // 896 pixels
const int MAX_SCREENS = 6;
const int MAX_COLS = SCREEN_COLS * MAX_SCREENS;
const int PIXEL_SCALE = 3;                 // NES sprites are drawn 3 times bigger
const int TILE_SCALE = 4;                  // 16 x 16 NES tiles become 64 x 64 cells
const int TEXT_SIZE = 128;                 // size of every text buffer (char array)

int screen_x = SCREEN_W;                   // window width  (starter variable)
int screen_y = SCREEN_H;                   // window height (starter variable)

// ---------------------------------------------------------------- player ----
const float GRAVITY = 0.8f;
const float TERMINAL_VELOCITY = 18.0f;
const float JUMP_SPEED = -17.0f;
const float DOUBLE_JUMP_SPEED = -15.0f;
const float WALK_SPEED = 4.5f;
const float RUN_SPEED = 7.0f;
const float CROUCH_SPEED = 2.5f;
const float CROUCH_RUN_SPEED = 4.5f;
const float CLIMB_SPEED = 3.5f;
const int PLAYER_W = 36;
const int PLAYER_H = 88;
const int PLAYER_CROUCH_H = 46;
const int MAX_HEALTH = 100;
const int START_LIVES = 5;
const float INVULNERABLE_TIME = 1.0f;

// ---------------------------------------------------------------- weapons ---
const int WEAPON_WHIP = 0;
const int WEAPON_MAGNUM = 1;
const int WEAPON_GRENADE = 2;
const int MAGNUM_START_AMMO = 10;          // project PDF: 10 bullets per level
const int GRENADE_START_AMMO = 3;          // project PDF: 3 grenades per level
const int MAGNUM_DAMAGE = 10;              // project PDF: 10 HP damage
const int GRENADE_DAMAGE = 40;             // project PDF: 40 HP damage
const int WHIP_DAMAGE = 20;                // our choice: one hit kills a 20 HP enemy
const float WHIP_RANGE = 150.0f;
const float WHIP_TIME = 0.25f;
const float WHIP_COOLDOWN = 0.40f;
const float MAGNUM_COOLDOWN = 0.30f;
const float GRENADE_COOLDOWN = 0.70f;
const float BULLET_SPEED = 14.0f;
const float EXPLOSION_RADIUS = 150.0f;
const float EXPLOSION_TIME = 0.5f;
const char* WEAPON_NAME[3] = { "LASER WHIP", ".44 MAGNUM", "GRENADES" };

// ---------------------------------------------------------------- enemies ---
const int ENEMY_CRAWLER = 0;
const int ENEMY_JUMPER = 1;
const int ENEMY_INSECT = 2;
const int ENEMY_LEOPARD = 3;
const int ENEMY_SHOOTER = 4;
const int ENEMY_TRIBAL = 5;
const int ENEMY_FISH = 6;
const int ENEMY_TYPES = 7;

// score for each enemy type (exact values from the project PDF)
const int ENEMY_SCORE[ENEMY_TYPES] = { 50, 75, 75, 100, 100, 125, 100 };
// enemy health (not given in the PDF - our own values)
const int ENEMY_START_HP[ENEMY_TYPES] = { 20, 20, 10, 20, 20, 40, 20 };
// damage when an enemy touches Quinn (not given in the PDF - our own values)
const int ENEMY_CONTACT_DAMAGE[ENEMY_TYPES] = { 10, 12, 10, 15, 10, 20, 15 };

const int MAX_ENEMIES = 64;
const int MAX_ALIVE = 3;                   // at most 3 enemies on the screen at once
const float SPAWN_GAP = 2.5f;              // seconds between two new enemies
const int MAX_BULLETS = 40;
const int MAX_GRENADES = 6;
const int MAX_EXPLOSIONS = 10;
const int MAX_PICKUPS = 20;
const int MAX_VINES = 12;
const int MAX_MARKERS = 120;

// ---------------------------------------------------------------- power-ups -
const int PICKUP_AMMO = 0;
const int PICKUP_BOOST = 1;
const int PICKUP_HEALTH = 2;
const int PICKUP_TIME = 3;
const int PICKUP_DJUMP = 4;
const float HEALTH_SPAWN_INTERVAL = 25.0f;  // PDF: appears every 25 seconds
const float HEALTH_LIFETIME = 6.0f;         // PDF: disappears after 6 seconds
const int HEALTH_RESTORE = 100;             // PDF: restores 100 HP
const float SHIELD_TIME = 4.0f;             // PDF: 75% less damage for 4 seconds
const float TIME_DILATION_TIME = 7.0f;      // PDF: lasts 7 seconds
const float DOUBLE_JUMP_TIME = 15.0f;       // our choice
const float BOOST_TIME = 10.0f;             // our choice
const int AMMO_PICKUP_BULLETS = 5;          // our choice
const int AMMO_PICKUP_GRENADES = 1;         // our choice

// ---------------------------------------------------------------- game states
const int STATE_MENU = 0;
const int STATE_STORY = 1;
const int STATE_INSTRUCTIONS = 2;
const int STATE_PLAYING = 3;
const int STATE_PAUSED = 4;
const int STATE_LEVEL_COMPLETE = 5;
const int STATE_GAME_OVER = 6;
const int STATE_VICTORY = 7;

// spawn marker kinds read from the level map
const int MARK_GROUND = 0;    // 'g'
const int MARK_AIR = 1;       // 'a'
const int MARK_WATER = 2;     // 'w'
const int MARK_SHOOTER = 3;   // 's'

// ---------------------------------------------------------------- keys ------
const int KEY_LEFT = 0;
const int KEY_RIGHT = 1;
const int KEY_UP = 2;
const int KEY_DOWN = 3;
const int KEY_JUMP = 4;
const int KEY_RUN = 5;
const int KEY_ATTACK = 6;
const int KEY_WEAPON1 = 7;
const int KEY_WEAPON2 = 8;
const int KEY_WEAPON3 = 9;
const int KEY_NEXT_WEAPON = 10;
const int KEY_PAUSE = 11;
const int KEY_ENTER = 12;
const int KEY_ESCAPE = 13;
const int KEY_COUNT = 14;

// ---------------------------------------------------------------- sounds ----
const int SND_WHIP = 0;
const int SND_SHOT = 1;
const int SND_EXPLODE = 2;
const int SND_HURT = 3;
const int SND_PICKUP = 4;
const int SND_JUMP = 5;
const int SND_KILL = 6;
const int SOUND_COUNT = 7;
const char* SOUND_FILES[SOUND_COUNT] = { "Data/whip.wav", "Data/shot.wav", "Data/explode.wav", "Data/hurt.wav",
                                         "Data/pickup.wav", "Data/jump.wav", "Data/kill.wav" };

// ---------------------------------------------------------------- pictures --
// The files in Assets/Sprites are NES pattern tables (128 x 512 pixels made of
// 8 x 8 tiles).  "1_" = font and level tiles, "2_" and "3_" = characters.
// The five colour versions show the same pictures in different palettes.
const int PAL_GREEN = 0;
const int PAL_LIGHTBLUE = 1;
const int PAL_ORANGE = 2;
const int PAL_PURPLE = 3;
const int PAL_RED = 4;
const char* SHEET1_FILES[5] = { "Assets/Sprites/1_green.png", "Assets/Sprites/1_lightblue.png", "Assets/Sprites/1_orange.png",
                                "Assets/Sprites/1_purple.png", "Assets/Sprites/1_red.png" };
const char* SHEET2_FILES[5] = { "Assets/Sprites/2_green.png", "Assets/Sprites/2_lightblue.png", "Assets/Sprites/2_orange.png",
                                "Assets/Sprites/2_purple.png", "Assets/Sprites/2_red.png" };
const char* SHEET3_FILES[5] = { "Assets/Sprites/3_Green.png", "Assets/Sprites/3_lightblue.png", "Assets/Sprites/3_orange.png",
                                "Assets/Sprites/3_purple.png", "Assets/Sprites/3_red.png" };
const char* BACKGROUND_FILES[3] = { "Data/bg.png", "Data/bg2.png", "Data/bg3.png" };

// Quinn Hart frames (sheet 2, orange).  IntRect(x, y, width, height) in sheet pixels.
const IntRect Q_STAND(8, 64, 16, 32);
const IntRect Q_WALK[2] = { IntRect(8, 0, 16, 32), IntRect(24, 0, 16, 32) };
const IntRect Q_JUMP(40, 0, 24, 24);
const IntRect Q_CROUCH[2] = { IntRect(80, 64, 16, 16), IntRect(96, 64, 16, 16) };
const IntRect Q_ATTACK(40, 64, 16, 32);
const IntRect Q_SHOOT(24, 64, 16, 32);
const IntRect Q_THROW(112, 64, 16, 24);
const bool QUINN_FACES_RIGHT = true;       // the Quinn frames look to the right

// enemy frames
const IntRect E_CRAWLER[2] = { IntRect(0, 480, 24, 24), IntRect(24, 480, 24, 24) };                   // sheet 2 lightblue
const IntRect E_JUMPER[3] = { IntRect(0, 0, 24, 32), IntRect(24, 0, 16, 32), IntRect(40, 0, 16, 32) }; // sheet 3 purple
const IntRect E_INSECT[2] = { IntRect(80, 128, 24, 24), IntRect(104, 128, 24, 24) };                  // sheet 3 purple
const IntRect E_LEOPARD_RUN[2] = { IntRect(0, 464, 24, 16), IntRect(24, 464, 24, 16) };                // sheet 2 orange
const IntRect E_LEOPARD_LEAP(16, 448, 40, 14);
const IntRect E_TRIBAL[2] = { IntRect(96, 448, 16, 32), IntRect(112, 448, 16, 32) };                  // sheet 2 red
const IntRect E_SHOOTER(0, 416, 16, 32);                                                             // sheet 2 green
const IntRect E_FISH(104, 160, 24, 24);                                                              // sheet 3 lightblue

// effects and items
const IntRect FX_FIREBALL(64, 0, 24, 8);       // sheet 3 red
const IntRect FX_BULLET(64, 56, 16, 8);        // sheet 2
const IntRect FX_GRENADE(0, 56, 8, 8);         // sheet 2 orange
const IntRect FX_EXPLOSION(112, 40, 16, 16);   // sheet 2 orange
const IntRect FX_PUFF[2] = { IntRect(40, 416, 16, 16), IntRect(40, 432, 16, 16) };
const IntRect FX_WHIP(72, 104, 16, 8);         // sheet 2 lightblue (laser whip piece)
const IntRect IT_AMMO(8, 36, 24, 20);          // sheet 2 green ("B G" ammo box)
const IntRect IT_HEALTH(112, 24, 16, 16);      // sheet 2 orange (meat)

// level tiles in sheet 1 (16 x 16)
const IntRect TL_GIRDER(64, 208, 16, 16);
const IntRect TL_THIN_GIRDER(64, 208, 16, 8);
const IntRect TL_CRUMBLE(0, 128, 16, 8);
const IntRect TL_COLUMN(112, 144, 16, 16);
const IntRect TL_BRACE_A(16, 160, 16, 16);
const IntRect TL_BRACE_B(32, 160, 16, 16);
const IntRect TL_HAZARD(80, 160, 16, 16);
const IntRect TL_MESH(16, 256, 16, 16);
const IntRect TL_ROCK(80, 384, 16, 16);
const IntRect TL_GOLD(64, 384, 16, 16);
const IntRect TL_GRASS(96, 384, 16, 16);

// tile numbers inside Data/extra.png (16 x 16 tiles, 8 per row)
const int X_LADDER = 0, X_WATER_A = 1, X_WATER_B = 2, X_WATER_DEEP = 3;
const int X_FALL_A = 4, X_FALL_B = 5, X_CONTAINER = 6, X_CONTAINER2 = 7;
const int X_CLOCK = 8, X_ARROW = 9, X_VINE = 10, X_LEAVES = 11, X_EXIT = 12;
const int X_RED = 13, X_GREEN = 14, X_GREY = 15, X_YELLOW = 16, X_BLACK = 17;
const int X_WHITE = 18, X_BLUE = 19, X_ORANGE = 20, X_BOOST = 21, X_DARKLEAVES = 22;

// ---------------------------------------------------------------- vines -----
const float VINE_LENGTH = 430.0f;
const float VINE_SWING = 0.6f;       // biggest swing angle (radians)
const float VINE_SPEED = 2.2f;       // swing speed (radians per second)
const float VINE_REGROW = 4.0f;      // seconds before a cut vine grows again

// ---------------------------------------------------------------- level maps
//  MAP LEGEND (one character = one 64 x 64 cell)
//    .  empty                     #  solid ground / girder
//    =  thin girder (one-way)     C  crumbling girder (one-way, falls down)
//    H  ladder                    Z  hazard-striped solid block
//    K  shipping container        R  solid rock
//    W  water (deadly)            F  waterfall (background)
//    |  vertical girder (bg)      /  \  girder braces (background)
//    X  mesh (background)         L  leaves (background)
//    G  grass (background)        E  level exit
//  MARKERS (they become '.' or 'W' when the level is loaded)
//    P  player start              g  ground enemy spawn point
//    a  flying enemy spawn point  w  fish spawn point (in water)
//    s  green shooter spot        v  hanging vine anchor
//    T  time dilation pick-up     J  double jump pick-up
//    A  ammo pick-up

// LEVEL 1 - THE CONSTRUCTION SITE (5 screens)
const int L1_SCREENS = 5;
const char* L1_MAP[L1_SCREENS][ROWS] = {
    {   "..................",
        "..................",
        "..................",
        "..................",
        "...........a......",
        "............g.....",
        ".........=====H===",
        "...|.....|....H..|",
        ".g............H...",
        "====H.........H...",
        "...|H....|....H..|",
        "../.H.\\.......H...",
        ".P..H....g....H.g.",
        "##################" },
    {   "..................",
        "..................",
        "..................",
        "..................",
        "......a...........",
        "...g..........g...",
        "=====.......======",
        "..|..........|....",
        "..|..........|....",
        "..|...CCCC...|....",
        "..|..........|....",
        "..|..........|....",
        ".g|.....J.....g...",
        "####...####...####" },
    {   "..................",
        "..................",
        "..................",
        "..................",
        ".........a........",
        "......g.......g...",
        "....=======H======",
        "....|......H...|..",
        "...........H......",
        "...........H......",
        "...........H.ZZZZZ",
        "....|......H.ZZZZZ",
        "..g........H.ZZZZZ",
        "##################" },
    {   "..................",
        "..................",
        "..................",
        "..................",
        "..a..........a....",
        "...............g..",
        "======...CCC..====",
        "|.....|.......|...",
        ".......g..........",
        "......====........",
        "ZZZZZ.............",
        "ZZZZZ......../....",
        "ZZZZZ..g.......\\..",
        "ZZZZZ#######...###" },
    {   "..................",
        "..................",
        "..................",
        "..................",
        ".....a............",
        "..................",
        "====..............",
        "|...........g...E.",
        "..........=====H==",
        "...............H..",
        "......|........H..",
        "......|........H..",
        ".g....|...g....H..",
        "#####...##########" }
};

// LEVEL 2 - THE RICARDO PORT (5 screens)
const int L2_SCREENS = 5;
const char* L2_MAP[L2_SCREENS][ROWS] = {
    {   "..................",
        "..................",
        "..................",
        "XXXXX.............",
        "X...X.............",
        "X...X.............",
        "XXXXX.............",
        "X...X.............",
        "X...X.......s.....",
        "XXXXX......KKKK...",
        ".......g...KKKK...",
        "......KKKK.KKKK...",
        ".P.g..KKKK.KKKK.g.",
        "##################" },
    {   "..................",
        "..................",
        "..................",
        "..................",
        "..................",
        "......s...........",
        ".....====H........",
        ".....X...H........",
        ".....X...H...g....",
        ".....X...H..======",
        ".....X...H..X....X",
        "..g..X...H..X..T.X",
        ".KKK.X...H..X....X",
        "#######...########" },
    {   "..................",
        "..................",
        "..................",
        "..................",
        "........s.........",
        ".......HKKK.......",
        ".......HKKK.......",
        ".......HKKK...g...",
        ".......HKKK..=====",
        "......HKKKKK......",
        "......HKKKKK......",
        "...J..HKKKKK......",
        "..g...HKKKKK....g.",
        "##################" },
    {   "..................",
        "..................",
        "..................",
        "..................",
        "..................",
        "..................",
        "..........s.......",
        ".........KKKK.....",
        "====.....KKKK...g.",
        ".......KKKKKK..===",
        ".......KKKKKK.....",
        ".....KKKKKKKK.....",
        ".g...KKKKKKKK.Ag..",
        "##################" },
    {   "..................",
        "..................",
        "..................",
        "..................",
        "..................",
        "..................",
        "....s.............",
        "...====H..........",
        "...X...H..........",
        "...X...H...g......",
        "...X...H..=====...",
        "...X...H..........",
        ".g.X...H.......gE.",
        "######...#########" }
};

// LEVEL 3 - THE CLIFFS, WATERFALLS AND JUNGLE (6 screens)
const int L3_SCREENS = 6;
const char* L3_MAP[L3_SCREENS][ROWS] = {
    {   "..................",
        "LL.LLL..LLLL.LL.LL",
        ".L...L....L....L..",
        "..................",
        ".......a..........",
        "..................",
        "..........g.......",
        ".........####.....",
        "......g...........",
        "......###.........",
        ".P...g....J.....g.",
        "##################",
        "RRRRRRRRRRRRRRRRRR",
        "RRRRRRRRRRRRRRRRRR" },
    {   "..................",
        ".....FFFFFFFF.....",
        ".....FFFFFFFF.....",
        ".....FFFFFFFF.....",
        "..a..FFFFFFFF.....",
        ".....FFFFFFFF.....",
        ".....FFFFFFFF.....",
        ".....FFFFFFFF.....",
        ".....FFFFFFFF.....",
        ".....FFFF##FF.....",
        ".g...##FFFFFF##.g.",
        "###wWWWWwWWWwWWw##",
        "RRRWWWWWWWWWWWWWRR",
        "RRRWWWWWWWWWWWWWRR" },
    {   "..................",
        "LLLLLvLLLLLvLLLLLL",
        ".L.L....L......L..",
        "..............a...",
        "........a.........",
        "..................",
        "..................",
        "..................",
        "..................",
        "..................",
        ".gA.............g.",
        "###WWWwWWwWWwWW###",
        "RRRWWWWWWWWWWWWRRR",
        "RRRWWWWWWWWWWWWRRR" },
    {   "..................",
        "LL.LLL..LLLL.LL.LL",
        ".L...L....L....L..",
        "..................",
        "....a.............",
        "..................",
        "............g.....",
        "...........####...",
        ".........g........",
        "...g....####......",
        "..###.GG..T.GG..g.",
        "##################",
        "RRRRRRRRRRRRRRRRRR",
        "RRRRRRRRRRRRRRRRRR" },
    {   "..................",
        "LLLvLLLLLLLLvLLLLL",
        ".L....L....L....L.",
        "..................",
        "..................",
        "..................",
        "..................",
        "..................",
        "..................",
        "........g.........",
        "g.......##......g.",
        "##WWWwWWWWwWWWwW##",
        "RRWWWWWWWWWWWWWWRR",
        "RRWWWWWWWWWWWWWWRR" },
    {   "..................",
        "LL.LLL..LLLL.LL.LL",
        ".L...L....L....L..",
        "..................",
        "......a.....a.....",
        "..................",
        "..................",
        "..................",
        ".....g.......g....",
        "...#####....###...",
        "..g...GG..g....E..",
        "##################",
        "RRRRRRRRRRRRRRRRRR",
        "RRRRRRRRRRRRRRRRRR" }
};

// number of each enemy type in each level (from the project PDF)
//                                          crawler jumper insect leopard shooter tribal fish
const int LEVEL_ENEMIES[3][ENEMY_TYPES] = { { 4,      5,     6,     0,      0,      0,     0 },
                                            { 0,      0,     0,     10,     4,      8,     0 },
                                            { 0,      5,     7,     10,     0,      8,     10 } };
const char* LEVEL_NAME[3] = { "THE CONSTRUCTION SITE", "THE RICARDO PORT", "CLIFFS, WATERFALLS AND JUNGLE" };

// ============================================================================
//  SECTION 2: GLOBAL ARRAYS AND VARIABLES
//  Every "thing" in the game (enemy, bullet, grenade ...) is a number (ID).
//  All facts about thing number i are stored at index i of several arrays,
//  e.g. enemyX[i], enemyY[i], enemyHP[i] all describe enemy number i.
// ============================================================================

// ---------------------------------------------------------------- pictures --
Texture sheet1Texture[5];          // font + level tiles (one per palette)
Texture sheet2Texture[5];          // Quinn, leopards, tribal warriors, crawlers ...
Texture sheet3Texture[5];          // blue jumpers, insects, fish, fireballs ...
Texture extraTexture;              // Data/extra.png
Texture backgroundTexture[3];      // one background per level
Texture blockTexture;              // Data/block1.png from the starter (menu floor)
Sprite drawSprite;                 // one sprite re-used for every draw call
bool allTexturesLoaded = true;

// ---------------------------------------------------------------- input -----
bool keyDown[KEY_COUNT];           // is the key held down in this frame?
bool keyWasDown[KEY_COUNT];        // was it held down in the previous frame?

// ---------------------------------------------------------------- sounds ----
SoundBuffer soundBuffers[SOUND_COUNT];
Sound sounds[SOUND_COUNT];
bool soundLoaded[SOUND_COUNT];

// ---------------------------------------------------------------- level -----
int currentLevel = 1;              // 1, 2 or 3
int screenCount = 5;               // number of flip-screens in this level
int levelCols = 90;                // total columns = screenCount * SCREEN_COLS
char levelMap[ROWS][MAX_COLS];     // the cells of the current level
float crumbleTouchTime[ROWS][MAX_COLS];   // when a crumbling girder was stepped on (-1 = never)
float crumbleFallTime[ROWS][MAX_COLS];    // when it fell (-1 = still there)
int currentScreen = 0;             // flip-screen that is shown
float exitX = 0, exitY = 0;        // position of the exit sign
float levelStartX = 0, levelStartY = 0;   // where Quinn starts this level

// spawn markers (parallel arrays)
int markerCount = 0;
int markerKind[MAX_MARKERS];
float markerX[MAX_MARKERS];        // bottom-centre of the marker cell
float markerY[MAX_MARKERS];
int markerScreen[MAX_MARKERS];

// hanging vines (parallel arrays)
int vineCount = 0;
float vineAnchorX[MAX_VINES];
float vineAnchorY[MAX_VINES];
float vinePhase[MAX_VINES];
bool vineDestroyed[MAX_VINES];
float vineDestroyedTime[MAX_VINES];

// ---------------------------------------------------------------- player ----
float playerX, playerY;            // top-left corner of Quinn's hit box (world pixels)
float playerVX, playerVY;          // speed in pixels per frame
int playerW = PLAYER_W;
int playerH = PLAYER_H;
bool playerOnGround = false;
bool playerCrouching = false;
bool playerClimbing = false;
bool playerFacingRight = true;
bool playerRunning = false;
int playerVine = -1;               // vine being held (-1 = none)
float playerVineDist = 0;          // how far down the vine Quinn holds it
float playerVineReleaseTime = -10;
bool playerUsedDoubleJump = false;
int playerHealth = MAX_HEALTH;
int playerCarryHP = 0;             // extra HP saved for the next life
int playerLives = START_LIVES;
int playerWeapon = WEAPON_WHIP;
int playerBullets = MAGNUM_START_AMMO;
int playerGrenades = GRENADE_START_AMMO;
float playerLastHitTime = -10;
float playerAttackStart = -10;
int playerAttackWeapon = WEAPON_WHIP;
int playerWhipSwing = 0;           // counts swings so each enemy is hit once per swing
float playerSafeX, playerSafeY;    // last safe standing place (respawn point)
float playerAnimTime = 0;
bool playerDiedInGame = false;     // for the "clear all levels without dying" bonus

// ---------------------------------------------------------------- enemies ---
bool enemyActive[MAX_ENEMIES];
int enemyType[MAX_ENEMIES];
float enemyX[MAX_ENEMIES], enemyY[MAX_ENEMIES];
float enemyW[MAX_ENEMIES], enemyH[MAX_ENEMIES];
float enemyVX[MAX_ENEMIES], enemyVY[MAX_ENEMIES];
int enemyHP[MAX_ENEMIES];
bool enemyFacingRight[MAX_ENEMIES];
bool enemyOnGround[MAX_ENEMIES];
int enemyState[MAX_ENEMIES];       // meaning depends on the enemy type
float enemyTimer[MAX_ENEMIES];     // time stamps used by the AI
float enemyTimer2[MAX_ENEMIES];
float enemyBaseY[MAX_ENEMIES];     // insects: flight height, fish: water surface
float enemyPhase[MAX_ENEMIES];     // random number so enemies do not move in step
int enemyLastWhipSwing[MAX_ENEMIES];
float enemyHitTime[MAX_ENEMIES];   // last time it was hurt (blinking)
float enemyHomeX[MAX_ENEMIES];     // where it appeared
bool enemyFlag[MAX_ENEMIES];       // fish: already shot, tribal: already hit Quinn

// enemy spawn queue (shuffled at the start of every level)
int spawnQueue[MAX_ENEMIES];
int spawnTotal = 0;                // enemies in this level
int spawnNext = 0;                 // next queue entry to appear
int enemiesRemoved = 0;            // killed or fallen
float lastSpawnTime = 0;
int maxAlive = 4;
float exitWaitStart = 0;

// ---------------------------------------------------------------- bullets ---
bool bulletActive[MAX_BULLETS];
float bulletX[MAX_BULLETS], bulletY[MAX_BULLETS];
float bulletVX[MAX_BULLETS], bulletVY[MAX_BULLETS];
int bulletOwner[MAX_BULLETS];      // 0 = Quinn, 1 = shooter bolt, 2 = fish fireball
int bulletDamage[MAX_BULLETS];

// ---------------------------------------------------------------- grenades --
bool grenadeActive[MAX_GRENADES];
float grenadeX[MAX_GRENADES], grenadeY[MAX_GRENADES];
float grenadeVX[MAX_GRENADES], grenadeVY[MAX_GRENADES];
float grenadeStartTime[MAX_GRENADES];

// ---------------------------------------------------------------- explosions
bool explosionActive[MAX_EXPLOSIONS];
float explosionX[MAX_EXPLOSIONS], explosionY[MAX_EXPLOSIONS];
float explosionStartTime[MAX_EXPLOSIONS];
bool explosionBig[MAX_EXPLOSIONS]; // true = grenade, false = small puff

// ---------------------------------------------------------------- pick-ups --
bool pickupActive[MAX_PICKUPS];
int pickupType[MAX_PICKUPS];
float pickupX[MAX_PICKUPS], pickupY[MAX_PICKUPS];
float pickupSpawnTime[MAX_PICKUPS];
float pickupLifeTime[MAX_PICKUPS]; // 0 = stays forever

// ---------------------------------------------------------------- timers ----
float levelTime = 0;               // seconds since the level started (stops during pause)
float lastHealthSpawn = 0;
float shieldUntil = -1;            // health regeneration: less damage until this time
float slowUntil = -1;              // time dilation until this time
float doubleJumpUntil = -1;
float boostUntil = -1;             // magnum damage boost until this time
float messageUntil = 0;
char messageText[TEXT_SIZE];

// ---------------------------------------------------------------- game flow -
int score = 0;
int gameState = STATE_MENU;
int menuChoice = 0;
int levelBonus = 0;
int speedBonus = 0;
int noDeathBonus = 0;
float levelFinishTime = 0;
float realTime = 0;                // seconds since the program started
float stateStartTime = 0;

// ============================================================================
//  SECTION 3: FUNCTION DECLARATIONS
// ============================================================================
// text helpers
int textLength(const char* text);
void textCopy(char* target, const char* source);
void textAdd(char* target, const char* source);
void textAddNumber(char* target, int value, int digits);

// drawing helpers
void drawFrame(RenderWindow& window, Texture& texture, IntRect rect, float x, float y, float scale, bool mirror);
void drawStretched(RenderWindow& window, Texture& texture, IntRect rect, float x, float y, float w, float h);
IntRect extraRect(int index);
void drawBox(RenderWindow& window, int colourTile, float x, float y, float w, float h);
IntRect charRect(char c);
void drawText(RenderWindow& window, const char* text, float x, float y, float scale);
void drawTextCentered(RenderWindow& window, const char* text, float centreX, float y, float scale);

// asset loading
void loadTexture(Texture& texture, const char* path);
void loadAllTextures();
void loadAllSounds();
void playSound(int soundId);

// initialization
void clearAllObjects();
void buildQueue(int level);
void startLevel(int level);
void startNewGame();

// input
void readKeys();
bool keyPressedNow(int keyId);

// level map and tiles
const char* getMapRow(int level, int screen, int row);
char tileAt(int col, int row);
bool isSolidChar(char c);
bool isSolidCell(int col, int row);
bool isLadderCell(int col, int row);
bool isWaterCell(int col, int row);
bool isPlatformCell(int col, int row);
bool isStandable(int col, int row);
int toCol(float x);
int toRow(float y);
void addMarker(int kind, int col, int row);
void addMapPickup(int type, int col, int row);
void addVine(int col, int row);
void loadLevelMap(int level);
void touchCrumble(int col, int row);
void updateCrumbles();
float vineAngle(int vineId);
float vineCurrentLength(int vineId);
void vinePoint(int vineId, float distance, float* pointX, float* pointY);
void cutVine(int vineId);
void updateVines();

// movement and physics
void showMessage(const char* text, float seconds);
void moveHorizontal(float dx);
void player_gravity(float step);
bool canStandUp();
void setCrouch(bool wantCrouch);
int ladderColumnNear(float checkY);
void startClimbing(int col);
void updateClimbing(float step);
void tryGrabVine();
void updateOnVine(float step);
void updatePlayer(float step);

// collisions and health
bool boxesOverlap(float x1, float y1, float w1, float h1, float x2, float y2, float w2, float h2);
float playerCentreX();
float playerCentreY();
void loseLife();
void damagePlayer(int amount);

// weapons
float slowFactor();
void spawnBullet(float x, float y, float vx, float vy, int owner, int damage);
void addExplosion(float x, float y, bool big);
void selectWeapons();
float handY();
void useWeapon();
void whipBox(float* boxX, float* boxY, float* boxW, float* boxH);
bool whipActive();
void updateWhip();
void updateBullets(float step);
void explode(float x, float y);
void updateGrenades(float step);
void updateExplosions();

// enemies
int screenOf(float x);
int aliveEnemies();
bool typeAlive(int type);
int markerKindFor(int type);
bool shooterAlreadyAt(int markerId);
int pickMarker(int kind, int screen);
void enemySize(int type, float* width, float* height);
void createEnemy(int type, float x, float y);
void updateSpawning();
void callStragglers();
void killEnemy(int id, bool giveScore);
bool enemyVisible(int id);
void damageEnemy(int id, int damage);
bool enemyMoveX(int id, float dx);
void enemyGravity(int id, float k);
bool groundAhead(int id, int dir);
bool landingExists(float x, float feetY);
void enemyWalk(int id, float speed, float k);
void updateEnemy(int id, float step);
void updateEnemies(float step);

// power-ups
void spawnPickup(int type, float x, float y, float lifeTime);
void spawnHealthRegen();
void collectPickup(int id);
void updatePickups();

// level logic and scoring
void finishLevel();
void updateGame(float dt);

// rendering
int levelPalette();
void drawCell(RenderWindow& window, char c, int col, int row, float screenX, float screenY);
void drawVines(RenderWindow& window);
void display_level(RenderWindow& window);
void drawPlayer(RenderWindow& window);
void drawEnemy(RenderWindow& window, int id);
void drawEnemies(RenderWindow& window);
void drawWeapons(RenderWindow& window);
void drawPickups(RenderWindow& window);
float secondsLeft(float untilTime);
void drawHUD(RenderWindow& window);
void drawTitleBackground(RenderWindow& window);
void drawMenu(RenderWindow& window);
void drawStory(RenderWindow& window);
void drawInstructions(RenderWindow& window);
void drawLevelComplete(RenderWindow& window);
void drawGameOver(RenderWindow& window);
void drawVictory(RenderWindow& window);
void drawPaused(RenderWindow& window);
void drawGame(RenderWindow& window);

// ============================================================================
//  SECTION 4: TEXT AND DRAWING HELPERS
// ============================================================================

// counts the characters before the '\0' at the end of a text
int textLength(const char* text)
{
    int count = 0;
    while (text[count] != '\0')
        count++;
    return count;
}

// copies source into target (target must have room for TEXT_SIZE characters)
void textCopy(char* target, const char* source)
{
    int i = 0;
    while (source[i] != '\0' && i < TEXT_SIZE - 1)
    {
        target[i] = source[i];
        i++;
    }
    target[i] = '\0';
}

// adds source to the end of target
void textAdd(char* target, const char* source)
{
    int start = textLength(target);
    int i = 0;
    while (source[i] != '\0' && start + i < TEXT_SIZE - 1)
    {
        target[start + i] = source[i];
        i++;
    }
    target[start + i] = '\0';
}

// adds a number to the end of target, with leading zeros up to "digits"
// example: value 42, digits 5  ->  "00042"
void textAddNumber(char* target, int value, int digits)
{
    if (value < 0) value = 0;

    // count how many digits the number has
    int length = 1;
    int temp = value;
    while (temp >= 10)
    {
        temp = temp / 10;
        length++;
    }
    if (length < digits) length = digits;

    // fill the digits from the right side to the left side
    char number[16];
    number[length] = '\0';
    for (int i = length - 1; i >= 0; i--)
    {
        number[i] = (char)('0' + value % 10);
        value = value / 10;
    }
    textAdd(target, number);
}

// Draws one frame of a picture.  x, y = top-left corner on the screen.
// A negative x-scale mirrors the picture, so we move it right by its width.
void drawFrame(RenderWindow& window, Texture& texture, IntRect rect, float x, float y, float scale, bool mirror)
{
    drawSprite.setTexture(texture);
    drawSprite.setTextureRect(rect);
    if (mirror)
    {
        drawSprite.setScale(-scale, scale);
        drawSprite.setPosition(x + rect.width * scale, y);
    }
    else
    {
        drawSprite.setScale(scale, scale);
        drawSprite.setPosition(x, y);
    }
    window.draw(drawSprite);
}

// Draws a frame stretched to any width and height (bars, boxes, backgrounds)
void drawStretched(RenderWindow& window, Texture& texture, IntRect rect, float x, float y, float w, float h)
{
    drawSprite.setTexture(texture);
    drawSprite.setTextureRect(rect);
    drawSprite.setScale(w / rect.width, h / rect.height);
    drawSprite.setPosition(x, y);
    window.draw(drawSprite);
}

// rectangle of tile number "index" inside Data/extra.png
IntRect extraRect(int index)
{
    return IntRect((index % 8) * 16, (index / 8) * 16, 16, 16);
}

// a filled box in one colour (made from a single-colour tile)
void drawBox(RenderWindow& window, int colourTile, float x, float y, float w, float h)
{
    drawStretched(window, extraTexture, extraRect(colourTile), x, y, w, h);
}

// position of a letter in the NES font inside sheet 1 (8 x 8 characters)
IntRect charRect(char c)
{
    if (c >= 'a' && c <= 'z')
        c = (char)(c - 'a' + 'A');
    if (c >= '0' && c <= '9') return IntRect((c - '0') * 8, 24, 8, 8);
    if (c >= 'A' && c <= 'O') return IntRect(8 + (c - 'A') * 8, 32, 8, 8);
    if (c >= 'P' && c <= 'Z') return IntRect((c - 'P') * 8, 40, 8, 8);
    switch (c)
    {
    case '!': return IntRect(8, 16, 8, 8);
    case '"': return IntRect(16, 16, 8, 8);
    case '&': return IntRect(48, 16, 8, 8);
    case '\'': return IntRect(56, 16, 8, 8);
    case ',': return IntRect(96, 16, 8, 8);
    case '-': return IntRect(104, 16, 8, 8);
    case '.': return IntRect(112, 16, 8, 8);
    case '/': return IntRect(120, 16, 8, 8);
    case ':': return IntRect(80, 24, 8, 8);
    case '<': return IntRect(96, 24, 8, 8);
    case '=': return IntRect(104, 24, 8, 8);
    case '>': return IntRect(112, 24, 8, 8);
    case '?': return IntRect(120, 24, 8, 8);
    default: return IntRect(0, 16, 8, 8);    // space or unknown character
    }
}

// draws a text with the NES font, scale 2 = 16 pixel letters
void drawText(RenderWindow& window, const char* text, float x, float y, float scale)
{
    int length = textLength(text);
    for (int i = 0; i < length; i++)
        drawFrame(window, sheet1Texture[PAL_PURPLE], charRect(text[i]), x + i * 8 * scale, y, scale, false);
}

// same as drawText, but centred around centreX
void drawTextCentered(RenderWindow& window, const char* text, float centreX, float y, float scale)
{
    float width = textLength(text) * 8 * scale;
    drawText(window, text, centreX - width / 2, y, scale);
}

// ============================================================================
//  SECTION 5: ASSET LOADING
// ============================================================================
void loadTexture(Texture& texture, const char* path)
{
    if (!texture.loadFromFile(path))
    {
        cout << "WARNING: could not load " << path << endl;
        allTexturesLoaded = false;
    }
}

void loadAllTextures()
{
    for (int i = 0; i < 5; i++)
    {
        loadTexture(sheet1Texture[i], SHEET1_FILES[i]);
        loadTexture(sheet2Texture[i], SHEET2_FILES[i]);
        loadTexture(sheet3Texture[i], SHEET3_FILES[i]);
    }
    loadTexture(backgroundTexture[0], BACKGROUND_FILES[0]);
    for (int i = 1; i < 3; i++)
    {
        // if a level background is missing, use the level 1 background
        if (!backgroundTexture[i].loadFromFile(BACKGROUND_FILES[i]))
            backgroundTexture[i] = backgroundTexture[0];
    }
    loadTexture(extraTexture, "Data/extra.png");
    loadTexture(blockTexture, "Data/block1.png");
    if (!allTexturesLoaded)
        cout << "Some pictures are missing. Run the game from the folder that contains Data/ and Assets/." << endl;
}

// loads every sound effect (a missing file only gives a warning)
void loadAllSounds()
{
    for (int i = 0; i < SOUND_COUNT; i++)
    {
        soundLoaded[i] = soundBuffers[i].loadFromFile(SOUND_FILES[i]);
        if (soundLoaded[i])
        {
            sounds[i].setBuffer(soundBuffers[i]);
            sounds[i].setVolume(40);
        }
        else
            cout << "WARNING: could not load " << SOUND_FILES[i] << endl;
    }
}

void playSound(int soundId)
{
    if (soundLoaded[soundId])
        sounds[soundId].play();          // NOT IN ALLOWED LIST: play
}

// ============================================================================
//  SECTION 6: INITIALIZATION
// ============================================================================

// switches off every enemy, bullet, grenade and explosion
void clearAllObjects()
{
    for (int i = 0; i < MAX_ENEMIES; i++) enemyActive[i] = false;
    for (int i = 0; i < MAX_BULLETS; i++) bulletActive[i] = false;
    for (int i = 0; i < MAX_GRENADES; i++) grenadeActive[i] = false;
    for (int i = 0; i < MAX_EXPLOSIONS; i++) explosionActive[i] = false;
}

// Builds the enemy queue so the types take turns:
// crawler, jumper, insect, crawler, jumper, insect, ...
// This way many enemies of the SAME type never come together.
void buildQueue(int level)
{
    int left[ENEMY_TYPES];                  // how many of each type are still to add
    for (int type = 0; type < ENEMY_TYPES; type++)
        left[type] = LEVEL_ENEMIES[level - 1][type];

    spawnTotal = 0;
    bool added = true;
    while (added)                           // one "round" adds one enemy of every type
    {
        added = false;
        for (int type = 0; type < ENEMY_TYPES; type++)
        {
            if (left[type] > 0)
            {
                spawnQueue[spawnTotal] = type;
                spawnTotal++;
                left[type]--;
                added = true;
            }
        }
    }
}

void startLevel(int level)
{
    loadLevelMap(level);
    clearAllObjects();

    buildQueue(level);
    spawnNext = 0;
    enemiesRemoved = 0;
    lastSpawnTime = 0;
    exitWaitStart = 0;
    maxAlive = MAX_ALIVE;

    levelTime = 0;
    lastHealthSpawn = 0;
    shieldUntil = -1;
    slowUntil = -1;
    doubleJumpUntil = -1;
    boostUntil = -1;
    currentScreen = 0;

    // Quinn starts every level with full health and fresh ammo
    playerX = levelStartX;
    playerY = levelStartY;
    playerVX = 0;
    playerVY = 0;
    playerW = PLAYER_W;
    playerH = PLAYER_H;
    playerOnGround = false;
    playerCrouching = false;
    playerClimbing = false;
    playerFacingRight = true;
    playerRunning = false;
    playerVine = -1;
    playerVineDist = 0;
    playerVineReleaseTime = -10;
    playerUsedDoubleJump = false;
    playerHealth = MAX_HEALTH;
    playerWeapon = WEAPON_WHIP;
    playerBullets = MAGNUM_START_AMMO;
    playerGrenades = GRENADE_START_AMMO;
    playerLastHitTime = -10;
    playerAttackStart = -10;
    playerAttackWeapon = WEAPON_WHIP;
    playerWhipSwing = 0;
    playerSafeX = levelStartX;
    playerSafeY = levelStartY;
    playerAnimTime = 0;

    textCopy(messageText, "LEVEL ");
    textAddNumber(messageText, level, 1);
    textAdd(messageText, " - ");
    textAdd(messageText, LEVEL_NAME[level - 1]);
    messageUntil = 3;
    gameState = STATE_PLAYING;
}

void startNewGame()
{
    score = 0;
    playerLives = START_LIVES;
    playerCarryHP = 0;
    playerDiedInGame = false;
    startLevel(1);
}

// ============================================================================
//  SECTION 7: INPUT
// ============================================================================
void readKeys()
{
    keyDown[KEY_LEFT] = Keyboard::isKeyPressed(Keyboard::Left) || Keyboard::isKeyPressed(Keyboard::A);
    keyDown[KEY_RIGHT] = Keyboard::isKeyPressed(Keyboard::Right) || Keyboard::isKeyPressed(Keyboard::D);
    keyDown[KEY_UP] = Keyboard::isKeyPressed(Keyboard::Up) || Keyboard::isKeyPressed(Keyboard::W);
    keyDown[KEY_DOWN] = Keyboard::isKeyPressed(Keyboard::Down) || Keyboard::isKeyPressed(Keyboard::S);
    keyDown[KEY_JUMP] = Keyboard::isKeyPressed(Keyboard::Space);
    keyDown[KEY_RUN] = Keyboard::isKeyPressed(Keyboard::LShift) || Keyboard::isKeyPressed(Keyboard::RShift);
    keyDown[KEY_ATTACK] = Keyboard::isKeyPressed(Keyboard::F) || Keyboard::isKeyPressed(Keyboard::J) ||
                          Keyboard::isKeyPressed(Keyboard::LControl);
    keyDown[KEY_WEAPON1] = Keyboard::isKeyPressed(Keyboard::Num1);
    keyDown[KEY_WEAPON2] = Keyboard::isKeyPressed(Keyboard::Num2);
    keyDown[KEY_WEAPON3] = Keyboard::isKeyPressed(Keyboard::Num3);
    keyDown[KEY_NEXT_WEAPON] = Keyboard::isKeyPressed(Keyboard::Q) || Keyboard::isKeyPressed(Keyboard::Tab);
    keyDown[KEY_PAUSE] = Keyboard::isKeyPressed(Keyboard::P);
    keyDown[KEY_ENTER] = Keyboard::isKeyPressed(Keyboard::Enter);
    keyDown[KEY_ESCAPE] = Keyboard::isKeyPressed(Keyboard::Escape);
}

// true only in the first frame of a key press (so one press = one action)
bool keyPressedNow(int keyId)
{
    return keyDown[keyId] && !keyWasDown[keyId];
}

// ============================================================================
//  SECTION 8: LEVEL MAP AND TILES
// ============================================================================

// returns one row of text of the level map
const char* getMapRow(int level, int screen, int row)
{
    if (level == 1) return L1_MAP[screen][row];
    if (level == 2) return L2_MAP[screen][row];
    return L3_MAP[screen][row];
}

char tileAt(int col, int row)
{
    if (col < 0 || col >= levelCols) return '#';    // the level edges act as walls
    if (row < 0 || row >= ROWS) return '.';
    return levelMap[row][col];
}

bool isSolidChar(char c)
{
    return c == '#' || c == 'K' || c == 'R' || c == 'Z';
}

bool isSolidCell(int col, int row)
{
    return isSolidChar(tileAt(col, row));
}

bool isLadderCell(int col, int row)
{
    return tileAt(col, row) == 'H';
}

bool isWaterCell(int col, int row)
{
    return tileAt(col, row) == 'W';
}

// one-way platforms: you can stand on them and jump through them from below
bool isPlatformCell(int col, int row)
{
    char c = tileAt(col, row);
    if (c == '=') return true;
    if (c == 'C') return crumbleFallTime[row][col] < 0;
    if (c == 'H') return tileAt(col, row - 1) != 'H';     // the top of a ladder
    return false;
}

// can something stand on top of this cell?
bool isStandable(int col, int row)
{
    return isSolidCell(col, row) || isPlatformCell(col, row);
}

int toCol(float x)
{
    return (int)floor(x / CELL);
}

int toRow(float y)
{
    return (int)floor(y / CELL);
}

void addMarker(int kind, int col, int row)
{
    if (markerCount >= MAX_MARKERS) return;
    markerKind[markerCount] = kind;
    markerX[markerCount] = col * CELL + CELL / 2.0f;
    markerY[markerCount] = (row + 1) * CELL;
    markerScreen[markerCount] = col / SCREEN_COLS;
    markerCount++;
}

void addMapPickup(int type, int col, int row)
{
    for (int i = 0; i < MAX_PICKUPS; i++)
    {
        if (!pickupActive[i])
        {
            pickupActive[i] = true;
            pickupType[i] = type;
            pickupX[i] = col * CELL + 8;
            pickupY[i] = row * CELL + 16;
            pickupSpawnTime[i] = 0;
            pickupLifeTime[i] = 0;
            return;
        }
    }
}

void addVine(int col, int row)
{
    if (vineCount >= MAX_VINES) return;
    vineAnchorX[vineCount] = col * CELL + CELL / 2.0f;
    vineAnchorY[vineCount] = row * CELL + 16;
    vinePhase[vineCount] = vineCount * 1.7f;
    vineDestroyed[vineCount] = false;
    vineDestroyedTime[vineCount] = -100;
    vineCount++;
}

// copies the screens of the level into levelMap and reads the markers
void loadLevelMap(int level)
{
    currentLevel = level;
    if (level == 1) screenCount = L1_SCREENS;
    else if (level == 2) screenCount = L2_SCREENS;
    else screenCount = L3_SCREENS;
    levelCols = screenCount * SCREEN_COLS;
    markerCount = 0;
    vineCount = 0;
    levelStartX = 100;
    levelStartY = 600;
    exitX = 0;
    exitY = 0;
    for (int i = 0; i < MAX_PICKUPS; i++)
        pickupActive[i] = false;

    for (int screen = 0; screen < screenCount; screen++)
    {
        for (int row = 0; row < ROWS; row++)
        {
            const char* line = getMapRow(level, screen, row);
            int lineLength = textLength(line);
            for (int c = 0; c < SCREEN_COLS; c++)
            {
                char ch = '.';
                if (c < lineLength)
                    ch = line[c];
                int col = screen * SCREEN_COLS + c;
                crumbleTouchTime[row][col] = -1;
                crumbleFallTime[row][col] = -1;

                switch (ch)
                {
                case 'P':
                    levelStartX = col * CELL + 14;
                    levelStartY = (row + 1) * CELL - PLAYER_H;
                    ch = '.';
                    break;
                case 'g': addMarker(MARK_GROUND, col, row); ch = '.'; break;
                case 'a': addMarker(MARK_AIR, col, row); ch = '.'; break;
                case 's': addMarker(MARK_SHOOTER, col, row); ch = '.'; break;
                case 'w': addMarker(MARK_WATER, col, row); ch = 'W'; break;
                case 'v': addVine(col, row); ch = 'L'; break;
                case 'T': addMapPickup(PICKUP_TIME, col, row); ch = '.'; break;
                case 'J': addMapPickup(PICKUP_DJUMP, col, row); ch = '.'; break;
                case 'A': addMapPickup(PICKUP_AMMO, col, row); ch = '.'; break;
                case 'E': exitX = col * CELL; exitY = row * CELL; break;
                default: break;
                }
                levelMap[row][col] = ch;
            }
        }
    }
}

// A crumbling girder starts shaking when Quinn stands on it, falls after
// 0.6 seconds and grows back after 5 seconds.
void touchCrumble(int col, int row)
{
    if (tileAt(col, row) == 'C' && crumbleFallTime[row][col] < 0 && crumbleTouchTime[row][col] < 0)
        crumbleTouchTime[row][col] = levelTime;
}

void updateCrumbles()
{
    for (int row = 0; row < ROWS; row++)
    {
        for (int col = 0; col < levelCols; col++)
        {
            if (levelMap[row][col] != 'C') continue;
            if (crumbleFallTime[row][col] < 0 && crumbleTouchTime[row][col] >= 0 && levelTime - crumbleTouchTime[row][col] > 0.6f)
                crumbleFallTime[row][col] = levelTime;
            if (crumbleFallTime[row][col] >= 0 && levelTime - crumbleFallTime[row][col] > 5.0f)
            {
                crumbleFallTime[row][col] = -1;
                crumbleTouchTime[row][col] = -1;
            }
        }
    }
}

// the vines swing like a pendulum: angle = maximum * sin(time)
float vineAngle(int vineId)
{
    return VINE_SWING * sin(levelTime * VINE_SPEED + vinePhase[vineId]);
}

// length of the vine now (0 when it has been cut)
float vineCurrentLength(int vineId)
{
    if (vineDestroyed[vineId]) return 0;
    return VINE_LENGTH;
}

// point on the vine "distance" pixels below the anchor (answer through pointers)
void vinePoint(int vineId, float distance, float* pointX, float* pointY)
{
    float angle = vineAngle(vineId);
    *pointX = vineAnchorX[vineId] + sin(angle) * distance;
    *pointY = vineAnchorY[vineId] + cos(angle) * distance;
}

void cutVine(int vineId)
{
    if (vineDestroyed[vineId]) return;
    vineDestroyed[vineId] = true;
    vineDestroyedTime[vineId] = levelTime;
}

void updateVines()
{
    for (int i = 0; i < vineCount; i++)
    {
        if (vineDestroyed[i] && levelTime - vineDestroyedTime[i] > VINE_REGROW)
        {
            vineDestroyed[i] = false;      // the vine grows back
        }
    }
}

// ============================================================================
//  SECTION 9: COLLISIONS AND HEALTH
// ============================================================================

// true if two rectangles (x, y, width, height) overlap
bool boxesOverlap(float x1, float y1, float w1, float h1, float x2, float y2, float w2, float h2)
{
    return x1 < x2 + w2 && x1 + w1 > x2 && y1 < y2 + h2 && y1 + h1 > y2;
}

float playerCentreX()
{
    return playerX + playerW / 2.0f;
}

float playerCentreY()
{
    return playerY + playerH / 2.0f;
}

void showMessage(const char* text, float seconds)
{
    textCopy(messageText, text);
    messageUntil = levelTime + seconds;
}

void loseLife()
{
    if (gameState != STATE_PLAYING) return;
    playerLives--;
    playerDiedInGame = true;
    playSound(SND_HURT);
    if (playerLives <= 0)
    {
        playerHealth = 0;
        gameState = STATE_GAME_OVER;
        stateStartTime = realTime;
        return;
    }
    // respawn at the last safe place; enemies and items keep their state
    playerHealth = MAX_HEALTH + playerCarryHP;    // extra HP from health regeneration
    playerCarryHP = 0;
    playerX = playerSafeX;
    playerY = playerSafeY;
    // the safe place must have ground under it, otherwise use the level start
    if (!isStandable(toCol(playerX + playerW / 2.0f), toRow(playerY + PLAYER_H + 1)))
    {
        playerX = levelStartX;
        playerY = levelStartY;
    }
    playerVX = 0;
    playerVY = 0;
    playerClimbing = false;
    playerCrouching = false;
    playerH = PLAYER_H;
    playerVine = -1;
    playerLastHitTime = levelTime;                // short invulnerability after respawning

    char text[TEXT_SIZE];
    textCopy(text, "OUCH! LIVES LEFT ");
    textAddNumber(text, playerLives, 1);
    showMessage(text, 2);
}

void damagePlayer(int amount)
{
    if (gameState != STATE_PLAYING) return;
    if (levelTime - playerLastHitTime < INVULNERABLE_TIME) return;

    // health regeneration power-up: 75% less damage for 4 seconds
    if (levelTime < shieldUntil)
        amount = (amount + 3) / 4;

    playerHealth -= amount;
    playerLastHitTime = levelTime;
    playSound(SND_HURT);
    if (playerHealth <= 0)
        loseLife();
}

// ============================================================================
//  SECTION 10: MOVEMENT AND PHYSICS
// ============================================================================

// Horizontal movement with three collision points on the side we move to
// (top, middle and bottom), as shown in the collision video.
void moveHorizontal(float dx)
{
    float newX = playerX + dx;
    float pointsY[3] = { playerY + 2, playerY + playerH / 2.0f, playerY + playerH - 2 };

    if (dx > 0)
    {
        int col = toCol(newX + playerW - 0.01f);
        for (int i = 0; i < 3; i++)
        {
            if (isSolidCell(col, toRow(pointsY[i])))
            {
                newX = col * CELL - playerW;     // stop just left of the wall
                break;
            }
        }
    }
    else if (dx < 0)
    {
        int col = toCol(newX);
        for (int i = 0; i < 3; i++)
        {
            if (isSolidCell(col, toRow(pointsY[i])))
            {
                newX = (col + 1) * CELL;         // stop just right of the wall
                break;
            }
        }
    }
    if (newX < 0) newX = 0;
    if (newX > levelCols * CELL - playerW) newX = levelCols * CELL - playerW;
    playerX = newX;
}

// Vertical movement and gravity (extended version of the starter's
// player_gravity).  Three collision points at the bottom and three at the top.
void player_gravity(float step)
{
    playerVY += GRAVITY * step;
    if (playerVY >= TERMINAL_VELOCITY) playerVY = TERMINAL_VELOCITY;

    float oldBottom = playerY + playerH;
    float offset_y = playerY + playerVY * step;
    float pointsX[3] = { playerX + 2, playerX + playerW / 2.0f, playerX + playerW - 2 };
    playerOnGround = false;

    if (playerVY > 0)          // falling: check the three points under the feet
    {
        int row = toRow(offset_y + playerH);
        float rowTop = row * CELL;
        for (int i = 0; i < 3; i++)
        {
            int col = toCol(pointsX[i]);
            bool land = isSolidCell(col, row) || (isPlatformCell(col, row) && oldBottom <= rowTop + 0.5f);
            if (land)
            {
                offset_y = rowTop - playerH;
                playerVY = 0;
                playerOnGround = true;
                playerUsedDoubleJump = false;
                break;
            }
        }
        if (playerOnGround)
        {
            for (int i = 0; i < 3; i++)
                touchCrumble(toCol(pointsX[i]), row);
        }
    }
    else if (playerVY < 0)     // rising: check the three points above the head
    {
        int row = toRow(offset_y);
        for (int i = 0; i < 3; i++)
        {
            if (isSolidCell(toCol(pointsX[i]), row))
            {
                offset_y = (row + 1) * CELL;
                playerVY = 0;
                break;
            }
        }
    }
    playerY = offset_y;
}

// is there room above Quinn to stand up after ducking?
bool canStandUp()
{
    float top = playerY + playerH - PLAYER_H;
    float pointsX[3] = { playerX + 2, playerX + playerW / 2.0f, playerX + playerW - 2 };
    for (int i = 0; i < 3; i++)
    {
        if (isSolidCell(toCol(pointsX[i]), toRow(top)) || isSolidCell(toCol(pointsX[i]), toRow(top + CELL / 2)))
            return false;
    }
    return true;
}

void setCrouch(bool wantCrouch)
{
    if (wantCrouch && !playerCrouching)
    {
        playerCrouching = true;
        playerY += PLAYER_H - PLAYER_CROUCH_H;    // keep the feet on the floor
        playerH = PLAYER_CROUCH_H;
    }
    else if (!wantCrouch && playerCrouching && canStandUp())
    {
        playerCrouching = false;
        playerY -= PLAYER_H - PLAYER_CROUCH_H;
        playerH = PLAYER_H;
    }
}

// column of a ladder Quinn can grab at height checkY, or -1.
// He must be roughly in the middle of the ladder.
int ladderColumnNear(float checkY)
{
    int col = toCol(playerCentreX());
    if (!isLadderCell(col, toRow(checkY))) return -1;
    float ladderCentre = col * CELL + CELL / 2.0f;
    if (fabs(playerCentreX() - ladderCentre) > 26) return -1;
    return col;
}

void startClimbing(int col)
{
    playerClimbing = true;
    playerCrouching = false;
    playerH = PLAYER_H;
    playerVX = 0;
    playerVY = 0;
    playerX = col * CELL + CELL / 2.0f - playerW / 2.0f;   // snap to the ladder
}

void updateClimbing(float step)
{
    int col = toCol(playerCentreX());
    if (keyDown[KEY_UP]) playerY -= CLIMB_SPEED * step;
    if (keyDown[KEY_DOWN]) playerY += CLIMB_SPEED * step;
    if (keyDown[KEY_UP] || keyDown[KEY_DOWN])
        playerAnimTime += step / 60.0f;

    float feet = playerY + playerH;
    // reached the top: the cell at the feet is not a ladder any more
    if (keyDown[KEY_UP] && !isLadderCell(col, toRow(feet - 1)))
    {
        playerY = (toRow(feet - 1) + 1) * CELL - playerH;
        playerClimbing = false;
        playerOnGround = true;
        return;
    }
    // reached the bottom: ground under the feet
    if (keyDown[KEY_DOWN] && isSolidCell(col, toRow(feet)))
    {
        playerY = toRow(feet) * CELL - playerH;
        playerClimbing = false;
        playerOnGround = true;
        return;
    }
    // no ladder left around the body (climbed off the bottom end)
    if (!isLadderCell(col, toRow(feet - 1)) && !isLadderCell(col, toRow(playerY + 10)))
    {
        playerClimbing = false;
        return;
    }
    // jump off the ladder sideways
    if (keyPressedNow(KEY_JUMP) && (keyDown[KEY_LEFT] || keyDown[KEY_RIGHT]))
    {
        playerClimbing = false;
        playerVY = JUMP_SPEED * 0.6f;
        playerFacingRight = keyDown[KEY_RIGHT];
        playSound(SND_JUMP);
    }
}

// grab a vine when Quinn's hands come close to it in the air
void tryGrabVine()
{
    if (playerOnGround || playerClimbing) return;
    if (levelTime - playerVineReleaseTime < 0.4f) return;
    float handX = playerCentreX();
    float handYPos = playerY + 8;
    for (int i = 0; i < vineCount; i++)
    {
        float length = vineCurrentLength(i);
        if (length < 100) continue;
        for (float d = length * 0.25f; d <= length; d += 12)
        {
            float pointX, pointY;
            vinePoint(i, d, &pointX, &pointY);
            if (fabs(pointX - handX) < 44 && fabs(pointY - handYPos) < 56)
            {
                playerVine = i;
                playerVineDist = d;
                playerVX = 0;
                playerVY = 0;
                return;
            }
        }
    }
}

void updateOnVine(float step)
{
    float length = vineCurrentLength(playerVine);
    if (length < playerVineDist || vineDestroyed[playerVine])
    {
        playerVine = -1;                 // the vine was cut: fall down
        playerVineReleaseTime = levelTime;
        return;
    }
    if (keyDown[KEY_UP] && playerVineDist > length * 0.3f) playerVineDist -= 2 * step;
    if (keyDown[KEY_DOWN] && playerVineDist < length) playerVineDist += 2 * step;
    if (keyDown[KEY_LEFT]) playerFacingRight = false;
    if (keyDown[KEY_RIGHT]) playerFacingRight = true;

    // Quinn hangs from the vine with his hands
    float handX, handYPos;
    vinePoint(playerVine, playerVineDist, &handX, &handYPos);
    playerX = handX - playerW / 2.0f;
    playerY = handYPos - 8;
    playerAnimTime += step / 60.0f;

    if (keyPressedNow(KEY_JUMP))
    {
        // let go: jump off the vine in the direction Quinn is facing
        playerVY = JUMP_SPEED;
        playerVine = -1;
        playerVineReleaseTime = levelTime;
        playSound(SND_JUMP);
    }
}

// all of Quinn's movement for one frame
void updatePlayer(float step)
{
    if (playerVine >= 0)
    {
        updateOnVine(step);
        return;
    }

    if (playerClimbing)
    {
        updateClimbing(step);
        if (playerClimbing) return;
    }

    // --- start climbing a ladder ---------------------------------------
    if (keyDown[KEY_UP] && !playerCrouching)
    {
        int col = ladderColumnNear(playerY + playerH - 4);
        if (col < 0)
            col = ladderColumnNear(playerY + playerH / 2.0f);
        if (col >= 0 && !(playerOnGround && !isLadderCell(col, toRow(playerY + playerH - 4))))
        {
            startClimbing(col);
            return;
        }
    }
    if (keyDown[KEY_DOWN] && playerOnGround)
    {
        int col = ladderColumnNear(playerY + playerH + 4);     // ladder under the feet
        if (col >= 0)
        {
            startClimbing(col);
            playerY += 6;
            return;
        }
    }

    // --- duck ----------------------------------------------------------
    setCrouch(keyDown[KEY_DOWN] && playerOnGround);

    // --- walk / run / crawl --------------------------------------------
    int dir = 0;
    if (keyDown[KEY_LEFT]) dir = -1;
    if (keyDown[KEY_RIGHT]) dir = 1;
    if (keyDown[KEY_LEFT] && keyDown[KEY_RIGHT]) dir = 0;
    playerRunning = keyDown[KEY_RUN];

    float speed = WALK_SPEED;
    if (playerCrouching)
    {
        if (keyDown[KEY_RUN]) speed = CROUCH_RUN_SPEED;
        else speed = CROUCH_SPEED;
    }
    else if (keyDown[KEY_RUN])
        speed = RUN_SPEED;

    // after jumping off a vine Quinn flies forward until he lands
    bool vineLaunch = !playerOnGround && levelTime - playerVineReleaseTime < 0.8f;
    if (vineLaunch)
    {
        if (playerFacingRight) playerVX = RUN_SPEED;
        else playerVX = -RUN_SPEED;
    }
    else
        playerVX = dir * speed;
    if (dir != 0 && !vineLaunch)
        playerFacingRight = (dir > 0);

    // --- jump and double jump ------------------------------------------
    if (keyPressedNow(KEY_JUMP))
    {
        if (playerOnGround)
        {
            setCrouch(false);
            if (!playerCrouching)
            {
                playerVY = JUMP_SPEED;
                playerOnGround = false;
                playSound(SND_JUMP);
            }
        }
        else if (levelTime < doubleJumpUntil && !playerUsedDoubleJump)
        {
            playerVY = DOUBLE_JUMP_SPEED;     // second jump in the air
            playerUsedDoubleJump = true;
            playSound(SND_JUMP);
        }
    }
    moveHorizontal(playerVX * step);
    player_gravity(step);

    if (playerVX != 0 && playerOnGround)
        playerAnimTime += step / 60.0f;

    tryGrabVine();

    // --- remember the last safe place to respawn ------------------------
    if (playerOnGround && !playerCrouching)
    {
        int row = toRow(playerY + playerH + 1);
        int colLeft = toCol(playerX + 2);
        int colRight = toCol(playerX + playerW - 2);
        bool leftFirm = isSolidCell(colLeft, row) || tileAt(colLeft, row) == '=' || tileAt(colLeft, row) == 'H';
        bool rightFirm = isSolidCell(colRight, row) || tileAt(colRight, row) == '=' || tileAt(colRight, row) == 'H';
        if (leftFirm && rightFirm)
        {
            playerSafeX = playerX;
            playerSafeY = playerY;
        }
    }

    // --- falling into a pit or into the water --------------------------
    if (playerY > SCREEN_H)
    {
        loseLife();
        return;
    }
    if (isWaterCell(toCol(playerCentreX()), toRow(playerY + playerH - 20)))
    {
        loseLife();
        return;
    }
}

// ============================================================================
//  SECTION 11: WEAPONS
// ============================================================================

// time dilation: enemies, projectiles and bullets move at 50% speed
float slowFactor()
{
    if (levelTime < slowUntil) return 0.5f;
    return 1.0f;
}

// finds a free bullet slot and fills it
void spawnBullet(float x, float y, float vx, float vy, int owner, int damage)
{
    for (int i = 0; i < MAX_BULLETS; i++)
    {
        if (!bulletActive[i])
        {
            bulletActive[i] = true;
            bulletX[i] = x;
            bulletY[i] = y;
            bulletVX[i] = vx;
            bulletVY[i] = vy;
            bulletOwner[i] = owner;
            bulletDamage[i] = damage;
            return;
        }
    }
}

void addExplosion(float x, float y, bool big)
{
    for (int i = 0; i < MAX_EXPLOSIONS; i++)
    {
        if (!explosionActive[i])
        {
            explosionActive[i] = true;
            explosionX[i] = x;
            explosionY[i] = y;
            explosionStartTime[i] = levelTime;
            explosionBig[i] = big;
            return;
        }
    }
}

void selectWeapons()
{
    if (keyDown[KEY_WEAPON1]) playerWeapon = WEAPON_WHIP;
    if (keyDown[KEY_WEAPON2]) playerWeapon = WEAPON_MAGNUM;
    if (keyDown[KEY_WEAPON3]) playerWeapon = WEAPON_GRENADE;
    if (keyPressedNow(KEY_NEXT_WEAPON)) playerWeapon = (playerWeapon + 1) % 3;
}

// height of Quinn's hand (lower while ducking)
float handY()
{
    if (playerCrouching) return playerY + 12;
    return playerY + 28;
}

void useWeapon()
{
    if (!keyPressedNow(KEY_ATTACK)) return;    // one attack per key press
    if (playerClimbing) return;
    float since = levelTime - playerAttackStart;

    if (playerWeapon == WEAPON_WHIP)
    {
        if (since < WHIP_COOLDOWN) return;
        playerAttackStart = levelTime;
        playerAttackWeapon = WEAPON_WHIP;
        playerWhipSwing++;
        playSound(SND_WHIP);
    }
    else if (playerWeapon == WEAPON_MAGNUM)
    {
        if (since < MAGNUM_COOLDOWN) return;
        if (playerBullets <= 0)
        {
            showMessage("NO MAGNUM AMMO", 1.5f);
            return;
        }
        playerBullets--;
        playerAttackStart = levelTime;
        playerAttackWeapon = WEAPON_MAGNUM;
        int damage = MAGNUM_DAMAGE;
        if (levelTime < boostUntil) damage = MAGNUM_DAMAGE * 2;
        float bulletStartX = playerX - 48;
        float bulletSpeed = -BULLET_SPEED;
        if (playerFacingRight)
        {
            bulletStartX = playerX + playerW;
            bulletSpeed = BULLET_SPEED;
        }
        spawnBullet(bulletStartX, handY(), bulletSpeed, 0, 0, damage);
        playSound(SND_SHOT);
    }
    else
    {
        if (since < GRENADE_COOLDOWN) return;
        if (playerGrenades <= 0)
        {
            showMessage("NO GRENADES", 1.5f);
            return;
        }
        for (int i = 0; i < MAX_GRENADES; i++)
        {
            if (!grenadeActive[i])
            {
                grenadeActive[i] = true;
                grenadeX[i] = playerCentreX();
                grenadeY[i] = playerY + 10;
                grenadeVX[i] = (playerFacingRight ? 7.0f : -7.0f) + playerVX * 0.3f;
                grenadeVY[i] = -10;
                grenadeStartTime[i] = levelTime;
                playerGrenades--;
                playerAttackStart = levelTime;
                playerAttackWeapon = WEAPON_GRENADE;
                playSound(SND_JUMP);
                break;
            }
        }
    }
}

// the area the laser whip reaches (it stretches out over 0.25 seconds)
void whipBox(float* boxX, float* boxY, float* boxW, float* boxH)
{
    float t = (levelTime - playerAttackStart) / WHIP_TIME;
    if (t > 1) t = 1;
    *boxW = 40 + (WHIP_RANGE - 40) * t;
    *boxH = 34;
    *boxY = handY() - 8;
    if (playerFacingRight) *boxX = playerX + playerW;
    else *boxX = playerX - *boxW;
}

bool whipActive()
{
    return playerAttackWeapon == WEAPON_WHIP && levelTime - playerAttackStart < WHIP_TIME;
}

void updateWhip()
{
    if (!whipActive()) return;
    float x, y, w, h;
    whipBox(&x, &y, &w, &h);

    for (int i = 0; i < MAX_ENEMIES; i++)
    {
        if (!enemyActive[i] || enemyLastWhipSwing[i] == playerWhipSwing) continue;
        if (boxesOverlap(x, y, w, h, enemyX[i], enemyY[i], enemyW[i], enemyH[i]))
        {
            enemyLastWhipSwing[i] = playerWhipSwing;     // each enemy only once per swing
            damageEnemy(i, WHIP_DAMAGE);
        }
    }
    // the whip cuts hanging vines (they grow back later)
    for (int i = 0; i < vineCount; i++)
    {
        if (i == playerVine) continue;
        float length = vineCurrentLength(i);
        for (float d = 0; d < length; d += 16)
        {
            float pointX, pointY;
            vinePoint(i, d, &pointX, &pointY);
            if (pointX > x && pointX < x + w && pointY > y && pointY < y + h)
            {
                cutVine(i);
                break;
            }
        }
    }
}

void updateBullets(float step)
{
    float k = step * slowFactor();
    float screenLeft = currentScreen * SCREEN_W;

    for (int i = 0; i < MAX_BULLETS; i++)
    {
        if (!bulletActive[i]) continue;
        bulletX[i] += bulletVX[i] * k;
        bulletY[i] += bulletVY[i] * k;
        float bw = 30;                         // shooter bolt size
        if (bulletOwner[i] == 0 || bulletOwner[i] == 2) bw = 48;
        float bh = 20;

        // leaves the screen or hits a wall
        if (bulletX[i] + bw < screenLeft || bulletX[i] > screenLeft + SCREEN_W || bulletY[i] < 0 || bulletY[i] > SCREEN_H ||
            isSolidCell(toCol(bulletX[i] + bw / 2), toRow(bulletY[i] + bh / 2)))
        {
            bulletActive[i] = false;
            continue;
        }

        if (bulletOwner[i] == 0)               // Quinn's bullet: look for an enemy
        {
            for (int e = 0; e < MAX_ENEMIES; e++)
            {
                if (!enemyActive[e] || !enemyVisible(e)) continue;
                if (!boxesOverlap(bulletX[i], bulletY[i], bw, bh, enemyX[e], enemyY[e], enemyW[e], enemyH[e])) continue;
                bulletActive[i] = false;
                // the tribal warrior's shield blocks bullets from the front,
                // unless he is swinging his bat
                bool fromFront = (bulletVX[i] > 0) != enemyFacingRight[e];
                if (enemyType[e] == ENEMY_TRIBAL && fromFront && enemyState[e] == 0)
                {
                    addExplosion(bulletX[i] + bw / 2, bulletY[i], false);
                    break;
                }
                damageEnemy(e, bulletDamage[i]);
                break;
            }
        }
        else                                   // enemy bolt or fireball: look for Quinn
        {
            if (boxesOverlap(bulletX[i], bulletY[i], bw, bh, playerX, playerY, playerW, playerH))
            {
                bulletActive[i] = false;
                damagePlayer(bulletDamage[i]);
            }
        }
    }
}

// grenade blast: hurts every enemy inside the radius and cuts vines
void explode(float x, float y)
{
    addExplosion(x, y, true);
    playSound(SND_EXPLODE);
    for (int i = 0; i < MAX_ENEMIES; i++)
    {
        if (!enemyActive[i]) continue;
        float dx = enemyX[i] + enemyW[i] / 2 - x;
        float dy = enemyY[i] + enemyH[i] / 2 - y;
        if (dx * dx + dy * dy < EXPLOSION_RADIUS * EXPLOSION_RADIUS)
            damageEnemy(i, GRENADE_DAMAGE);
    }
    for (int i = 0; i < vineCount; i++)
    {
        float pointX, pointY;
        vinePoint(i, vineCurrentLength(i), &pointX, &pointY);
        if (fabs(pointX - x) < EXPLOSION_RADIUS && fabs(pointY - y) < EXPLOSION_RADIUS && i != playerVine)
            cutVine(i);
    }
}

void updateGrenades(float step)
{
    float k = step * slowFactor();
    for (int i = 0; i < MAX_GRENADES; i++)
    {
        if (!grenadeActive[i]) continue;
        grenadeVY[i] += 0.45f * k;
        grenadeX[i] += grenadeVX[i] * k;
        grenadeY[i] += grenadeVY[i] * k;

        bool boom = levelTime - grenadeStartTime[i] > 2.0f || grenadeY[i] > SCREEN_H;
        int col = toCol(grenadeX[i]);
        int row = toRow(grenadeY[i] + 12);
        if (isSolidCell(col, row) || (grenadeVY[i] > 0 && isPlatformCell(col, row)) || isWaterCell(col, row))
            boom = true;
        for (int e = 0; e < MAX_ENEMIES && !boom; e++)
        {
            if (enemyActive[e] && enemyVisible(e) &&
                boxesOverlap(grenadeX[i] - 12, grenadeY[i] - 12, 24, 24, enemyX[e], enemyY[e], enemyW[e], enemyH[e]))
                boom = true;
        }
        if (boom)
        {
            grenadeActive[i] = false;
            explode(grenadeX[i], grenadeY[i]);
        }
    }
}

void updateExplosions()
{
    for (int i = 0; i < MAX_EXPLOSIONS; i++)
        if (explosionActive[i] && levelTime - explosionStartTime[i] > EXPLOSION_TIME)
            explosionActive[i] = false;
}

// ============================================================================
//  SECTION 12: ENEMIES
// ============================================================================

// which flip-screen an x position belongs to
int screenOf(float x)
{
    int screen = (int)floor(x / SCREEN_W);
    if (screen < 0) screen = 0;
    return screen;
}

int aliveEnemies()
{
    int count = 0;
    for (int i = 0; i < MAX_ENEMIES; i++)
        if (enemyActive[i]) count++;
    return count;
}

// where each enemy type can appear
int markerKindFor(int type)
{
    if (type == ENEMY_INSECT) return MARK_AIR;
    if (type == ENEMY_FISH) return MARK_WATER;
    if (type == ENEMY_SHOOTER) return MARK_SHOOTER;
    return MARK_GROUND;
}

// is a green shooter already standing on this spot?
bool shooterAlreadyAt(int markerId)
{
    for (int i = 0; i < MAX_ENEMIES; i++)
    {
        if (enemyActive[i] && enemyType[i] == ENEMY_SHOOTER && fabs(enemyHomeX[i] - markerX[markerId]) < 10 &&
            fabs(enemyY[i] + enemyH[i] - markerY[markerId]) < 70)
            return true;
    }
    return false;
}

// picks a random suitable marker on one screen, -1 if there is none
int pickMarker(int kind, int screen)
{
    int list[MAX_MARKERS];
    int count = 0;
    for (int i = 0; i < markerCount; i++)
    {
        if (markerKind[i] != kind || markerScreen[i] != screen) continue;
        float dx = markerX[i] - playerCentreX();
        float dy = markerY[i] - (playerY + playerH);
        if (screen == currentScreen && dx * dx + dy * dy < 260 * 260) continue;   // not on top of Quinn
        if (kind == MARK_SHOOTER && shooterAlreadyAt(i)) continue;
        list[count] = i;
        count++;
    }
    if (count == 0) return -1;
    return list[rand() % count];
}

// hit box size of each enemy type (answer through pointers)
void enemySize(int type, float* width, float* height)
{
    switch (type)
    {
    case ENEMY_CRAWLER: *width = 60; *height = 50; break;
    case ENEMY_JUMPER:  *width = 46; *height = 90; break;
    case ENEMY_INSECT:  *width = 60; *height = 50; break;
    case ENEMY_LEOPARD: *width = 66; *height = 44; break;
    case ENEMY_SHOOTER: *width = 40; *height = 90; break;
    case ENEMY_TRIBAL:  *width = 40; *height = 90; break;
    default:            *width = 60; *height = 56; break;    // fish
    }
}

// puts a new enemy into the first free slot; x, y = bottom-centre of its marker
void createEnemy(int type, float x, float y)
{
    for (int i = 0; i < MAX_ENEMIES; i++)
    {
        if (enemyActive[i]) continue;
        enemyActive[i] = true;
        enemyType[i] = type;
        enemySize(type, &enemyW[i], &enemyH[i]);
        enemyX[i] = x - enemyW[i] / 2;
        enemyY[i] = y - enemyH[i];
        enemyVX[i] = 0;
        enemyVY[i] = 0;
        enemyHP[i] = ENEMY_START_HP[type];
        enemyFacingRight[i] = playerCentreX() > x;
        enemyOnGround[i] = false;
        enemyState[i] = 0;
        enemyTimer[i] = levelTime + (rand() % 100) / 100.0f;
        enemyTimer2[i] = 0;
        enemyBaseY[i] = enemyY[i];
        enemyPhase[i] = (rand() % 628) / 100.0f;
        enemyLastWhipSwing[i] = -1;
        enemyHitTime[i] = -10;
        enemyHomeX[i] = x;
        enemyFlag[i] = false;
        if (type == ENEMY_FISH)
        {
            enemyBaseY[i] = y - CELL;         // top of the water surface
            enemyY[i] = enemyBaseY[i] + 20;   // hidden under the water
        }
        addExplosion(enemyX[i] + enemyW[i] / 2, enemyY[i] + enemyH[i] / 2, false);   // puff when it appears
        return;
    }
}

// is an enemy of this type already alive?
bool typeAlive(int type)
{
    for (int i = 0; i < MAX_ENEMIES; i++)
        if (enemyActive[i] && enemyType[i] == type)
            return true;
    return false;
}

// Enemies come ONE AT A TIME, with SPAWN_GAP seconds between them.
// Rules:  - at most MAX_ALIVE enemies alive at once
//         - never two enemies of the same type alive at once
//         - an enemy appears on Quinn's screen if it has a spawn point there
void updateSpawning()
{
    if (spawnNext >= spawnTotal) return;                 // every enemy has appeared
    if (aliveEnemies() >= maxAlive) return;              // screen is full
    if (levelTime - lastSpawnTime < SPAWN_GAP) return;   // wait a little

    // look for the first enemy in the queue that can appear now
    for (int q = spawnNext; q < spawnTotal; q++)
    {
        int type = spawnQueue[q];
        if (typeAlive(type)) continue;                   // same type already here

        int m = pickMarker(markerKindFor(type), currentScreen);
        if (m < 0) continue;                             // no spawn point on this screen

        // swap it to the front of the queue so the queue stays in order
        int temp = spawnQueue[spawnNext];
        spawnQueue[spawnNext] = spawnQueue[q];
        spawnQueue[q] = temp;

        createEnemy(type, markerX[m], markerY[m]);
        spawnNext++;
        lastSpawnTime = levelTime;
        return;
    }

    // nobody could appear here (e.g. fish on a screen without water)
    if (aliveEnemies() == 0 && levelTime > messageUntil)
        showMessage("MORE ENEMIES ON OTHER SCREENS", 2);
}

// If an enemy has walked off to another screen, bring it back to Quinn's
// screen after 4 seconds, so the player never has to hunt for it.
void callStragglers()
{
    for (int i = 0; i < MAX_ENEMIES; i++)
    {
        if (enemyActive[i] && screenOf(enemyX[i] + enemyW[i] / 2) == currentScreen)
        {
            exitWaitStart = levelTime;                   // someone is on this screen
            return;
        }
    }
    if (levelTime - exitWaitStart < 4.0f) return;

    for (int i = 0; i < MAX_ENEMIES; i++)
    {
        if (!enemyActive[i]) continue;
        int m = pickMarker(markerKindFor(enemyType[i]), currentScreen);
        if (m < 0) continue;
        int type = enemyType[i];
        enemyActive[i] = false;
        createEnemy(type, markerX[m], markerY[m]);
        exitWaitStart = levelTime;
        return;
    }
}

void killEnemy(int id, bool giveScore)
{
    enemyActive[id] = false;
    enemiesRemoved++;
    addExplosion(enemyX[id] + enemyW[id] / 2, enemyY[id] + enemyH[id] / 2, false);
    if (!giveScore) return;

    score += ENEMY_SCORE[enemyType[id]];
    playSound(SND_KILL);

    // a spiked crawler may drop extra ammo or a damage boost for the magnum
    if (enemyType[id] == ENEMY_CRAWLER)
    {
        int chance = rand() % 100;
        float dropX = enemyX[id] + enemyW[id] / 2 - 24;
        float dropY = enemyY[id] + enemyH[id] - 52;
        if (chance < 50) spawnPickup(PICKUP_AMMO, dropX, dropY, 10);
        else if (chance < 75) spawnPickup(PICKUP_BOOST, dropX, dropY, 10);
    }
}

// a fish under the water cannot be seen or hit
bool enemyVisible(int id)
{
    return !(enemyType[id] == ENEMY_FISH && enemyState[id] == 0);
}

void damageEnemy(int id, int damage)
{
    if (!enemyActive[id] || !enemyVisible(id)) return;
    enemyHP[id] -= damage;
    enemyHitTime[id] = levelTime;
    if (enemyHP[id] <= 0)
        killEnemy(id, true);
}

// moves an enemy sideways; returns true if it bumped into a wall
bool enemyMoveX(int id, float dx)
{
    float newX = enemyX[id] + dx;
    float pointsY[3] = { enemyY[id] + 2, enemyY[id] + enemyH[id] / 2, enemyY[id] + enemyH[id] - 2 };
    bool blocked = false;
    if (dx > 0)
    {
        int col = toCol(newX + enemyW[id] - 0.01f);
        for (int i = 0; i < 3; i++)
        {
            if (isSolidCell(col, toRow(pointsY[i])))
            {
                newX = col * CELL - enemyW[id];
                blocked = true;
                break;
            }
        }
    }
    else if (dx < 0)
    {
        int col = toCol(newX);
        for (int i = 0; i < 3; i++)
        {
            if (isSolidCell(col, toRow(pointsY[i])))
            {
                newX = (col + 1) * CELL;
                blocked = true;
                break;
            }
        }
    }
    enemyX[id] = newX;
    return blocked;
}

// same gravity and landing rules as Quinn
void enemyGravity(int id, float k)
{
    enemyVY[id] += GRAVITY * k;
    if (enemyVY[id] > TERMINAL_VELOCITY) enemyVY[id] = TERMINAL_VELOCITY;
    float oldBottom = enemyY[id] + enemyH[id];
    float newY = enemyY[id] + enemyVY[id] * k;
    float pointsX[3] = { enemyX[id] + 4, enemyX[id] + enemyW[id] / 2, enemyX[id] + enemyW[id] - 4 };
    enemyOnGround[id] = false;
    if (enemyVY[id] > 0)
    {
        int row = toRow(newY + enemyH[id]);
        for (int i = 0; i < 3; i++)
        {
            int col = toCol(pointsX[i]);
            if (isSolidCell(col, row) || (isPlatformCell(col, row) && oldBottom <= row * CELL + 0.5f))
            {
                newY = row * CELL - enemyH[id];
                enemyVY[id] = 0;
                enemyOnGround[id] = true;
                break;
            }
        }
    }
    else if (enemyVY[id] < 0)
    {
        int row = toRow(newY);
        for (int i = 0; i < 3; i++)
        {
            if (isSolidCell(toCol(pointsX[i]), row))
            {
                newY = (row + 1) * CELL;
                enemyVY[id] = 0;
                break;
            }
        }
    }
    enemyY[id] = newY;
}

// is there ground in front of the enemy's feet? (dir = 1 right, -1 left)
bool groundAhead(int id, int dir)
{
    float frontX = enemyX[id] - 4;
    if (dir > 0) frontX = enemyX[id] + enemyW[id] + 4;
    return isStandable(toCol(frontX), toRow(enemyY[id] + enemyH[id] + 2));
}

// is there ground within 4 cells below a point? (checked before jumping)
bool landingExists(float x, float feetY)
{
    for (int r = 0; r < 4; r++)
        if (isStandable(toCol(x), toRow(feetY) + r)) return true;
    return false;
}

// walk forward, turn around at edges and walls
void enemyWalk(int id, float speed, float k)
{
    int dir = enemyFacingRight[id] ? 1 : -1;
    if (enemyOnGround[id] && !groundAhead(id, dir))
    {
        enemyFacingRight[id] = !enemyFacingRight[id];
        return;
    }
    if (enemyMoveX(id, dir * speed * k))
        enemyFacingRight[id] = !enemyFacingRight[id];
}

// the behaviour of one enemy for one frame
void updateEnemy(int id, float step)
{
    float k = step * slowFactor();
    float centreX = enemyX[id] + enemyW[id] / 2;
    float centreY = enemyY[id] + enemyH[id] / 2;
    float dx = playerCentreX() - centreX;
    float dy = playerCentreY() - centreY;
    bool sameScreen = screenOf(centreX) == currentScreen;
    float now = levelTime;

    switch (enemyType[id])
    {
    case ENEMY_CRAWLER:
        // crawls along platforms and belts
        enemyGravity(id, k);
        enemyWalk(id, 1.6f, k);
        break;

    case ENEMY_JUMPER:
        // keeps bouncing towards Quinn
        if (enemyOnGround[id])
        {
            enemyVX[id] = 0;
            if (now - enemyTimer[id] > 0.9f)
            {
                if (sameScreen) enemyFacingRight[id] = dx > 0;
                int dir = enemyFacingRight[id] ? 1 : -1;
                if (!landingExists(centreX + dir * 120, enemyY[id] + enemyH[id]))
                {
                    enemyFacingRight[id] = !enemyFacingRight[id];   // do not jump into a pit
                    dir = -dir;
                }
                enemyVX[id] = dir * 3.5f;
                enemyVY[id] = -13;
                enemyOnGround[id] = false;
                enemyTimer[id] = now;
            }
        }
        if (enemyMoveX(id, enemyVX[id] * k)) enemyVX[id] = 0;
        enemyGravity(id, k);
        break;

    case ENEMY_INSECT:
        // flies over gaps and platforms on a wavy path
        if (sameScreen)
        {
            enemyFacingRight[id] = dx > 0;
            float targetY = playerY - 10;
            if (enemyBaseY[id] < targetY) enemyBaseY[id] += 0.8f * k;
            else enemyBaseY[id] -= 0.8f * k;
        }
        else
        {
            int homeScreen = screenOf(enemyHomeX[id]);
            if (centreX < homeScreen * SCREEN_W + 40) enemyFacingRight[id] = true;
            if (centreX > (homeScreen + 1) * SCREEN_W - 40) enemyFacingRight[id] = false;
        }
        enemyX[id] += (enemyFacingRight[id] ? 2.3f : -2.3f) * k;
        if (enemyBaseY[id] < 80) enemyBaseY[id] = 80;
        if (enemyBaseY[id] > SCREEN_H - 200) enemyBaseY[id] = SCREEN_H - 200;
        enemyY[id] = enemyBaseY[id] + 30 * sin(now * 4 + enemyPhase[id]);
        break;

    case ENEMY_LEOPARD:
        // sprints at Quinn and leaps when close (state 1 = leaping)
        enemyGravity(id, k);
        if (enemyState[id] == 1)
        {
            enemyMoveX(id, enemyVX[id] * k);
            if (enemyOnGround[id]) enemyState[id] = 0;
        }
        else if (sameScreen && fabs(dy) < 120)
        {
            enemyFacingRight[id] = dx > 0;
            int dir = enemyFacingRight[id] ? 1 : -1;
            if (fabs(dx) < 230 && enemyOnGround[id] && now - enemyTimer[id] > 1.5f &&
                landingExists(centreX + dir * 140, enemyY[id] + enemyH[id]))
            {
                enemyState[id] = 1;
                enemyVY[id] = -9;
                enemyVX[id] = dir * 8;
                enemyTimer[id] = now;
            }
            else if (enemyOnGround[id] && groundAhead(id, dir))
                enemyMoveX(id, dir * 5.5f * k);
        }
        else
            enemyWalk(id, 1.5f, k);
        break;

    case ENEMY_SHOOTER:
        // stands on its platform and fires low bolts across the screen
        enemyGravity(id, k);
        if (sameScreen)
        {
            enemyFacingRight[id] = dx > 0;
            if (now - enemyTimer[id] > 2.2f)
            {
                float boltX = enemyX[id] - 30;
                float boltSpeed = -7.0f;
                if (enemyFacingRight[id])
                {
                    boltX = enemyX[id] + enemyW[id];
                    boltSpeed = 7.0f;
                }
                spawnBullet(boltX, enemyY[id] + enemyH[id] - 34, boltSpeed, 0, 1, 10);
                enemyTimer[id] = now;
                enemyTimer2[id] = now;
            }
        }
        break;

    case ENEMY_TRIBAL:
        // walks with a shield and swings a bat when Quinn is close (state 1 = swinging)
        enemyGravity(id, k);
        if (enemyState[id] == 1)
        {
            if (!enemyFlag[id] && now - enemyTimer2[id] > 0.3f)
            {
                enemyFlag[id] = true;
                float hitX = enemyX[id] - 60;
                if (enemyFacingRight[id]) hitX = enemyX[id] + enemyW[id];
                if (boxesOverlap(hitX, enemyY[id], 60, enemyH[id], playerX, playerY, playerW, playerH))
                    damagePlayer(20);
            }
            if (now - enemyTimer2[id] > 0.7f) enemyState[id] = 0;
        }
        else if (sameScreen && fabs(dy) < 120)
        {
            enemyFacingRight[id] = dx > 0;
            if (fabs(dx) < 80 && now - enemyTimer2[id] > 1.2f)
            {
                enemyState[id] = 1;
                enemyTimer2[id] = now;
                enemyFlag[id] = false;
            }
            else if (fabs(dx) > 40)
                enemyWalk(id, 2.2f, k);
        }
        else
            enemyWalk(id, 1.2f, k);
        break;

    case ENEMY_FISH:
        // jumps out of the water and spits a fireball at the top of the jump
        if (enemyState[id] == 0)             // hiding under water
        {
            enemyY[id] = enemyBaseY[id] + 20;
            if (now - enemyTimer[id] > 2.0f + enemyPhase[id] / 3.0f)
            {
                enemyState[id] = 1;
                enemyX[id] = enemyHomeX[id] - enemyW[id] / 2;
                enemyY[id] = enemyBaseY[id] - enemyH[id] / 2;
                enemyVY[id] = -15;
                enemyFlag[id] = false;
                enemyFacingRight[id] = dx > 0;
            }
        }
        else                                 // in the air
        {
            enemyVY[id] += 0.45f * k;
            enemyY[id] += enemyVY[id] * k;
            if (enemyVY[id] > 0 && !enemyFlag[id])
            {
                enemyFlag[id] = true;
                if (sameScreen)
                {
                    float distance = sqrt(dx * dx + dy * dy);
                    if (distance < 1) distance = 1;
                    spawnBullet(centreX, centreY, dx / distance * 6, dy / distance * 6, 2, 15);
                }
            }
            if (enemyVY[id] > 0 && enemyY[id] > enemyBaseY[id] + 10)
            {
                enemyState[id] = 0;
                enemyTimer[id] = now;
            }
        }
        break;
    }

    // keep inside the level
    if (enemyX[id] < 0)
    {
        enemyX[id] = 0;
        enemyFacingRight[id] = true;
    }
    if (enemyX[id] > levelCols * CELL - enemyW[id])
    {
        enemyX[id] = levelCols * CELL - enemyW[id];
        enemyFacingRight[id] = false;
    }
    // fell into a pit or into the water (no points)
    bool inWater = enemyType[id] != ENEMY_FISH && enemyType[id] != ENEMY_INSECT &&
                   isWaterCell(toCol(enemyX[id] + enemyW[id] / 2), toRow(enemyY[id] + enemyH[id] - 10));
    if (enemyY[id] > SCREEN_H || inWater)
    {
        killEnemy(id, false);
        return;
    }

    // touching Quinn hurts him
    if (enemyVisible(id) && boxesOverlap(enemyX[id] + 6, enemyY[id] + 6, enemyW[id] - 12, enemyH[id] - 12,
                                         playerX, playerY, playerW, playerH))
        damagePlayer(ENEMY_CONTACT_DAMAGE[enemyType[id]]);
}

void updateEnemies(float step)
{
    updateSpawning();
    callStragglers();
    for (int i = 0; i < MAX_ENEMIES; i++)
    {
        if (enemyActive[i])
            updateEnemy(i, step);
        if (gameState != STATE_PLAYING) return;
    }
}

// ============================================================================
//  SECTION 13: POWER-UPS
// ============================================================================
void spawnPickup(int type, float x, float y, float lifeTime)
{
    for (int i = 0; i < MAX_PICKUPS; i++)
    {
        if (!pickupActive[i])
        {
            pickupActive[i] = true;
            pickupType[i] = type;
            pickupX[i] = x;
            pickupY[i] = y;
            pickupSpawnTime[i] = levelTime;
            pickupLifeTime[i] = lifeTime;
            return;
        }
    }
}

// health regeneration appears at a random free place on the current screen
void spawnHealthRegen()
{
    for (int tries = 0; tries < 60; tries++)
    {
        int col = currentScreen * SCREEN_COLS + 1 + rand() % (SCREEN_COLS - 2);
        int row = 2 + rand() % (ROWS - 3);
        if (tileAt(col, row) == '.' && tileAt(col, row - 1) == '.' && isStandable(col, row + 1))
        {
            spawnPickup(PICKUP_HEALTH, col * CELL + 8, row * CELL + 16, HEALTH_LIFETIME);
            return;
        }
    }
}

void collectPickup(int id)
{
    pickupActive[id] = false;
    playSound(SND_PICKUP);
    char text[TEXT_SIZE];

    switch (pickupType[id])
    {
    case PICKUP_AMMO:
        playerBullets += AMMO_PICKUP_BULLETS;
        playerGrenades += AMMO_PICKUP_GRENADES;
        if (playerBullets > 30) playerBullets = 30;
        if (playerGrenades > 9) playerGrenades = 9;
        textCopy(text, "AMMO ");
        textAddNumber(text, AMMO_PICKUP_BULLETS, 1);
        textAdd(text, " MORE BULLETS AND ");
        textAddNumber(text, AMMO_PICKUP_GRENADES, 1);
        textAdd(text, " GRENADE");
        showMessage(text, 2);
        break;
    case PICKUP_BOOST:
        boostUntil = levelTime + BOOST_TIME;
        showMessage("MAGNUM DAMAGE X2", 2);
        break;
    case PICKUP_HEALTH:
        playerHealth += HEALTH_RESTORE;
        if (playerHealth > MAX_HEALTH)
        {
            // HP above the maximum is saved for the next life
            playerCarryHP += playerHealth - MAX_HEALTH;
            if (playerCarryHP > 200) playerCarryHP = 200;
            playerHealth = MAX_HEALTH;
        }
        shieldUntil = levelTime + SHIELD_TIME;
        showMessage("HEALTH 100 - DAMAGE 75 PERCENT LESS", 2);
        break;
    case PICKUP_TIME:
        slowUntil = levelTime + TIME_DILATION_TIME;
        showMessage("TIME DILATION!", 2);
        break;
    case PICKUP_DJUMP:
        doubleJumpUntil = levelTime + DOUBLE_JUMP_TIME;
        playerUsedDoubleJump = false;
        showMessage("DOUBLE JUMP!", 2);
        break;
    }
}

void updatePickups()
{
    // a new health regeneration every 25 seconds
    if (levelTime - lastHealthSpawn >= HEALTH_SPAWN_INTERVAL)
    {
        lastHealthSpawn = levelTime;
        spawnHealthRegen();
    }

    for (int i = 0; i < MAX_PICKUPS; i++)
    {
        if (!pickupActive[i]) continue;
        if (pickupLifeTime[i] > 0 && levelTime - pickupSpawnTime[i] > pickupLifeTime[i])
        {
            pickupActive[i] = false;        // not collected in time
            continue;
        }
        if (boxesOverlap(playerX, playerY, playerW, playerH, pickupX[i], pickupY[i], 48, 48))
            collectPickup(i);
    }
}

// ============================================================================
//  SECTION 14: LEVEL LOGIC AND SCORING
// ============================================================================

// called when Quinn reaches the exit after defeating every enemy
void finishLevel()
{
    levelFinishTime = levelTime;
    int bonus[3] = { 1000, 1500, 2000 };       // level clear bonus from the PDF
    levelBonus = bonus[currentLevel - 1];
    score += levelBonus;

    // level 1 speed bonus: only the highest one is given
    speedBonus = 0;
    if (currentLevel == 1)
    {
        if (levelTime < 30) speedBonus = 1200;
        else if (levelTime < 45) speedBonus = 1000;
        else if (levelTime < 60) speedBonus = 500;
        score += speedBonus;
    }

    playSound(SND_PICKUP);
    stateStartTime = realTime;
    if (currentLevel == 3)
    {
        noDeathBonus = 0;
        if (!playerDiedInGame) noDeathBonus = 5000;   // all levels without dying
        score += noDeathBonus;
        gameState = STATE_VICTORY;
    }
    else
    {
        gameState = STATE_LEVEL_COMPLETE;
    }
}

// everything that happens in one frame of play (dt = seconds since last frame)
void updateGame(float dt)
{
    float step = dt * 60.0f;       // 1.0 when the game runs at 60 frames per second
    levelTime += dt;

    selectWeapons();
    updatePlayer(step);
    if (gameState != STATE_PLAYING) return;

    useWeapon();
    updateWhip();
    updateBullets(step);
    updateGrenades(step);
    updateExplosions();
    updateCrumbles();
    updateVines();

    // flip-screen camera: the screen changes when Quinn crosses its edge
    int screen = screenOf(playerCentreX());
    if (screen >= screenCount) screen = screenCount - 1;
    currentScreen = screen;

    updateEnemies(step);
    if (gameState != STATE_PLAYING) return;
    updatePickups();

    // the level exit opens when every enemy has been defeated
    if (exitX > 0 && boxesOverlap(playerX, playerY, playerW, playerH, exitX, exitY, CELL, CELL))
    {
        if (enemiesRemoved >= spawnTotal)
            finishLevel();
        else if (levelTime > messageUntil)
        {
            char text[TEXT_SIZE];
            textCopy(text, "DEFEAT ALL ENEMIES - ");
            textAddNumber(text, spawnTotal - enemiesRemoved, 1);
            textAdd(text, " LEFT");
            showMessage(text, 1.5f);
        }
    }
}

// ============================================================================
//  SECTION 15: RENDERING
// ============================================================================

// level tiles come from a different colour of sheet 1 in every level
int levelPalette()
{
    if (currentLevel == 1) return PAL_RED;
    if (currentLevel == 2) return PAL_LIGHTBLUE;
    return PAL_ORANGE;
}

// draws one cell of the level at screen position (screenX, screenY)
void drawCell(RenderWindow& window, char c, int col, int row, float screenX, float screenY)
{
    int palette = levelPalette();
    bool animFrame = ((int)(levelTime * 4)) % 2 == 0;     // water and waterfall animation

    switch (c)
    {
    case '#':
        if (currentLevel == 3) drawFrame(window, sheet1Texture[palette], TL_GOLD, screenX, screenY, TILE_SCALE, false);
        else drawFrame(window, sheet1Texture[palette], TL_GIRDER, screenX, screenY, TILE_SCALE, false);
        break;
    case '=':
        drawFrame(window, sheet1Texture[palette], TL_THIN_GIRDER, screenX, screenY, TILE_SCALE, false);
        break;
    case 'C':
        if (crumbleFallTime[row][col] < 0)                 // not fallen
        {
            float shake = 0;
            if (crumbleTouchTime[row][col] >= 0)
                shake = animFrame ? -3 : 3;
            drawFrame(window, sheet1Texture[PAL_RED], TL_CRUMBLE, screenX + shake, screenY, TILE_SCALE, false);
        }
        break;
    case 'H': drawFrame(window, extraTexture, extraRect(X_LADDER), screenX, screenY, TILE_SCALE, false); break;
    case '|': drawFrame(window, sheet1Texture[palette], TL_COLUMN, screenX, screenY, TILE_SCALE, false); break;
    case '/': drawFrame(window, sheet1Texture[palette], TL_BRACE_A, screenX, screenY, TILE_SCALE, false); break;
    case '\\': drawFrame(window, sheet1Texture[palette], TL_BRACE_B, screenX, screenY, TILE_SCALE, false); break;
    case 'Z': drawFrame(window, sheet1Texture[PAL_RED], TL_HAZARD, screenX, screenY, TILE_SCALE, false); break;
    case 'K':
        if (col % 2 == 1) drawFrame(window, extraTexture, extraRect(X_CONTAINER), screenX, screenY, TILE_SCALE, false);
        else drawFrame(window, extraTexture, extraRect(X_CONTAINER2), screenX, screenY, TILE_SCALE, false);
        break;
    case 'X': drawFrame(window, sheet1Texture[PAL_LIGHTBLUE], TL_MESH, screenX, screenY, TILE_SCALE, false); break;
    case 'R': drawFrame(window, sheet1Texture[PAL_ORANGE], TL_ROCK, screenX, screenY, TILE_SCALE, false); break;
    case 'L': drawFrame(window, extraTexture, extraRect(X_LEAVES), screenX, screenY, TILE_SCALE, false); break;
    case 'G': drawFrame(window, sheet1Texture[PAL_GREEN], TL_GRASS, screenX, screenY, TILE_SCALE, false); break;
    case 'F':
        drawFrame(window, extraTexture, extraRect(animFrame ? X_FALL_A : X_FALL_B), screenX, screenY, TILE_SCALE, false);
        break;
    case 'W':
        if (tileAt(col, row - 1) != 'W')                   // top of the water: waves
            drawFrame(window, extraTexture, extraRect(animFrame ? X_WATER_A : X_WATER_B), screenX, screenY, TILE_SCALE, false);
        else
            drawFrame(window, extraTexture, extraRect(X_WATER_DEEP), screenX, screenY, TILE_SCALE, false);
        break;
    case 'E': drawFrame(window, extraTexture, extraRect(X_EXIT), screenX, screenY, TILE_SCALE, false); break;
    default: break;
    }
}

// a vine is drawn as a chain of small pieces along its swinging line
void drawVines(RenderWindow& window)
{
    float screenLeft = currentScreen * SCREEN_W;
    for (int i = 0; i < vineCount; i++)
    {
        float length = vineCurrentLength(i);
        for (float d = 0; d < length; d += 20)
        {
            float pointX, pointY;
            vinePoint(i, d, &pointX, &pointY);
            drawFrame(window, extraTexture, extraRect(X_VINE), pointX - 16 - screenLeft, pointY - 16, 2, false);
        }
        // leaves around the anchor
        drawFrame(window, extraTexture, extraRect(X_DARKLEAVES), vineAnchorX[i] - 32 - screenLeft, vineAnchorY[i] - 40, 4, false);
    }
}

// Draws the background and every cell of the current flip-screen
// (extended version of display_level from the starter code)
void display_level(RenderWindow& window)
{
    // the background pictures are 1136 x 896, stretch them to 1152 x 896
    drawStretched(window, backgroundTexture[currentLevel - 1], IntRect(0, 0, 1136, 896), 0, 0, SCREEN_W, SCREEN_H);

    int firstCol = currentScreen * SCREEN_COLS;
    for (int i = 0; i < ROWS; i++)
    {
        for (int j = 0; j < SCREEN_COLS; j++)
        {
            int col = firstCol + j;
            char c = levelMap[i][col];
            if (c != '.')
                drawCell(window, c, col, i, j * CELL, i * CELL);
        }
    }
    drawVines(window);
}

void drawPlayer(RenderWindow& window)
{
    // blink while invulnerable
    if (levelTime - playerLastHitTime < INVULNERABLE_TIME && ((int)(levelTime * 12)) % 2 == 0)
        return;

    IntRect frame = Q_STAND;
    bool mirror = (playerFacingRight != QUINN_FACES_RIGHT);
    bool attacking = levelTime - playerAttackStart < 0.25f;
    int walkFrame = ((int)(playerAnimTime * (playerRunning ? 10 : 7))) % 2;

    // choose the animation frame
    if (playerVine >= 0)
        frame = Q_ATTACK;                                   // hanging with the arm up
    else if (playerClimbing)
    {
        frame = Q_ATTACK;
        mirror = ((int)(playerAnimTime * 6)) % 2 == 0;      // flip left/right while climbing
    }
    else if (attacking && playerCrouching)
        frame = Q_CROUCH[1];
    else if (attacking && playerAttackWeapon == WEAPON_WHIP)
        frame = Q_ATTACK;
    else if (attacking && playerAttackWeapon == WEAPON_MAGNUM)
        frame = Q_SHOOT;
    else if (attacking && playerAttackWeapon == WEAPON_GRENADE)
        frame = Q_THROW;
    else if (!playerOnGround)
        frame = Q_JUMP;
    else if (playerCrouching)
    {
        if (playerVX != 0) frame = Q_CROUCH[walkFrame];
        else frame = Q_CROUCH[0];
    }
    else if (playerVX != 0)
        frame = Q_WALK[walkFrame];

    // the picture's bottom-centre stands on the hit box's bottom-centre
    float screenLeft = currentScreen * SCREEN_W;
    float drawX = playerX + playerW / 2.0f - frame.width * PIXEL_SCALE / 2.0f - screenLeft;
    float drawY = playerY + playerH - frame.height * PIXEL_SCALE;
    if (playerVine >= 0)
        drawY = playerY - 4;                                // hanging: hands at the top
    drawFrame(window, sheet2Texture[PAL_ORANGE], frame, drawX, drawY, PIXEL_SCALE, mirror);
}

void drawEnemy(RenderWindow& window, int id)
{
    if (!enemyVisible(id)) return;
    if (levelTime - enemyHitTime[id] < 0.2f && ((int)(levelTime * 20)) % 2 == 0) return;   // hit flash

    float screenLeft = currentScreen * SCREEN_W;
    int anim = ((int)(levelTime * 6 + enemyPhase[id])) % 2;
    int sheet = 2;                       // which sheet: 2 or 3
    int palette = PAL_ORANGE;
    IntRect frame = E_CRAWLER[0];

    switch (enemyType[id])
    {
    case ENEMY_CRAWLER: palette = PAL_LIGHTBLUE; frame = E_CRAWLER[anim]; break;
    case ENEMY_JUMPER:
        sheet = 3; palette = PAL_PURPLE;
        if (enemyOnGround[id]) frame = E_JUMPER[1 + anim];
        else frame = E_JUMPER[0];
        break;
    case ENEMY_INSECT: sheet = 3; palette = PAL_PURPLE; frame = E_INSECT[anim]; break;
    case ENEMY_LEOPARD:
        palette = PAL_ORANGE;
        if (enemyState[id] == 1 || !enemyOnGround[id]) frame = E_LEOPARD_LEAP;
        else frame = E_LEOPARD_RUN[anim];
        break;
    case ENEMY_SHOOTER: palette = PAL_GREEN; frame = E_SHOOTER; break;
    case ENEMY_TRIBAL:
        palette = PAL_RED;
        if (enemyState[id] == 1) frame = E_TRIBAL[1];
        else frame = E_TRIBAL[anim];
        break;
    case ENEMY_FISH: sheet = 3; palette = PAL_LIGHTBLUE; frame = E_FISH; break;
    }

    float drawX = enemyX[id] + enemyW[id] / 2 - frame.width * PIXEL_SCALE / 2.0f - screenLeft;
    float drawY = enemyY[id] + enemyH[id] - frame.height * PIXEL_SCALE;
    if (enemyType[id] == ENEMY_INSECT || enemyType[id] == ENEMY_FISH)
        drawY = enemyY[id] + enemyH[id] / 2 - frame.height * PIXEL_SCALE / 2.0f;
    // the enemy pictures look to the left, so mirror them when facing right
    if (sheet == 2)
        drawFrame(window, sheet2Texture[palette], frame, drawX, drawY, PIXEL_SCALE, enemyFacingRight[id]);
    else
        drawFrame(window, sheet3Texture[palette], frame, drawX, drawY, PIXEL_SCALE, enemyFacingRight[id]);

    // tribal warrior bat swing
    if (enemyType[id] == ENEMY_TRIBAL && enemyState[id] == 1)
    {
        float batX = enemyX[id] - 48;
        if (enemyFacingRight[id]) batX = enemyX[id] + enemyW[id];
        drawFrame(window, sheet2Texture[PAL_RED], FX_WHIP, batX - screenLeft, enemyY[id] + 20, PIXEL_SCALE, !enemyFacingRight[id]);
    }
}

void drawEnemies(RenderWindow& window)
{
    float screenLeft = currentScreen * SCREEN_W;
    for (int i = 0; i < MAX_ENEMIES; i++)
    {
        if (!enemyActive[i]) continue;
        if (enemyX[i] + enemyW[i] < screenLeft || enemyX[i] > screenLeft + SCREEN_W) continue;   // other screen
        drawEnemy(window, i);
    }
}

void drawWeapons(RenderWindow& window)
{
    float screenLeft = currentScreen * SCREEN_W;

    // laser whip: a chain of whip pieces stretching out from the hand
    if (whipActive())
    {
        float x, y, w, h;
        whipBox(&x, &y, &w, &h);
        for (float d = 0; d < w; d += 40)
        {
            float pieceX = x + w - d - 48;
            if (playerFacingRight) pieceX = x + d;
            drawFrame(window, sheet2Texture[PAL_LIGHTBLUE], FX_WHIP, pieceX - screenLeft, y + 4 - (d / w) * 8, PIXEL_SCALE, !playerFacingRight);
        }
    }

    for (int i = 0; i < MAX_BULLETS; i++)
    {
        if (!bulletActive[i]) continue;
        if (bulletOwner[i] == 0)
            drawFrame(window, sheet2Texture[PAL_ORANGE], FX_BULLET, bulletX[i] - screenLeft, bulletY[i], PIXEL_SCALE, bulletVX[i] < 0);
        else if (bulletOwner[i] == 1)
            drawFrame(window, sheet2Texture[PAL_GREEN], FX_BULLET, bulletX[i] - screenLeft, bulletY[i], 2, bulletVX[i] < 0);
        else
            drawFrame(window, sheet3Texture[PAL_RED], FX_FIREBALL, bulletX[i] - screenLeft, bulletY[i], 2, bulletVX[i] > 0);
    }

    for (int i = 0; i < MAX_GRENADES; i++)
        if (grenadeActive[i])
            drawFrame(window, sheet2Texture[PAL_ORANGE], FX_GRENADE, grenadeX[i] - 12 - screenLeft, grenadeY[i] - 12, PIXEL_SCALE, false);

    for (int i = 0; i < MAX_EXPLOSIONS; i++)
    {
        if (!explosionActive[i]) continue;
        float t = (levelTime - explosionStartTime[i]) / EXPLOSION_TIME;
        if (explosionBig[i])
        {
            // grenade blast: five flames growing outwards
            float size = 3 + 5 * t;
            for (int j = 0; j < 5; j++)
            {
                float offsetX = 0, offsetY = 0;
                if (j == 1) offsetX = -60 * t;
                if (j == 2) offsetX = 60 * t;
                if (j == 3) offsetY = -60 * t;
                if (j == 4) offsetY = 40 * t;
                drawFrame(window, sheet2Texture[PAL_ORANGE], FX_EXPLOSION, explosionX[i] + offsetX - 8 * size - screenLeft,
                          explosionY[i] + offsetY - 8 * size, size, j % 2 == 1);
            }
        }
        else
        {
            int f = 0;
            if (t >= 0.5f) f = 1;
            drawFrame(window, sheet2Texture[PAL_ORANGE], FX_PUFF[f], explosionX[i] - 24 - screenLeft, explosionY[i] - 24, PIXEL_SCALE, false);
        }
    }
}

void drawPickups(RenderWindow& window)
{
    float screenLeft = currentScreen * SCREEN_W;
    for (int i = 0; i < MAX_PICKUPS; i++)
    {
        if (!pickupActive[i]) continue;
        if (pickupX[i] < screenLeft - 64 || pickupX[i] > screenLeft + SCREEN_W) continue;
        // blink during the last 2 seconds
        if (pickupLifeTime[i] > 0 && pickupLifeTime[i] - (levelTime - pickupSpawnTime[i]) < 2 && ((int)(levelTime * 8)) % 2 == 0)
            continue;
        float bob = 4 * sin(levelTime * 4 + i);     // gentle up and down movement
        float x = pickupX[i] - screenLeft;
        float y = pickupY[i] + bob;
        switch (pickupType[i])
        {
        case PICKUP_AMMO:   drawFrame(window, sheet2Texture[PAL_GREEN], IT_AMMO, x - 8, y + 4, 2.5f, false); break;
        case PICKUP_HEALTH: drawFrame(window, sheet2Texture[PAL_ORANGE], IT_HEALTH, x, y, PIXEL_SCALE, false); break;
        case PICKUP_TIME:   drawFrame(window, extraTexture, extraRect(X_CLOCK), x, y, PIXEL_SCALE, false); break;
        case PICKUP_DJUMP:  drawFrame(window, extraTexture, extraRect(X_ARROW), x, y, PIXEL_SCALE, false); break;
        case PICKUP_BOOST:  drawFrame(window, extraTexture, extraRect(X_BOOST), x, y, PIXEL_SCALE, false); break;
        }
    }
}

float secondsLeft(float untilTime)
{
    float seconds = untilTime - levelTime;
    if (seconds < 0) seconds = 0;
    return seconds;
}

// heads-up display on the top row of the screen
void drawHUD(RenderWindow& window)
{
    char text[TEXT_SIZE];
    drawBox(window, X_BLACK, 0, 0, SCREEN_W, CELL);

    // line 1: score, level, lives, time, enemies left
    textCopy(text, "SCORE ");
    textAddNumber(text, score, 6);
    textAdd(text, "  LEVEL ");
    textAddNumber(text, currentLevel, 1);
    textAdd(text, "  LIVES ");
    textAddNumber(text, playerLives, 1);
    textAdd(text, "  TIME ");
    textAddNumber(text, (int)levelTime, 3);
    textAdd(text, "  ENEMIES LEFT ");
    textAddNumber(text, spawnTotal - enemiesRemoved, 1);
    drawText(window, text, 8, 4, 2);

    // line 2: health bar, extra HP, weapon and ammo
    drawText(window, "HP", 8, 24, 2);
    drawBox(window, X_GREY, 48, 24, 204, 16);
    int shownHealth = playerHealth;
    if (shownHealth > MAX_HEALTH) shownHealth = MAX_HEALTH;
    if (shownHealth < 0) shownHealth = 0;
    drawBox(window, X_RED, 50, 26, 200.0f * shownHealth / MAX_HEALTH, 12);
    textCopy(text, "");
    textAddNumber(text, playerHealth, 3);
    if (playerCarryHP > 0)
    {
        textAdd(text, " EXTRA ");
        textAddNumber(text, playerCarryHP, 1);
    }
    drawText(window, text, 262, 24, 2);

    textCopy(text, "WEAPON ");
    textAdd(text, WEAPON_NAME[playerWeapon]);
    drawText(window, text, 420, 24, 2);
    drawFrame(window, sheet2Texture[PAL_ORANGE], FX_BULLET, 760, 24, 2, false);
    textCopy(text, "");
    textAddNumber(text, playerBullets, 2);
    drawText(window, text, 800, 24, 2);
    drawFrame(window, sheet2Texture[PAL_ORANGE], FX_GRENADE, 860, 24, 2, false);
    textCopy(text, "");
    textAddNumber(text, playerGrenades, 2);
    drawText(window, text, 884, 24, 2);
    // a yellow line under the selected weapon
    if (playerWeapon == WEAPON_MAGNUM) drawBox(window, X_YELLOW, 760, 42, 72, 3);
    if (playerWeapon == WEAPON_GRENADE) drawBox(window, X_YELLOW, 860, 42, 56, 3);
    if (playerWeapon == WEAPON_WHIP) drawBox(window, X_YELLOW, 532, 42, 160, 3);

    // line 3: active power-ups with the seconds left
    float x = 8;
    if (levelTime < shieldUntil)
    {
        drawFrame(window, sheet2Texture[PAL_ORANGE], IT_HEALTH, x, 44, 1, false);
        textCopy(text, "SHIELD ");
        textAddNumber(text, (int)secondsLeft(shieldUntil) + 1, 1);
        drawText(window, text, x + 20, 46, 2);
        x += 180;
    }
    if (levelTime < slowUntil)
    {
        drawFrame(window, extraTexture, extraRect(X_CLOCK), x, 44, 1, false);
        textCopy(text, "SLOW ");
        textAddNumber(text, (int)secondsLeft(slowUntil) + 1, 1);
        drawText(window, text, x + 20, 46, 2);
        x += 150;
    }
    if (levelTime < doubleJumpUntil)
    {
        drawFrame(window, extraTexture, extraRect(X_ARROW), x, 44, 1, false);
        textCopy(text, "DOUBLE JUMP ");
        textAddNumber(text, (int)secondsLeft(doubleJumpUntil) + 1, 1);
        drawText(window, text, x + 20, 46, 2);
        x += 250;
    }
    if (levelTime < boostUntil)
    {
        drawFrame(window, extraTexture, extraRect(X_BOOST), x, 44, 1, false);
        textCopy(text, "DAMAGE X2 ");
        textAddNumber(text, (int)secondsLeft(boostUntil) + 1, 1);
        drawText(window, text, x + 20, 46, 2);
        x += 220;
    }
    textCopy(text, "SCREEN ");
    textAddNumber(text, currentScreen + 1, 1);
    textAdd(text, "/");
    textAddNumber(text, screenCount, 1);
    drawText(window, text, 984, 46, 2);

    // message in the middle of the screen
    if (levelTime < messageUntil)
        drawTextCentered(window, messageText, SCREEN_W / 2.0f, 110, 3);
}

void drawTitleBackground(RenderWindow& window)
{
    drawStretched(window, backgroundTexture[0], IntRect(0, 0, 1136, 896), 0, 0, SCREEN_W, SCREEN_H);
    // a row of starter blocks along the bottom
    for (int i = 0; i < SCREEN_COLS; i++)
        drawFrame(window, blockTexture, IntRect(0, 0, 64, 64), i * CELL, SCREEN_H - CELL, 1, false);
}

void drawMenu(RenderWindow& window)
{
    drawTitleBackground(window);
    drawTextCentered(window, "VICE", SCREEN_W / 2.0f, 90, 14);
    drawTextCentered(window, " PROJECT DOOM ", SCREEN_W / 2.0f, 220, 5);
    drawTextCentered(window, " CS-1002 PROGRAMMING FUNDAMENTALS ", SCREEN_W / 2.0f, 280, 2);

    // Quinn Hart and a blue jumper next to the menu
    drawFrame(window, sheet2Texture[PAL_ORANGE], Q_STAND, 170, SCREEN_H - CELL - 32 * 6, 6, false);
    drawFrame(window, sheet3Texture[PAL_PURPLE], E_JUMPER[0], 880, SCREEN_H - CELL - 32 * 6, 6, true);

    const char* options[3] = { "START GAME", "INSTRUCTIONS", "EXIT" };
    char text[TEXT_SIZE];
    for (int i = 0; i < 3; i++)
    {
        if (menuChoice == i) textCopy(text, "> ");
        else textCopy(text, "  ");
        textAdd(text, options[i]);
        if (menuChoice == i) textAdd(text, " <");
        else textAdd(text, "  ");
        drawTextCentered(window, text, SCREEN_W / 2.0f, 420 + i * 70, 4);
    }
    drawTextCentered(window, " UP/DOWN TO CHOOSE - ENTER TO SELECT ", SCREEN_W / 2.0f, 660, 2);
    drawTextCentered(window, " DEMO: PRESS 2 OR 3 TO START AT LEVEL 2 OR 3 ", SCREEN_W / 2.0f, 690, 2);
}

void drawStory(RenderWindow& window)
{
    drawBox(window, X_BLACK, 0, 0, SCREEN_W, SCREEN_H);
    drawTextCentered(window, "THE YEAR IS 2139", SCREEN_W / 2.0f, 60, 4);
    const char* lines[12] = {
        "THE CITY HAS ITS DARK SIDE. INSANE CRIMINALS",
        "AND MUTANTS ARE EVERYWHERE, AND THE POLICE",
        "BELIEVE A NEW AND LETHAL SUBSTANCE IS TO BLAME -",
        "A DRUG CALLED GEL.",
        "",
        "DETECTIVE QUINN HART OF THE VICE SQUAD HAS BEEN",
        "ON THE PROWL FOR WEEKS WITHOUT A SINGLE LEAD.",
        "",
        "FROM THE TOP OF THE COMPANY TOWER, THE BEDA",
        "PRESIDENT WATCHES THE STORM. HIS PLANS ARE",
        "ALMOST COMPLETE...",
        "" };
    for (int i = 0; i < 12; i++)
        drawText(window, lines[i], 40, 160 + i * 36, 2.5f);
    drawFrame(window, sheet2Texture[PAL_ORANGE], Q_SHOOT, 900, 560, 6, false);
    drawTextCentered(window, "PRESS ENTER TO BEGIN", SCREEN_W / 2.0f, 800, 3);
}

void drawInstructions(RenderWindow& window)
{
    drawBox(window, X_BLACK, 0, 0, SCREEN_W, SCREEN_H);
    drawTextCentered(window, "INSTRUCTIONS", SCREEN_W / 2.0f, 30, 4);
    const char* lines[20] = {
        "A D / LEFT RIGHT   MOVE        SHIFT   RUN",
        "SPACE              JUMP - AGAIN IN AIR = DOUBLE JUMP",
        "S / DOWN           DUCK - MOVE WHILE DUCKING TO CRAWL",
        "W S / UP DOWN      CLIMB LADDERS AND VINES",
        "F / J / CTRL       ATTACK WITH THE SELECTED WEAPON",
        "1 2 3 / Q / TAB    LASER WHIP - .44 MAGNUM - GRENADES",
        "SPACE ON A VINE    JUMP OFF THE VINE",
        "P                  PAUSE        ESC  BACK TO MENU",
        "",
        "LASER WHIP - UNLIMITED, SHORT RANGE, CUTS VINES",
        "MAGNUM - 10 BULLETS PER LEVEL, 10 DAMAGE",
        "GRENADES - 3 PER LEVEL, 40 DAMAGE IN A RADIUS",
        "",
        "DEFEAT EVERY ENEMY, THEN REACH THE EXIT SIGN.",
        "",
        "POWER-UPS - AMMO BOX DROPPED BY SPIKED CRAWLERS",
        "  MEAT = 100 HP AND 75 PERCENT LESS DAMAGE FOR 4 SEC",
        "  CLOCK = ENEMIES AND SHOTS AT HALF SPEED FOR 7 SEC",
        "  ARROW = DOUBLE JUMP     RED BOLT = MAGNUM X2",
        "" };
    for (int i = 0; i < 20; i++)
        drawText(window, lines[i], 40, 110 + i * 34, 2.5f);
    drawTextCentered(window, "PRESS ENTER TO RETURN", SCREEN_W / 2.0f, 830, 3);
}

void drawLevelComplete(RenderWindow& window)
{
    char text[TEXT_SIZE];
    drawBox(window, X_BLACK, 0, 0, SCREEN_W, SCREEN_H);
    textCopy(text, "LEVEL ");
    textAddNumber(text, currentLevel, 1);
    textAdd(text, " COMPLETE");
    drawTextCentered(window, text, SCREEN_W / 2.0f, 140, 5);
    drawTextCentered(window, LEVEL_NAME[currentLevel - 1], SCREEN_W / 2.0f, 230, 3);

    textCopy(text, "TIME        ");
    textAddNumber(text, (int)levelFinishTime, 3);
    textAdd(text, " SEC");
    drawTextCentered(window, text, SCREEN_W / 2.0f, 340, 3);

    textCopy(text, "LEVEL BONUS ");
    textAddNumber(text, levelBonus, 5);
    drawTextCentered(window, text, SCREEN_W / 2.0f, 400, 3);

    if (currentLevel == 1)
    {
        textCopy(text, "SPEED BONUS ");
        textAddNumber(text, speedBonus, 5);
        drawTextCentered(window, text, SCREEN_W / 2.0f, 460, 3);
    }
    textCopy(text, "SCORE       ");
    textAddNumber(text, score, 6);
    drawTextCentered(window, text, SCREEN_W / 2.0f, 540, 3);
    drawFrame(window, sheet2Texture[PAL_ORANGE], Q_ATTACK, 520, 600, 4, false);
    drawTextCentered(window, "PRESS ENTER TO CONTINUE", SCREEN_W / 2.0f, 800, 3);
}

void drawGameOver(RenderWindow& window)
{
    char text[TEXT_SIZE];
    drawBox(window, X_BLACK, 0, 0, SCREEN_W, SCREEN_H);
    drawTextCentered(window, "GAME OVER", SCREEN_W / 2.0f, 300, 8);
    textCopy(text, "SCORE ");
    textAddNumber(text, score, 6);
    drawTextCentered(window, text, SCREEN_W / 2.0f, 460, 4);
    drawTextCentered(window, "PRESS ENTER FOR THE MENU", SCREEN_W / 2.0f, 700, 3);
}

void drawVictory(RenderWindow& window)
{
    char text[TEXT_SIZE];
    drawTitleBackground(window);
    drawTextCentered(window, "MISSION COMPLETE", SCREEN_W / 2.0f, 100, 6);
    drawTextCentered(window, " QUINN HART CLEARED ALL THREE AREAS ", SCREEN_W / 2.0f, 200, 3);
    textCopy(text, " LEVEL 3 BONUS ");
    textAddNumber(text, levelBonus, 5);
    textAdd(text, " ");
    drawTextCentered(window, text, SCREEN_W / 2.0f, 300, 3);
    textCopy(text, " NO DEATH BONUS ");
    textAddNumber(text, noDeathBonus, 5);
    textAdd(text, " ");
    drawTextCentered(window, text, SCREEN_W / 2.0f, 350, 3);
    textCopy(text, " FINAL SCORE ");
    textAddNumber(text, score, 6);
    textAdd(text, " ");
    drawTextCentered(window, text, SCREEN_W / 2.0f, 430, 4);
    drawTextCentered(window, " THE TRUTH ABOUT GEL LEADS TO BEDA... ", SCREEN_W / 2.0f, 520, 2.5f);
    drawFrame(window, sheet2Texture[PAL_ORANGE], Q_STAND, 520, SCREEN_H - CELL - 32 * 6, 6, false);
    drawTextCentered(window, " PRESS ENTER FOR THE MENU ", SCREEN_W / 2.0f, 600, 3);
}

void drawPaused(RenderWindow& window)
{
    drawBox(window, X_BLACK, 300, 360, SCREEN_W - 600, 170);
    drawTextCentered(window, "PAUSED", SCREEN_W / 2.0f, 390, 5);
    drawTextCentered(window, "P TO CONTINUE  ESC FOR MENU", SCREEN_W / 2.0f, 470, 2);
}

// draws the level, the objects and the HUD (back to front)
void drawGame(RenderWindow& window)
{
    display_level(window);
    drawPickups(window);
    drawEnemies(window);
    drawPlayer(window);
    drawWeapons(window);
    drawHUD(window);
}

// ============================================================================
//  SECTION 16: MAIN
// ============================================================================
int main()
{
    srand((unsigned)time(0));

    RenderWindow window(VideoMode(screen_x, screen_y), "VICE: Project Doom");
    loadAllTextures();

    loadAllSounds();

    // Music initialisation (as in the starter code)
    Music lvlMusic;
    // NOT IN ALLOWED LIST: openFromFile (SFML 2.6 has no Music::loadFromFile) and play
    if (lvlMusic.openFromFile("Data/mus.ogg"))
    {
        lvlMusic.setVolume(20);
        lvlMusic.setLoop(true);
        lvlMusic.play();
    }
    else
        cout << "WARNING: could not load Data/mus.ogg (the game continues without music)" << endl;

    // ---------------- start values -----------------------------------------
    for (int i = 0; i < KEY_COUNT; i++)
    {
        keyDown[i] = false;
        keyWasDown[i] = false;
    }
    textCopy(messageText, "");
    gameState = STATE_MENU;
    menuChoice = 0;

    readKeys();
    for (int i = 0; i < KEY_COUNT; i++)
        keyWasDown[i] = keyDown[i];

    Clock frameClock;
    bool gameRunning = true;         // replaces window.isOpen()
    Event ev;

    // ======================== main loop ===================================
    while (gameRunning)
    {
        // NOT IN ALLOWED LIST: pollEvent (needed to read Event::type)
        while (window.pollEvent(ev))
        {
            if (ev.type == Event::Closed)
                gameRunning = false;
        }

        // wait until 1/60 of a second has passed (about 60 frames per second).
        // NOT IN ALLOWED LIST: asSeconds (the only way to read a Clock's time)
        while (frameClock.getElapsedTime().asSeconds() < 1.0f / 60.0f)
        {
        }
        float dt = frameClock.restart().asSeconds();
        if (dt > 0.05f) dt = 0.05f;          // avoid a big jump after a delay
        realTime += dt;

        readKeys();

        // ---------------- game states --------------------------------------
        switch (gameState)
        {
        case STATE_MENU:
            if (keyPressedNow(KEY_UP)) menuChoice = (menuChoice + 2) % 3;
            if (keyPressedNow(KEY_DOWN)) menuChoice = (menuChoice + 1) % 3;
            if (keyPressedNow(KEY_ENTER))
            {
                if (menuChoice == 0) gameState = STATE_STORY;
                else if (menuChoice == 1) gameState = STATE_INSTRUCTIONS;
                else gameRunning = false;
            }
            if (keyPressedNow(KEY_ESCAPE))          // escape on the menu closes the game
                gameRunning = false;
            // DEMO SHORTCUT: press 2 or 3 on the menu to start at level 2 or 3
            if (keyPressedNow(KEY_WEAPON2)) { startNewGame(); startLevel(2); }
            if (keyPressedNow(KEY_WEAPON3)) { startNewGame(); startLevel(3); }
            break;

        case STATE_STORY:
            if (keyPressedNow(KEY_ENTER)) startNewGame();
            if (keyPressedNow(KEY_ESCAPE)) gameState = STATE_MENU;
            break;

        case STATE_INSTRUCTIONS:
            if (keyPressedNow(KEY_ENTER) || keyPressedNow(KEY_ESCAPE)) gameState = STATE_MENU;
            break;

        case STATE_PLAYING:
            if (keyPressedNow(KEY_PAUSE)) gameState = STATE_PAUSED;
            else if (keyPressedNow(KEY_ESCAPE)) gameState = STATE_MENU;
            else updateGame(dt);
            break;

        case STATE_PAUSED:
            if (keyPressedNow(KEY_PAUSE)) gameState = STATE_PLAYING;
            if (keyPressedNow(KEY_ESCAPE)) gameState = STATE_MENU;
            break;

        case STATE_LEVEL_COMPLETE:
            if (keyPressedNow(KEY_ENTER)) startLevel(currentLevel + 1);
            break;

        case STATE_GAME_OVER:
        case STATE_VICTORY:
            if (keyPressedNow(KEY_ENTER) && realTime - stateStartTime > 1.0f) gameState = STATE_MENU;
            break;
        }

        // remember the keys for the next frame
        for (int i = 0; i < KEY_COUNT; i++)
            keyWasDown[i] = keyDown[i];

        // ---------------- drawing ---------------------------------------
        window.clear();
        switch (gameState)
        {
        case STATE_MENU: drawMenu(window); break;
        case STATE_STORY: drawStory(window); break;
        case STATE_INSTRUCTIONS: drawInstructions(window); break;
        case STATE_PLAYING: drawGame(window); break;
        case STATE_PAUSED: drawGame(window); drawPaused(window); break;
        case STATE_LEVEL_COMPLETE: drawLevelComplete(window); break;
        case STATE_GAME_OVER: drawGameOver(window); break;
        case STATE_VICTORY: drawVictory(window); break;
        }
        window.display();
    }

    window.close();
    return 0;
}
