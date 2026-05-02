#ifndef WUZIQI_H
#define WUZIQI_H

#define BOARD_SIZE 15
#define EMPTY 0
#define BLACK 1
#define WHITE 2
#define WIN_COUNT 5

typedef enum {
    FORBIDDEN_NONE = 0,
    FORBIDDEN_DOUBLE_THREE = 1,
    FORBIDDEN_DOUBLE_FOUR = 2,
    FORBIDDEN_LONG_CHAIN = 3
} ForbiddenType;

typedef enum {
    GAME_PLAYING,
    GAME_BLACK_WIN,
    GAME_WHITE_WIN,
    GAME_DRAW,
    GAME_FORBIDDEN_MOVE
} GameStatus;

typedef struct {
    int board[BOARD_SIZE][BOARD_SIZE];
    int current_player;
    GameStatus status;
    ForbiddenType forbidden_type;
    int last_move_row;
    int last_move_col;
    int move_count;
} Game;

typedef enum {
    DIFFICULTY_EASY = 1,
    DIFFICULTY_MEDIUM = 2,
    DIFFICULTY_HARD = 3
} DifficultyLevel;

void game_init(Game *game);
void game_set_difficulty(DifficultyLevel level);
int game_make_move(Game *game, int row, int col);
int game_is_valid_move(Game *game, int row, int col);
int game_check_forbidden(Game *game, int row, int col);
ForbiddenType game_check_forbidden_detail(Game *game, int row, int col);
GameStatus game_check_win(Game *game, int row, int col);
int game_ai_move(Game *game, int *out_row, int *out_col);
int game_ai_move_easy(Game *game, int *out_row, int *out_col);
int game_ai_move_medium(Game *game, int *out_row, int *out_col);
int game_ai_move_hard(Game *game, int *out_row, int *out_col);
void game_undo_move(Game *game, int row, int col);
int game_is_full(Game *game);
const char* game_get_forbidden_name(ForbiddenType type);
const char* game_get_difficulty_name(DifficultyLevel level);

#endif
