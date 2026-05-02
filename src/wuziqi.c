#include "wuziqi.h"
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <limits.h>

static const int directions[4][2] = {
    {0, 1},
    {1, 0},
    {1, 1},
    {1, -1}
};

static DifficultyLevel current_difficulty = DIFFICULTY_MEDIUM;

void game_set_difficulty(DifficultyLevel level) {
    current_difficulty = level;
}

const char* game_get_difficulty_name(DifficultyLevel level) {
    switch (level) {
        case DIFFICULTY_EASY:
            return "简单";
        case DIFFICULTY_MEDIUM:
            return "中等";
        case DIFFICULTY_HARD:
            return "困难";
        default:
            return "未知";
    }
}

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

static int is_jump_live_three(Game *game, int row, int col, int player, int dx, int dy) {
    int r, c;
    int opponent = (player == BLACK) ? WHITE : BLACK;
    
    r = row + dx;
    c = col + dy;
    int r2 = row + 2 * dx;
    int c2 = col + 2 * dy;
    
    if (is_point_valid(game, r2, c2) && 
        is_point_empty(game, r, c) && 
        game->board[r2][c2] == player) {
        
        int left_extend = 0;
        int lr = row - dx;
        int lc = col - dy;
        while (is_point_valid(game, lr, lc) && game->board[lr][lc] == player) {
            left_extend++;
            lr -= dx;
            lc -= dy;
        }
        
        int right_extend = 0;
        int rr = r2 + dx;
        int rc = c2 + dy;
        while (is_point_valid(game, rr, rc) && game->board[rr][rc] == player) {
            right_extend++;
            rr += dx;
            rc += dy;
        }
        
        if (left_extend > 0 || right_extend > 0) {
            return 0;
        }
        
        int left_blocked = 0;
        lr = row - dx;
        lc = col - dy;
        if (!is_point_valid(game, lr, lc)) {
            left_blocked = 1;
        } else if (game->board[lr][lc] == opponent) {
            left_blocked = 1;
        }
        
        int right_blocked = 0;
        rr = r2 + dx;
        rc = c2 + dy;
        if (!is_point_valid(game, rr, rc)) {
            right_blocked = 1;
        } else if (game->board[rr][rc] == opponent) {
            right_blocked = 1;
        }
        
        if (!left_blocked && !right_blocked) {
            return 1;
        }
    }
    
    r = row - dx;
    c = col - dy;
    r2 = row - 2 * dx;
    c2 = col - 2 * dy;
    
    if (is_point_valid(game, r2, c2) && 
        is_point_empty(game, r, c) && 
        game->board[r2][c2] == player) {
        
        int left_extend = 0;
        int lr = r2 - dx;
        int lc = c2 - dy;
        while (is_point_valid(game, lr, lc) && game->board[lr][lc] == player) {
            left_extend++;
            lr -= dx;
            lc -= dy;
        }
        
        int right_extend = 0;
        int rr = row + dx;
        int rc = col + dy;
        while (is_point_valid(game, rr, rc) && game->board[rr][rc] == player) {
            right_extend++;
            rr += dx;
            rc += dy;
        }
        
        if (left_extend > 0 || right_extend > 0) {
            return 0;
        }
        
        int left_blocked = 0;
        lr = r2 - dx;
        lc = c2 - dy;
        if (!is_point_valid(game, lr, lc)) {
            left_blocked = 1;
        } else if (game->board[lr][lc] == opponent) {
            left_blocked = 1;
        }
        
        int right_blocked = 0;
        rr = row + dx;
        rc = col + dy;
        if (!is_point_valid(game, rr, rc)) {
            right_blocked = 1;
        } else if (game->board[rr][rc] == opponent) {
            right_blocked = 1;
        }
        
        if (!left_blocked && !right_blocked) {
            return 1;
        }
    }
    
    return 0;
}

static int is_true_live_three(Game *game, int row, int col, int player, int dx, int dy) {
    int opponent = (player == BLACK) ? WHITE : BLACK;
    int count = 1;
    int r, c;
    
    r = row + dx;
    c = col + dy;
    while (is_point_valid(game, r, c) && game->board[r][c] == player) {
        count++;
        r += dx;
        c += dy;
    }
    int front_blocked = 0;
    if (!is_point_valid(game, r, c)) {
        front_blocked = 1;
    } else if (game->board[r][c] == opponent) {
        front_blocked = 1;
    }
    
    r = row - dx;
    c = col - dy;
    while (is_point_valid(game, r, c) && game->board[r][c] == player) {
        count++;
        r -= dx;
        c -= dy;
    }
    int back_blocked = 0;
    if (!is_point_valid(game, r, c)) {
        back_blocked = 1;
    } else if (game->board[r][c] == opponent) {
        back_blocked = 1;
    }
    
    if (count != 3) {
        if (is_jump_live_three(game, row, col, player, dx, dy)) {
            return 1;
        }
        return 0;
    }
    
    if (front_blocked || back_blocked) {
        return 0;
    }
    
    return 1;
}

