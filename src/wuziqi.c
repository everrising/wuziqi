#include "wuziqi.h"
#include <string.h>
#include <stdlib.h>
#include <stdio.h>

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

static int is_point_opponent(Game *game, int row, int col, int player) {
    int opponent = (player == BLACK) ? WHITE : BLACK;
    return row >= 0 && row < BOARD_SIZE && col >= 0 && col < BOARD_SIZE && game->board[row][col] == opponent;
}

static int is_point_valid(Game *game, int row, int col) {
    return row >= 0 && row < BOARD_SIZE && col >= 0 && col < BOARD_SIZE;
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

static int check_jump_three(Game *game, int row, int col, int player, int dx, int dy) {
    int r1, c1, r2, c2;
    
    r1 = row + dx;
    c1 = col + dy;
    r2 = row + 2 * dx;
    c2 = col + 2 * dy;
    if (is_point_valid(game, r2, c2) && 
        game->board[r1][c1] == EMPTY && 
        game->board[r2][c2] == player) {
        int left_empty = is_point_empty(game, row - dx, col - dy);
        int right_empty = 0;
        int rr = r2 + dx;
        int cc = c2 + dy;
        if (is_point_valid(game, rr, cc)) {
            if (game->board[rr][cc] == player) {
                return 0;
            }
            right_empty = is_point_empty(game, rr, cc);
        }
        if (left_empty && right_empty) {
            int total_count = 3;
            int lr = row - dx;
            int lc = col - dy;
            while (is_point_valid(game, lr, lc) && game->board[lr][lc] == player) {
                total_count++;
                lr -= dx;
                lc -= dy;
            }
            rr = r2 + dx;
            cc = c2 + dy;
            while (is_point_valid(game, rr, cc) && game->board[rr][cc] == player) {
                total_count++;
                rr += dx;
                cc += dy;
            }
            if (total_count == 3) {
                return 1;
            }
        }
    }
    
    r1 = row - dx;
    c1 = col - dy;
    r2 = row - 2 * dx;
    c2 = col - 2 * dy;
    if (is_point_valid(game, r2, c2) && 
        game->board[r1][c1] == EMPTY && 
        game->board[r2][c2] == player) {
        int right_empty = is_point_empty(game, row + dx, col + dy);
        int left_empty = 0;
        int lr = r2 - dx;
        int lc = c2 - dy;
        if (is_point_valid(game, lr, lc)) {
            if (game->board[lr][lc] == player) {
                return 0;
            }
            left_empty = is_point_empty(game, lr, lc);
        }
        if (left_empty && right_empty) {
            int total_count = 3;
            int rr = row + dx;
            int cc = col + dy;
            while (is_point_valid(game, rr, cc) && game->board[rr][cc] == player) {
                total_count++;
                rr += dx;
                cc += dy;
            }
            lr = r2 - dx;
            lc = c2 - dy;
            while (is_point_valid(game, lr, lc) && game->board[lr][lc] == player) {
                total_count++;
                lr -= dx;
                lc -= dy;
            }
            if (total_count == 3) {
                return 1;
            }
        }
    }
    
    return 0;
}

static int is_live_three(Game *game, int row, int col, int player, int dx, int dy) {
    int is_open, is_half_open;
    int consecutive = check_pattern(game, row, col, player, directions[dx][0], directions[dx][1], &is_open, &is_half_open);
    
    if (consecutive == 3 && is_open) {
        int r1 = row + directions[dx][0];
        int c1 = col + directions[dx][1];
        int count_forward = 1;
        while (is_point_valid(game, r1, c1) && game->board[r1][c1] == player) {
            count_forward++;
            r1 += directions[dx][0];
            c1 += directions[dx][1];
        }
        
        int r2 = row - directions[dx][0];
        int c2 = col - directions[dx][1];
        int count_backward = 1;
        while (is_point_valid(game, r2, c2) && game->board[r2][c2] == player) {
            count_backward++;
            r2 -= directions[dx][0];
            c2 -= directions[dx][1];
        }
        
        if (count_forward <= 3 && count_backward <= 3 && consecutive == 3) {
            return 1;
        }
    }
    
    if (check_jump_three(game, row, col, player, directions[dx][0], directions[dx][1])) {
        return 1;
    }
    
    return 0;
}

static int count_live_threes(Game *game, int row, int col, int player) {
    int count = 0;
    for (int d = 0; d < 4; d++) {
        if (is_live_three(game, row, col, player, d, 0)) {
            count++;
        }
    }
    return count;
}

static int is_open_four(Game *game, int row, int col, int player, int dx, int dy) {
    int is_open, is_half_open;
    int consecutive = check_pattern(game, row, col, player, dx, dy, &is_open, &is_half_open);
    
    if (consecutive == 4 && is_open) {
        return 1;
    }
    return 0;
}

static int is_four(Game *game, int row, int col, int player, int dx, int dy) {
    int is_open, is_half_open;
    int consecutive = check_pattern(game, row, col, player, dx, dy, &is_open, &is_half_open);
    
    if (consecutive == 4 && (is_open || is_half_open)) {
        return 1;
    }
    
    if (consecutive == 3) {
        int r = row + dx;
        int c = col + dy;
        while (is_point_valid(game, r, c) && game->board[r][c] == player) {
            r += dx;
            c += dy;
        }
        if (is_point_empty(game, r, c)) {
            r += dx;
            c += dy;
            if (is_point_valid(game, r, c) && game->board[r][c] == player) {
                r = row - dx;
                c = col - dy;
                while (is_point_valid(game, r, c) && game->board[r][c] == player) {
                    r -= dx;
                    c -= dy;
                }
                if (is_point_empty(game, r, c) || is_point_opponent(game, r, c, player) || !is_point_valid(game, r, c)) {
                    return 1;
                }
            }
        }
        
        r = row - dx;
        c = col - dy;
        while (is_point_valid(game, r, c) && game->board[r][c] == player) {
            r -= dx;
            c -= dy;
        }
        if (is_point_empty(game, r, c)) {
            r -= dx;
            c -= dy;
            if (is_point_valid(game, r, c) && game->board[r][c] == player) {
                r = row + dx;
                c = col + dy;
                while (is_point_valid(game, r, c) && game->board[r][c] == player) {
                    r += dx;
                    c += dy;
                }
                if (is_point_empty(game, r, c) || is_point_opponent(game, r, c, player) || !is_point_valid(game, r, c)) {
                    return 1;
                }
            }
        }
    }
    
    return 0;
}

static int count_fours(Game *game, int row, int col, int player) {
    int count = 0;
    for (int d = 0; d < 4; d++) {
        if (is_four(game, row, col, player, directions[d][0], directions[d][1])) {
            count++;
        }
    }
    return count;
}

static int count_open_fours(Game *game, int row, int col, int player) {
    int count = 0;
    for (int d = 0; d < 4; d++) {
        if (is_open_four(game, row, col, player, directions[d][0], directions[d][1])) {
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

ForbiddenType game_check_forbidden_detail(Game *game, int row, int col) {
    if (game->current_player != BLACK) {
        return FORBIDDEN_NONE;
    }
    
    game->board[row][col] = BLACK;
    
    ForbiddenType forbidden = FORBIDDEN_NONE;
    
    if (check_long_chain(game, row, col, BLACK)) {
        forbidden = FORBIDDEN_LONG_CHAIN;
    }
    
    int fours = count_fours(game, row, col, BLACK);
    if (fours >= 2) {
        forbidden = FORBIDDEN_DOUBLE_FOUR;
    }
    
    int threes = count_live_threes(game, row, col, BLACK);
    if (threes >= 2) {
        forbidden = FORBIDDEN_DOUBLE_THREE;
    }
    
    GameStatus win_status = game_check_win(game, row, col);
    if (win_status == GAME_BLACK_WIN) {
        if (check_long_chain(game, row, col, BLACK)) {
            game->board[row][col] = EMPTY;
            return FORBIDDEN_LONG_CHAIN;
        }
        game->board[row][col] = EMPTY;
        return FORBIDDEN_NONE;
    }
    
    game->board[row][col] = EMPTY;
    return forbidden;
}

int game_check_forbidden(Game *game, int row, int col) {
    return game_check_forbidden_detail(game, row, col) != FORBIDDEN_NONE;
}

int game_make_move(Game *game, int row, int col) {
    if (!game_is_valid_move(game, row, col)) {
        return 0;
    }
    
    ForbiddenType forbidden_type = game_check_forbidden_detail(game, row, col);
    if (forbidden_type != FORBIDDEN_NONE) {
        game->status = GAME_FORBIDDEN_MOVE;
        game->forbidden_type = forbidden_type;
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
        game->forbidden_type = FORBIDDEN_NONE;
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
        
        if (is_live_three(game, row, col, player, d, 0)) {
            score += 1000;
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

const char* game_get_forbidden_name(ForbiddenType type) {
    switch (type) {
        case FORBIDDEN_DOUBLE_THREE:
            return "三三禁手";
        case FORBIDDEN_DOUBLE_FOUR:
            return "四四禁手";
        case FORBIDDEN_LONG_CHAIN:
            return "长连禁手";
        default:
            return "无禁手";
    }
}
