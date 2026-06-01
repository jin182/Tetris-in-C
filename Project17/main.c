#include "raylib.h"
#include <stdlib.h>
#include <time.h>

// --- 상수 정의 (Configuration) - #define으로 변경하여 C2099 에러 수정 ---
#define SCREEN_WIDTH 400
#define SCREEN_HEIGHT 650
#define GRID_ROWS 20
#define GRID_COLS 10

const int CELL_SIZE = 30;
const int GRID_OFFSET_X = 50;
const int GRID_OFFSET_Y = 30;

const float MOVE_TIME_INITIAL = 0.5f; // 블록이 자동으로 떨어지는 초기 시간 (초)

// --- 테트로미노(블록) 모양 정의 ---
const char TETROMINO_SHAPES[7][4][4] = {
    // I 블록
    { {0,0,0,0}, {1,1,1,1}, {0,0,0,0}, {0,0,0,0} },
    // O 블록
    { {0,0,0,0}, {0,1,1,0}, {0,1,1,0}, {0,0,0,0} },
    // T 블록
    { {0,1,0,0}, {1,1,1,0}, {0,0,0,0}, {0,0,0,0} },
    // S 블록
    { {0,1,1,0}, {1,1,0,0}, {0,0,0,0}, {0,0,0,0} },
    // Z 블록
    { {1,1,0,0}, {0,1,1,0}, {0,0,0,0}, {0,0,0,0} },
    // J 블록
    { {1,0,0,0}, {1,1,1,0}, {0,0,0,0}, {0,0,0,0} },
    // L 블록
    { {0,0,1,0}, {1,1,1,0}, {0,0,0,0}, {0,0,0,0} }
};

// 전역 Color 구조체 배열 초기화가 가능하도록 수정
const Color TETROMINO_COLORS[7] = {
    { 102, 191, 255, 255 }, // SKYBLUE
    { 253, 249, 0, 255 },   // YELLOW
    { 200, 122, 255, 255 }, // PURPLE
    { 0, 228, 48, 255 },    // LIME
    { 230, 41, 55, 255 },   // RED
    { 0, 121, 241, 255 },   // BLUE
    { 255, 161, 0, 255 }    // ORANGE
};

// --- 데이터 구조체 (Data Structures) ---
typedef struct Piece {
    int type;
    int x;
    int y;
    char shape[4][4];
    Color color;
} Piece;

typedef struct GameState {
    Color grid[GRID_ROWS][GRID_COLS];
    Piece currentPiece;

    int score;
    int linesCleared;
    bool gameOver;

    float dropTimer;
    float moveSpeed;
} GameState;

// --- 함수 선언 (Function Prototypes) ---
void InitGame(GameState* game);
void UpdateGame(GameState* game, float deltaTime);
void DrawGame(const GameState* game);

void SpawnNewPiece(GameState* game);
bool CheckCollision(const GameState* game, const Piece* piece, int moveX, int moveY);
void RotatePiece(Piece* piece);
void LockPiece(GameState* game);
void CheckLines(GameState* game);

// --- 메인 함수 ---
int main(void) {
    srand((unsigned int)time(NULL));

    InitWindow(SCREEN_WIDTH, SCREEN_HEIGHT, "Raylib - Tetris (Fixed)");
    SetTargetFPS(60);

    GameState game;
    InitGame(&game);

    while (!WindowShouldClose()) {
        float deltaTime = GetFrameTime();
        UpdateGame(&game, deltaTime);
        DrawGame(&game);
    }

    CloseWindow();
    return 0;
}

// --- 함수 구현 (Function Implementations) ---

void InitGame(GameState* game) {
    game->score = 0;
    game->linesCleared = 0;
    game->gameOver = false;
    game->dropTimer = 0.0f;
    game->moveSpeed = MOVE_TIME_INITIAL;

    for (int r = 0; r < GRID_ROWS; r++) {
        for (int c = 0; c < GRID_COLS; c++) {
            game->grid[r][c] = BLANK;
        }
    }

    SpawnNewPiece(game);
}

