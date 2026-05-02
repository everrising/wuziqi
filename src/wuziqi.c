#include "wuziqi.h"
#include <string.h>
#include <stdlib.h>

static const int directions[4][2] = {
    {0, 1},
    {1, 0},
    {1, 1},
    {1, -1}
};

void game_init(Game *game) {
    memset(game, 0, sizeof(Game));
    game->current_player = BLACK;
    game->status = GAME_PLAYING;
}

int game_is_valid_move(Game *game, int row, int col) {
    if (row < 0 || row >= BOARD_SIZE || col < 0 || col >= BOARD_SIZE) {
        return 0;
    }
    if (game->board[row][col] != EMPTY) {
        return 0;
    }
    if (game->status != GAME_PLAYING) {
        return 0;
    }
    return 1;
}

static int count_consecutive(Game *game, int row, int col, int player, int dx, int dy) {
    int count = 0;
    int r = row + dx;
    int c = col + dy;
    while (r >= 0 && r < BOARD_SIZE && c >= 0 && c < BOARD_SIZE && game->board[r][c] == player) {
        count++;
        r += dx;
        c += dy;
    }
    r = row - dx;
    c = col - dy;
    while (r >= 0 && r < BOARD_SIZE && c >= 0 && c < BOARD_SIZE && game->board[r][c] == player) {
        count++;
        r -= dx;
        c -= dy;
    }
    return count + 1;
}

GameStatus game_check_win(Game *game, int row, int col) {
    int player = game->board[row][col];
    if (player == EMPTY) return GAME_PLAYING;
    
    for (int d = 0; d < 4; d++) {
        int count = count_consecutive(game, row, col, player, directions[d][0], directions[d][1]);
        if (count >= WIN_COUNT) {
            return (player == BLACK) ? GAME_BLACK_WIN : GAME_WHITE_WIN;
        }
    }
    return GAME_PLAYING;
}

static int is_point_empty(Game *game, int row, int col) {
    return row >= 0 && row < BOARD_SIZE && col >= 0 && col < BOARD_SIZE && game->board[row][col] == EMPTY;
}

static int check_pattern(Game *game, int row, int col, int player, int dx, int dy, 
                         int *is_open, int *is_half_open) {
    int count = 1;
    int open_ends = 0;
    
    int r = row + dx;
    int c = col + dy;
    while (r >= 0 && r < BOARD_SIZE && c >= 0 && c < BOARD_SIZE && game->board[r][c] == player) {
        count++;
        r += dx;
        c += dy;
    }
    if (r >= 0 && r < BOARD_SIZE && c >= 0 && c < BOARD_SIZE && game->board[r][c] == EMPTY) {
        open_ends++;
    }
    
    r = row - dx;
    c = col - dy;
    while (r >= 0 && r < BOARD_SIZE && c >= 0 && c < BOARD_SIZE && game->board[r][c] == player) {
        count++;
        r -= dx;
        c -= dy;
    }
    if (r >= 0 && r < BOARD_SIZE && c >= 0 && c < BOARD_SIZE && game->board[r][c] == EMPTY) {
        open_ends++;
    }
    
    *is_open = (open_ends == 2);
    *is_half_open = (open_ends == 1);
    return count;
}

static int count_live_four(Game *game, int row, int col, int player) {
    int count = 0;
    for (int d = 0; d < 4; d++) {
        int is_open, is_half_open;
        int consecutive = check_pattern(game, row, col, player, directions[d][0], directions[d][1], &is_open, &is_half_open);
        if (consecutive == 4 && is_open) {
            count++;
        } else if (consecutive == 4 && is_half_open) {
            int r = row + directions[d][0];
            int c = col + directions[d][1];
            int dir_count = 1;
            while (r >= 0 && r < BOARD_SIZE && c >= 0 && c < BOARD_SIZE && game->board[r][c] == player) {
                dir_count++;
                r += directions[d][0];
                c += directions[d][1];
            }
            if (dir_count < 4) {
                r = row - directions[d][0];
                c = col - directions[d][1];
                dir_count = 1;
                while (r >= 0 && r < BOARD_SIZE && c >= 0 && c < BOARD_SIZE && game->board[r][c] == player) {
                    dir_count++;
                    r -= directions[d][0];
                    c -= directions[d][1];
                }
            }
        }
    }
    return count;
}

static int count_double_three(Game *game, int row, int col, int player) {
    int count = 0;
    for (int d = 0; d < 4; d++) {
        int is_open, is_half_open;
        int consecutive = check_pattern(game, row, col, player, directions[d][0], directions[d][1], &is_open, &is_half_open);
        if (consecutive == 3 && is_open) {
            count++;
        }
    }
    return count;
}

static int check_long_chain(Game *game, int row, int col, int player) {
    for (int d = 0; d < 4; d++) {
        int count = count_consecutive(game, row, col, player, directions[d][0], directions[d][1]);
        if (count > WIN_COUNT) {
            return 1;
        }
    }
    return 0;
}

