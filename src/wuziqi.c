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

static int is_point_blocked(Game *game, int row, int col, int player) {
    if (!is_point_valid(game, row, col)) return 1;
    return is_point_opponent(game, row, col, player);
}

static int check_pattern(Game *game, int row, int col, int player, int dx, int dy, 
                         int *is_open, int *is_half_open) {
    int count = 1;
    int open_ends = 0;
    
    int r = row + dx;
    int c = col + dy;
    while (is_point_valid(game, r, c) && game->board[r][c] == player) {
        count++;
        r += dx;
        c += dy;
    }
    if (is_point_empty(game, r, c)) {
        open_ends++;
    }
    
    r = row - dx;
    c = col - dy;
    while (is_point_valid(game, r, c) && game->board[r][c] == player) {
        count++;
        r -= dx;
        c -= dy;
    }
    if (is_point_empty(game, r, c)) {
        open_ends++;
    }
    
    *is_open = (open_ends == 2);
    *is_half_open = (open_ends == 1);
    return count;
}

static int is_live_three_direction(Game *game, int row, int col, int player, int dx, int dy) {
    int count_forward = 0;
    int count_backward = 0;
    int r, c;
    
    r = row + dx;
    c = col + dy;
    while (is_point_valid(game, r, c) && game->board[r][c] == player) {
        count_forward++;
        r += dx;
        c += dy;
    }
    int front_empty = is_point_empty(game, r, c);
    int front_blocked = is_point_blocked(game, r, c, player);
    
    r = row - dx;
    c = col - dy;
    while (is_point_valid(game, r, c) && game->board[r][c] == player) {
        count_backward++;
        r -= dx;
        c -= dy;
    }
    int back_empty = is_point_empty(game, r, c);
    int back_blocked = is_point_blocked(game, r, c, player);
    
    int total_count = count_forward + count_backward + 1;
    
    if (total_count != 3) {
        return 0;
    }
    
    if (front_empty && back_empty) {
        return 1;
    }
    
    return 0;
}

static int is_jump_live_three_direction(Game *game, int row, int col, int player, int dx, int dy) {
    int r1, c1, r2, c2;
    
    r1 = row + dx;
    c1 = col + dy;
    r2 = row + 2 * dx;
    c2 = col + 2 * dy;
    if (is_point_valid(game, r2, c2) && 
        game->board[r1][c1] == EMPTY && 
        game->board[r2][c2] == player) {
        
        int r3 = r2 + dx;
        int c3 = c2 + dy;
        int right_extend = 0;
        while (is_point_valid(game, r3, c3) && game->board[r3][c3] == player) {
            right_extend++;
            r3 += dx;
            c3 += dy;
        }
        
        int r4 = row - dx;
        int c4 = col - dy;
        int left_extend = 0;
        while (is_point_valid(game, r4, c4) && game->board[r4][c4] == player) {
            left_extend++;
            r4 -= dx;
            c4 -= dy;
        }
        
        if (left_extend > 0 || right_extend > 0) {
            return 0;
        }
        
        int left_empty = is_point_empty(game, row - dx, col - dy);
        int right_empty = is_point_empty(game, r2 + dx, c2 + dy);
        
        if (left_empty && right_empty) {
            return 1;
        }
    }
    
    r1 = row - dx;
    c1 = col - dy;
    r2 = row - 2 * dx;
    c2 = col - 2 * dy;
    if (is_point_valid(game, r2, c2) && 
        game->board[r1][c1] == EMPTY && 
        game->board[r2][c2] == player) {
        
        int r3 = r2 - dx;
        int c3 = c2 - dy;
        int left_extend = 0;
        while (is_point_valid(game, r3, c3) && game->board[r3][c3] == player) {
            left_extend++;
            r3 -= dx;
            c3 -= dy;
        }
        
        int r4 = row + dx;
        int c4 = col + dy;
        int right_extend = 0;
        while (is_point_valid(game, r4, c4) && game->board[r4][c4] == player) {
            right_extend++;
            r4 += dx;
            c4 += dy;
        }
        
        if (left_extend > 0 || right_extend > 0) {
            return 0;
        }
        
        int left_empty = is_point_empty(game, r2 - dx, c2 - dy);
        int right_empty = is_point_empty(game, row + dx, col + dy);
        
        if (left_empty && right_empty) {
            return 1;
        }
    }
    
    return 0;
}

static int count_live_threes(Game *game, int row, int col, int player) {
    int count = 0;
    
    for (int d = 0; d < 4; d++) {
        int dx = directions[d][0];
        int dy = directions[d][1];
        
        if (is_live_three_direction(game, row, col, player, dx, dy)) {
            count++;
            continue;
        }
        
        if (is_jump_live_three_direction(game, row, col, player, dx, dy)) {
            count++;
        }
    }
    
    return count;
}

static int is_four_direction(Game *game, int row, int col, int player, int dx, int dy) {
    int count_forward = 0;
    int count_backward = 0;
    int r, c;
    
    r = row + dx;
    c = col + dy;
    while (is_point_valid(game, r, c) && game->board[r][c] == player) {
        count_forward++;
        r += dx;
        c += dy;
    }
    int front_empty = is_point_empty(game, r, c);
    
    r = row - dx;
    c = col - dy;
    while (is_point_valid(game, r, c) && game->board[r][c] == player) {
        count_backward++;
        r -= dx;
        c -= dy;
    }
    int back_empty = is_point_empty(game, r, c);
    
    int total_count = count_forward + count_backward + 1;
    
    if (total_count == 4) {
        if (front_empty || back_empty) {
            return 1;
        }
    }
    
    if (total_count == 3) {
        int r_jump, c_jump;
        
        if (front_empty) {
            r_jump = row + (count_forward + 1) * dx;
            c_jump = col + (count_forward + 1) * dy;
            if (is_point_valid(game, r_jump, c_jump) && game->board[r_jump][c_jump] == player) {
                r_jump += dx;
                c_jump += dy;
                if (is_point_empty(game, r_jump, c_jump) || is_point_blocked(game, r_jump, c_jump, player) || !is_point_valid(game, r_jump, c_jump)) {
                    return 1;
                }
            }
        }
        
        if (back_empty) {
            r_jump = row - (count_backward + 1) * dx;
            c_jump = col - (count_backward + 1) * dy;
            if (is_point_valid(game, r_jump, c_jump) && game->board[r_jump][c_jump] == player) {
                r_jump -= dx;
                c_jump -= dy;
                if (is_point_empty(game, r_jump, c_jump) || is_point_blocked(game, r_jump, c_jump, player) || !is_point_valid(game, r_jump, c_jump)) {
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
        int dx = directions[d][0];
        int dy = directions[d][1];
        
        if (is_four_direction(game, row, col, player, dx, dy)) {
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
        int is_long = check_long_chain(game, row, col, BLACK);
        if (is_long) {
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
        
        if (is_live_three_direction(game, row, col, player, directions[d][0], directions[d][1])) {
            score += 1000;
        }
        if (is_jump_live_three_direction(game, row, col, player, directions[d][0], directions[d][1])) {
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