void SpawnNewPiece(GameState* game) {
    int type = rand() % 7;
    game->currentPiece.type = type;
    game->currentPiece.color = TETROMINO_COLORS[type];

    game->currentPiece.x = GRID_COLS / 2 - 2;
    game->currentPiece.y = -1;

    for (int r = 0; r < 4; r++) {
        for (int c = 0; c < 4; c++) {
            game->currentPiece.shape[r][c] = TETROMINO_SHAPES[type][r][c];
        }
    }

    if (CheckCollision(game, &game->currentPiece, 0, 0)) {
        game->gameOver = true;
    }
}

bool CheckCollision(const GameState* game, const Piece* piece, int moveX, int moveY) {
    int targetX = piece->x + moveX;
    int targetY = piece->y + moveY;

    for (int r = 0; r < 4; r++) {
        for (int c = 0; c < 4; c++) {
            if (piece->shape[r][c] == 0) continue;

            int gridX = targetX + c;
            int gridY = targetY + r;

            if (gridX < 0 || gridX >= GRID_COLS || gridY >= GRID_ROWS) {
                return true;
            }

            if (gridY >= 0) {
                if (game->grid[gridY][gridX].a != 0) {
                    return true;
                }
            }
        }
    }
    return false;
}

void RotatePiece(Piece* piece) {
    if (piece->type == 1) return; // O 블록 회전 제외

    char temp[4][4];
    for (int r = 0; r < 4; r++) {
        for (int c = 0; c < 4; c++) {
            temp[c][3 - r] = piece->shape[r][c];
        }
    }

    for (int r = 0; r < 4; r++) {
        for (int c = 0; c < 4; c++) {
            piece->shape[r][c] = temp[r][c];
        }
    }
}

void LockPiece(GameState* game) {
    Piece* p = &game->currentPiece;
    for (int r = 0; r < 4; r++) {
        for (int c = 0; c < 4; c++) {
            if (p->shape[r][c] != 0) {
                int gridX = p->x + c;
                int gridY = p->y + r;
                if (gridY >= 0) {
                    game->grid[gridY][gridX] = p->color;
                }
            }
        }
    }
    CheckLines(game);
    SpawnNewPiece(game);
}

void CheckLines(GameState* game) {
    int linesThisTurn = 0;

    for (int r = GRID_ROWS - 1; r >= 0; r--) {
        bool isLineFull = true;
        for (int c = 0; c < GRID_COLS; c++) {
            if (game->grid[r][c].a == 0) {
                isLineFull = false;
                break;
            }
        }

        if (isLineFull) {
            linesThisTurn++;
            for (int downRow = r; downRow > 0; downRow--) {
                for (int c = 0; c < GRID_COLS; c++) {
                    game->grid[downRow][c] = game->grid[downRow - 1][c];
                }
            }
            for (int c = 0; c < GRID_COLS; c++) {
                game->grid[0][c] = BLANK;
            }
            r++;
        }
    }

    if (linesThisTurn > 0) {
        game->linesCleared += linesThisTurn;
        game->score += linesThisTurn * 100 * linesThisTurn;

        game->moveSpeed = MOVE_TIME_INITIAL - (game->linesCleared * 0.01f);
        if (game->moveSpeed < 0.1f) game->moveSpeed = 0.1f;
    }
}