int game_check_forbidden(Game *game, int row, int col) {
    if (game->current_player != BLACK) {
        return 0;
    }
    
    game->board[row][col] = BLACK;
    
    int forbidden = 0;
    
    if (check_long_chain(game, row, col, BLACK)) {
        forbidden = 1;
    }
    
    int live_fours = count_live_four(game, row, col, BLACK);
    if (live_fours >= 2) {
        forbidden = 1;
    }
    
    int double_threes = count_double_three(game, row, col, BLACK);
    if (double_threes >= 2) {
        forbidden = 1;
    }
    
    GameStatus win_status = game_check_win(game, row, col);
    if (win_status == GAME_BLACK_WIN) {
        if (check_long_chain(game, row, col, BLACK)) {
            game->board[row][col] = EMPTY;
            return 1;
        }
        game->board[row][col] = EMPTY;
        return 0;
    }
    
    game->board[row][col] = EMPTY;
    return forbidden;
}

int game_make_move(Game *game, int row, int col) {
    if (!game_is_valid_move(game, row, col)) {
        return 0;
    }
    
    if (game->current_player == BLACK && game_check_forbidden(game, row, col)) {
        game->status = GAME_FORBIDDEN_MOVE;
        return 0;
    }
    
    game->board[row][col] = game->current_player;
    game->last_move_row = row;
    game->last_move_col = col;
    game->move_count++;
    
    GameStatus win_status = game_check_win(game, row, col);
    if (win_status != GAME_PLAYING) {
        game->status = win_status;
        return 1;
    }
    
    if (game_is_full(game)) {
        game->status = GAME_DRAW;
        return 1;
    }
    
    game->current_player = (game->current_player == BLACK) ? WHITE : BLACK;
    return 1;
}

void game_undo_move(Game *game, int row, int col) {
    if (row >= 0 && row < BOARD_SIZE && col >= 0 && col < BOARD_SIZE) {
        game->board[row][col] = EMPTY;
        game->move_count--;
        game->current_player = (game->current_player == BLACK) ? WHITE : BLACK;
        game->status = GAME_PLAYING;
    }
}

int game_is_full(Game *game) {
    return game->move_count >= BOARD_SIZE * BOARD_SIZE;
}

static int evaluate_position(Game *game, int row, int col, int player) {
    int score = 0;
    int opponent = (player == BLACK) ? WHITE : BLACK;
    
    game->board[row][col] = player;
    
    for (int d = 0; d < 4; d++) {
        int is_open, is_half_open;
        int consecutive = check_pattern(game, row, col, player, directions[d][0], directions[d][1], &is_open, &is_half_open);
        
        if (consecutive >= 5) {
            score += 100000;
        } else if (consecutive == 4) {
            if (is_open) {
                score += 10000;
            } else if (is_half_open) {
                score += 1000;
            }
        } else if (consecutive == 3) {
            if (is_open) {
                score += 1000;
            } else if (is_half_open) {
                score += 100;
            }
        } else if (consecutive == 2) {
            if (is_open) {
                score += 100;
            } else if (is_half_open) {
                score += 10;
            }
        }
    }
    
    game->board[row][col] = EMPTY;
    
    game->board[row][col] = opponent;
    for (int d = 0; d < 4; d++) {
        int is_open, is_half_open;
        int consecutive = check_pattern(game, row, col, opponent, directions[d][0], directions[d][1], &is_open, &is_half_open);
        
        if (consecutive >= 5) {
            score += 50000;
        } else if (consecutive == 4) {
            if (is_open) {
                score += 5000;
            } else if (is_half_open) {
                score += 500;
            }
        } else if (consecutive == 3) {
            if (is_open) {
                score += 500;
            } else if (is_half_open) {
                score += 50;
            }
        }
    }
    game->board[row][col] = EMPTY;
    
    return score;
}

static int has_neighbor(Game *game, int row, int col) {
    for (int dr = -2; dr <= 2; dr++) {
        for (int dc = -2; dc <= 2; dc++) {
            if (dr == 0 && dc == 0) continue;
            int r = row + dr;
            int c = col + dc;
            if (r >= 0 && r < BOARD_SIZE && c >= 0 && c < BOARD_SIZE) {
                if (game->board[r][c] != EMPTY) {
                    return 1;
                }
            }
        }
    }
    return 0;
}

int game_ai_move(Game *game, int *out_row, int *out_col) {
    int best_score = -1;
    int best_row = BOARD_SIZE / 2;
    int best_col = BOARD_SIZE / 2;
    int ai_player = game->current_player;
    
    if (game->move_count == 0) {
        *out_row = BOARD_SIZE / 2;
        *out_col = BOARD_SIZE / 2;
        return 1;
    }
    
    for (int row = 0; row < BOARD_SIZE; row++) {
        for (int col = 0; col < BOARD_SIZE; col++) {
            if (game->board[row][col] != EMPTY) continue;
            if (!has_neighbor(game, row, col)) continue;
            
            if (ai_player == BLACK && game_check_forbidden(game, row, col)) {
                continue;
            }
            
            int score = evaluate_position(game, row, col, ai_player);
            
            if (score > best_score) {
                best_score = score;
                best_row = row;
                best_col = col;
            }
        }
    }
    
    if (best_score == -1) {
        for (int row = 0; row < BOARD_SIZE; row++) {
            for (int col = 0; col < BOARD_SIZE; col++) {
                if (game->board[row][col] == EMPTY) {
                    *out_row = row;
                    *out_col = col;
                    return 1;
                }
            }
        }
    }
    
    *out_row = best_row;
    *out_col = best_col;
    return 1;
}
