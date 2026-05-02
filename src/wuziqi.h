#ifndef WUZIQI_H
#define WUZIQI_H

#define BOARD_SIZE 15
#define EMPTY 0
#define BLACK 1
#define WHITE 2
#define WIN_COUNT 5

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
    int last_move_row;
    int last_move_col;
    int move_count;
} Game;

void game_init(Game *game);
int game_make_move(Game *game, int row, int col);
int game_is_valid_move(Game *game, int row, int col);
int game_check_forbidden(Game *game, int row, int col);
GameStatus game_check_win(Game *game, int row, int col);
int game_ai_move(Game *game, int *out_row, int *out_col);
void game_undo_move(Game *game, int row, int col);
int game_is_full(Game *game);

#endif