void UpdateGame(GameState* game, float deltaTime) {
    if (game->gameOver) {
        if (IsKeyPressed(KEY_R)) InitGame(game);
        return;
    }

    if (IsKeyPressed(KEY_LEFT) || IsKeyPressed(KEY_A)) {
        if (!CheckCollision(game, &game->currentPiece, -1, 0)) game->currentPiece.x--;
    }
    if (IsKeyPressed(KEY_RIGHT) || IsKeyPressed(KEY_D)) {
        if (!CheckCollision(game, &game->currentPiece, 1, 0)) game->currentPiece.x++;
    }
    if (IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_W)) {
        Piece nextRotation = game->currentPiece;
        RotatePiece(&nextRotation);
        if (!CheckCollision(game, &nextRotation, 0, 0)) {
            game->currentPiece = nextRotation;
        }
    }

    float currentDropSpeed = (IsKeyDown(KEY_DOWN) || IsKeyDown(KEY_S)) ? 0.05f : game->moveSpeed;

    game->dropTimer += deltaTime;
    if (game->dropTimer >= currentDropSpeed) {
        game->dropTimer = 0.0f;
        if (!CheckCollision(game, &game->currentPiece, 0, 1)) {
            game->currentPiece.y++;
        }
        else {
            LockPiece(game);
        }
    }
}

void DrawGame(const GameState* game) {
    BeginDrawing();
    ClearBackground(DARKGRAY);

    // 1. 보드 테두리 및 배경
    DrawRectangle(GRID_OFFSET_X, GRID_OFFSET_Y, GRID_COLS * CELL_SIZE, GRID_ROWS * CELL_SIZE, BLACK);
    DrawRectangleLines(GRID_OFFSET_X - 2, GRID_OFFSET_Y - 2, GRID_COLS * CELL_SIZE + 4, GRID_ROWS * CELL_SIZE + 4, GRAY);

    // 2. 보드판 고정된 블록 그리기
    for (int r = 0; r < GRID_ROWS; r++) {
        for (int c = 0; c < GRID_COLS; c++) {
            if (game->grid[r][c].a != 0) {
                int blockX = GRID_OFFSET_X + c * CELL_SIZE;
                int blockY = GRID_OFFSET_Y + r * CELL_SIZE;
                DrawRectangle(blockX + 1, blockY + 1, CELL_SIZE - 2, CELL_SIZE - 2, game->grid[r][c]);
            }
        }
    }

    // 3. 현재 낙하 중인 블록 그리기
    const Piece* p = &game->currentPiece;
    for (int r = 0; r < 4; r++) {
        for (int c = 0; c < 4; c++) {
            if (p->shape[r][c] != 0) {
                int gridX = p->x + c;
                int gridY = p->y + r;

                if (gridY >= 0) {
                    int blockX = GRID_OFFSET_X + gridX * CELL_SIZE;
                    int blockY = GRID_OFFSET_Y + gridY * CELL_SIZE;
                    DrawRectangle(blockX + 1, blockY + 1, CELL_SIZE - 2, CELL_SIZE - 2, p->color);
                }
            }
        }
    }

    // 4. 점수 정보 표시
    DrawText(TextFormat("SCORE: %05d", game->score), GRID_OFFSET_X, GRID_OFFSET_Y + GRID_ROWS * CELL_SIZE + 15, 20, LIGHTGRAY);
    DrawText(TextFormat("LINES: %d", game->linesCleared), GRID_OFFSET_X + 180, GRID_OFFSET_Y + GRID_ROWS * CELL_SIZE + 15, 20, LIGHTGRAY);

    // 5. 게임오버 화면
    if (game->gameOver) {
        DrawRectangle(GRID_OFFSET_X, GRID_OFFSET_Y, GRID_COLS * CELL_SIZE, GRID_ROWS * CELL_SIZE, Fade(BLACK, 0.75f));
        DrawText("GAME OVER", SCREEN_WIDTH / 2 - MeasureText("GAME OVER", 30) / 2, SCREEN_HEIGHT / 2 - 40, 30, RED);
        DrawText("Press 'R' to Restart", SCREEN_WIDTH / 2 - MeasureText("Press 'R' to Restart", 16) / 2, SCREEN_HEIGHT / 2 + 10, 16, LIGHTGRAY);
    }

    EndDrawing();
}