static int count_live_threes(Game *game, int row, int col, int player) {
    int count = 0;
    
    for (int d = 0; d < 4; d++) {
        int dx = directions[d][0];
        int dy = directions[d][1];
        
        if (is_true_live_three(game, row, col, player, dx, dy)) {
            count++;
        }
    }
    
    return count;
}

static int is_four(Game *game, int row, int col, int player, int dx, int dy) {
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
        
        if (is_four(game, row, col, player, dx, dy)) {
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

static int get_available_moves(Game *game, int player, int moves[BOARD_SIZE * BOARD_SIZE][2]) {
    int count = 0;
    
    for (int row = 0; row < BOARD_SIZE; row++) {
        for (int col = 0; col < BOARD_SIZE; col++) {
            if (game->board[row][col] != EMPTY) continue;
            if (!has_neighbor(game, row, col)) continue;
            
            if (player == BLACK && game_check_forbidden(game, row, col)) {
                continue;
            }
            
            moves[count][0] = row;
            moves[count][1] = col;
            count++;
        }
    }
    
    return count;
}

static int check_immediate_win(Game *game, int player, int *out_row, int *out_col) {
    int moves[BOARD_SIZE * BOARD_SIZE][2];
    int move_count = get_available_moves(game, player, moves);
    
    for (int i = 0; i < move_count; i++) {
        int row = moves[i][0];
        int col = moves[i][1];
        
        game->board[row][col] = player;
        GameStatus win = game_check_win(game, row, col);
        game->board[row][col] = EMPTY;
        
        if (win != GAME_PLAYING) {
            *out_row = row;
            *out_col = col;
            return 1;
        }
    }
    
    return 0;
}

static int check_blocked_four(Game *game, int player, int dx, int dy) {
    int count_forward = 0;
    int count_backward = 0;
    int r, c;
    
    r = player + dx;
    c = player + dy;
    return 0;
}

static int check_four_attack(Game *game, int player, int *out_row, int *out_col) {
    int moves[BOARD_SIZE * BOARD_SIZE][2];
    int move_count = get_available_moves(game, player, moves);
    
    for (int i = 0; i < move_count; i++) {
        int row = moves[i][0];
        int col = moves[i][1];
        
        game->board[row][col] = player;
        for (int d = 0; d < 4; d++) {
            int dx = directions[d][0];
            int dy = directions[d][1];
            int count = 1;
            int r, c;
            
            r = row + dx;
            c = col + dy;
            while (is_point_valid(game, r, c) && game->board[r][c] == player) {
                count++;
                r += dx;
                c += dy;
            }
            int front_empty = is_point_empty(game, r, c);
            
            r = row - dx;
            c = col - dy;
            while (is_point_valid(game, r, c) && game->board[r][c] == player) {
                count++;
                r -= dx;
                c -= dy;
            }
            int back_empty = is_point_empty(game, r, c);
            
            if (count == 4 && (front_empty || back_empty)) {
                game->board[row][col] = EMPTY;
                *out_row = row;
                *out_col = col;
                return 1;
            }
        }
        game->board[row][col] = EMPTY;
    }
    
    return 0;
}

int game_ai_move_easy(Game *game, int *out_row, int *out_col) {
    int ai_player = game->current_player;
    int opponent = (ai_player == BLACK) ? WHITE : BLACK;
    
    if (game->move_count == 0) {
        *out_row = BOARD_SIZE / 2;
        *out_col = BOARD_SIZE / 2;
        return 1;
    }
    
    int win_row, win_col;
    if (check_immediate_win(game, ai_player, &win_row, &win_col)) {
        if (rand() % 10 < 7) {
            *out_row = win_row;
            *out_col = win_col;
            return 1;
        }
    }
    
    int defend_row, defend_col;
    if (check_immediate_win(game, opponent, &defend_row, &defend_col)) {
        if (rand() % 10 < 6) {
            *out_row = defend_row;
            *out_col = defend_col;
            return 1;
        }
    }
    
    int four_attack_row, four_attack_col;
    if (check_four_attack(game, ai_player, &four_attack_row, &four_attack_col)) {
        if (rand() % 10 < 5) {
            *out_row = four_attack_row;
            *out_col = four_attack_col;
            return 1;
        }
    }
    
    int four_defend_row, four_defend_col;
    if (check_four_attack(game, opponent, &four_defend_row, &four_defend_col)) {
        if (rand() % 10 < 4) {
            *out_row = four_defend_row;
            *out_col = four_defend_col;
            return 1;
        }
    }
    
    int moves[BOARD_SIZE * BOARD_SIZE][2];
    int move_count = get_available_moves(game, ai_player, moves);
    
    if (move_count == 0) {
        for (int row = 0; row < BOARD_SIZE; row++) {
            for (int col = 0; col < BOARD_SIZE; col++) {
                if (game->board[row][col] == EMPTY) {
                    if (ai_player == BLACK && game_check_forbidden(game, row, col)) {
                        continue;
                    }
                    *out_row = row;
                    *out_col = col;
                    return 1;
                }
            }
        }
    }
    
    int best_idx = rand() % move_count;
    int best_score = -1;
    
    for (int i = 0; i < move_count; i++) {
        int row = moves[i][0];
        int col = moves[i][1];
        int score = 0;
        
        if (rand() % 10 < 3) {
            score = evaluate_position(game, row, col, ai_player) / 10;
        }
        score += rand() % 100;
        
        if (score > best_score) {
            best_score = score;
            best_idx = i;
        }
    }
    
    *out_row = moves[best_idx][0];
    *out_col = moves[best_idx][1];
    return 1;
}

int game_ai_move_medium(Game *game, int *out_row, int *out_col) {
    int ai_player = game->current_player;
    int opponent = (ai_player == BLACK) ? WHITE : BLACK;
    
    if (game->move_count == 0) {
        *out_row = BOARD_SIZE / 2;
        *out_col = BOARD_SIZE / 2;
        return 1;
    }
    
    int win_row, win_col;
    if (check_immediate_win(game, ai_player, &win_row, &win_col)) {
        *out_row = win_row;
        *out_col = win_col;
        return 1;
    }
    
    int defend_row, defend_col;
    if (check_immediate_win(game, opponent, &defend_row, &defend_col)) {
        *out_row = defend_row;
        *out_col = defend_col;
        return 1;
    }
    
    int best_score = -1;
    int best_row = BOARD_SIZE / 2;
    int best_col = BOARD_SIZE / 2;
    
    int moves[BOARD_SIZE * BOARD_SIZE][2];
    int move_count = get_available_moves(game, ai_player, moves);
    
    if (move_count == 0) {
        for (int row = 0; row < BOARD_SIZE; row++) {
            for (int col = 0; col < BOARD_SIZE; col++) {
                if (game->board[row][col] == EMPTY) {
                    if (ai_player == BLACK && game_check_forbidden(game, row, col)) {
                        continue;
                    }
                    *out_row = row;
                    *out_col = col;
                    return 1;
                }
            }
        }
    }
    
    for (int i = 0; i < move_count; i++) {
        int row = moves[i][0];
        int col = moves[i][1];
        
        int score = evaluate_position(game, row, col, ai_player);
        
        game->board[row][col] = ai_player;
        int live_threes = count_live_threes(game, row, col, ai_player);
        int fours = count_fours(game, row, col, ai_player);
        game->board[row][col] = EMPTY;
        
        if (fours > 0) {
            score += 5000;
        }
        if (live_threes > 0) {
            score += 1000;
        }
        
        if (score > best_score) {
            best_score = score;
            best_row = row;
            best_col = col;
        }
    }
    
    *out_row = best_row;
    *out_col = best_col;
    return 1;
}

static int evaluate_board(Game *game, int player) {
    int score = 0;
    int opponent = (player == BLACK) ? WHITE : BLACK;
    
    for (int row = 0; row < BOARD_SIZE; row++) {
        for (int col = 0; col < BOARD_SIZE; col++) {
            if (game->board[row][col] == player) {
                score += evaluate_position(game, row, col, player);
            } else if (game->board[row][col] == opponent) {
                score -= evaluate_position(game, row, col, opponent);
            }
        }
    }
    
    return score;
}

static int minimax(Game *game, int depth, int alpha, int beta, int is_maximizing, 
                   int ai_player, int *best_row, int *best_col) {
    int opponent = (ai_player == BLACK) ? WHITE : BLACK;
    int current_player = is_maximizing ? ai_player : opponent;
    
    if (depth == 0) {
        return evaluate_board(game, ai_player);
    }
    
    int win_row, win_col;
    if (check_immediate_win(game, current_player, &win_row, &win_col)) {
        if (current_player == ai_player) {
            if (best_row) *best_row = win_row;
            if (best_col) *best_col = win_col;
            return 100000 + depth;
        } else {
            return -100000 - depth;
        }
    }
    
    int moves[BOARD_SIZE * BOARD_SIZE][2];
    int scores[BOARD_SIZE * BOARD_SIZE];
    int move_count = get_available_moves(game, current_player, moves);
    
    if (move_count == 0) {
        return evaluate_board(game, ai_player);
    }
    
    for (int i = 0; i < move_count; i++) {
        scores[i] = evaluate_position(game, moves[i][0], moves[i][1], current_player);
    }
    
    for (int i = 0; i < move_count - 1; i++) {
        for (int j = i + 1; j < move_count; j++) {
            if (scores[j] > scores[i]) {
                int temp_s = scores[i];
                scores[i] = scores[j];
                scores[j] = temp_s;
                
                int temp_r = moves[i][0];
                int temp_c = moves[i][1];
                moves[i][0] = moves[j][0];
                moves[i][1] = moves[j][1];
                moves[j][0] = temp_r;
                moves[j][1] = temp_c;
            }
        }
    }
    
    int max_consider = (depth <= 2) ? 12 : 6;
    if (move_count > max_consider) {
        move_count = max_consider;
    }
    
    if (is_maximizing) {
        int max_eval = INT_MIN;
        for (int i = 0; i < move_count; i++) {
            int row = moves[i][0];
            int col = moves[i][1];
            
            game->board[row][col] = current_player;
            
            GameStatus win = game_check_win(game, row, col);
            if (win != GAME_PLAYING) {
                game->board[row][col] = EMPTY;
                if (win == (ai_player == BLACK ? GAME_BLACK_WIN : GAME_WHITE_WIN)) {
                    if (best_row) *best_row = row;
                    if (best_col) *best_col = col;
                    return 100000 + depth;
                } else {
                    return -100000 - depth;
                }
            }
            
            int eval = minimax(game, depth - 1, alpha, beta, 0, ai_player, NULL, NULL);
            
            game->board[row][col] = EMPTY;
            
            if (eval > max_eval) {
                max_eval = eval;
                if (best_row) *best_row = row;
                if (best_col) *best_col = col;
            }
            
            if (eval > alpha) {
                alpha = eval;
            }
            if (beta <= alpha) {
                break;
            }
        }
        return max_eval;
    } else {
        int min_eval = INT_MAX;
        for (int i = 0; i < move_count; i++) {
            int row = moves[i][0];
            int col = moves[i][1];
            
            game->board[row][col] = current_player;
            
            GameStatus win = game_check_win(game, row, col);
            if (win != GAME_PLAYING) {
                game->board[row][col] = EMPTY;
                if (win == (ai_player == BLACK ? GAME_BLACK_WIN : GAME_WHITE_WIN)) {
                    return 100000 + depth;
                } else {
                    return -100000 - depth;
                }
            }
            
            int eval = minimax(game, depth - 1, alpha, beta, 1, ai_player, NULL, NULL);
            
            game->board[row][col] = EMPTY;
            
            if (eval < min_eval) {
                min_eval = eval;
            }
            
            if (eval < beta) {
                beta = eval;
            }
            if (beta <= alpha) {
                break;
            }
        }
        return min_eval;
    }
}

int game_ai_move_hard(Game *game, int *out_row, int *out_col) {
    int ai_player = game->current_player;
    int opponent = (ai_player == BLACK) ? WHITE : BLACK;
    
    if (game->move_count == 0) {
        *out_row = BOARD_SIZE / 2;
        *out_col = BOARD_SIZE / 2;
        return 1;
    }
    
    int win_row, win_col;
    if (check_immediate_win(game, ai_player, &win_row, &win_col)) {
        *out_row = win_row;
        *out_col = win_col;
        return 1;
    }
    
    int defend_row, defend_col;
    if (check_immediate_win(game, opponent, &defend_row, &defend_col)) {
        *out_row = defend_row;
        *out_col = defend_col;
        return 1;
    }
    
    int best_row = BOARD_SIZE / 2;
    int best_col = BOARD_SIZE / 2;
    
    Game temp_game = *game;
    
    int depth = 3;
    if (game->move_count < 8) {
        depth = 2;
    }
    if (game->move_count < 4) {
        depth = 1;
    }
    
    minimax(&temp_game, depth, INT_MIN, INT_MAX, 1, ai_player, &best_row, &best_col);
    
    if (game->board[best_row][best_col] != EMPTY) {
        return game_ai_move_medium(game, out_row, out_col);
    }
    
    if (ai_player == BLACK && game_check_forbidden(game, best_row, best_col)) {
        return game_ai_move_medium(game, out_row, out_col);
    }
    
    *out_row = best_row;
    *out_col = best_col;
    return 1;
}

int game_ai_move(Game *game, int *out_row, int *out_col) {
    switch (current_difficulty) {
        case DIFFICULTY_EASY:
            return game_ai_move_easy(game, out_row, out_col);
        case DIFFICULTY_MEDIUM:
            return game_ai_move_medium(game, out_row, out_col);
        case DIFFICULTY_HARD:
            return game_ai_move_hard(game, out_row, out_col);
        default:
            return game_ai_move_medium(game, out_row, out_col);
    }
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
