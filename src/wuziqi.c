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

typedef enum {
    PATTERN_EMPTY = 0,
    PATTERN_BLOCKED_THREE = 1,
    PATTERN_LIVE_THREE = 2,
    PATTERN_BLOCKED_FOUR = 3,
    PATTERN_LIVE_FOUR = 4,
    PATTERN_FIVE = 5
} PatternType;

static int analyze_line(Game *game, int row, int col, int player, int dx, int dy, 
                        PatternType *pattern_type, int *total_stones) {
    int stones[9] = {0};
    int center = 4;
    
    for (int i = -4; i <= 4; i++) {
        int r = row + i * dx;
        int c = col + i * dy;
        if (is_point_valid(game, r, c)) {
            stones[center + i] = game->board[r][c];
        } else {
            stones[center + i] = -1;
        }
    }
    
    stones[center] = player;
    
    int count = 1;
    int left_blocked = 0, right_blocked = 0;
    int left_empty = 0, right_empty = 0;
    
    int i = center - 1;
    while (i >= 0 && stones[i] == player) {
        count++;
        i--;
    }
    if (i >= 0) {
        if (stones[i] == EMPTY) {
            left_empty = 1;
        } else {
            left_blocked = 1;
        }
    } else {
        left_blocked = 1;
    }
    
    i = center + 1;
    while (i < 9 && stones[i] == player) {
        count++;
        i++;
    }
    if (i < 9) {
        if (stones[i] == EMPTY) {
            right_empty = 1;
        } else {
            right_blocked = 1;
        }
    } else {
        right_blocked = 1;
    }
    
    *total_stones = count;
    
    if (count >= 5) {
        *pattern_type = PATTERN_FIVE;
        return 1;
    }
    
    if (count == 4) {
        if (!left_blocked && !right_blocked) {
            *pattern_type = PATTERN_LIVE_FOUR;
        } else if (left_empty || right_empty) {
            *pattern_type = PATTERN_BLOCKED_FOUR;
        } else {
            *pattern_type = PATTERN_EMPTY;
        }
        return 1;
    }
    
    if (count == 3) {
        if (!left_blocked && !right_blocked) {
            int can_form_four = 0;
            int left2 = center - 4;
            int right2 = center + 4;
            if (is_point_valid(game, row - 4 * dx, col - 4 * dy)) {
                if (is_point_empty(game, row - 4 * dx, col - 4 * dy)) {
                    can_form_four = 1;
                }
            }
            if (is_point_valid(game, row + 4 * dx, col + 4 * dy)) {
                if (is_point_empty(game, row + 4 * dx, col + 4 * dy)) {
                    can_form_four = 1;
                }
            }
            *pattern_type = PATTERN_LIVE_THREE;
        } else if (left_empty || right_empty) {
            *pattern_type = PATTERN_BLOCKED_THREE;
        } else {
            *pattern_type = PATTERN_EMPTY;
        }
        return 1;
    }
    
    return 0;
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

int game_ai_move_easy(Game *game, int *out_row, int *out_col) {
    int ai_player = game->current_player;
    
    if (game->move_count == 0) {
        *out_row = BOARD_SIZE / 2;
        *out_col = BOARD_SIZE / 2;
        return 1;
    }
    
    int candidates[BOARD_SIZE * BOARD_SIZE][2];
    int candidate_count = 0;
    
    for (int row = 0; row < BOARD_SIZE; row++) {
        for (int col = 0; col < BOARD_SIZE; col++) {
            if (game->board[row][col] != EMPTY) continue;
            if (!has_neighbor(game, row, col)) continue;
            
            if (ai_player == BLACK && game_check_forbidden(game, row, col)) {
                continue;
            }
            
            candidates[candidate_count][0] = row;
            candidates[candidate_count][1] = col;
            candidate_count++;
        }
    }
    
    if (candidate_count == 0) {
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
    
    int best_score = -1;
    int best_idx = 0;
    
    for (int i = 0; i < candidate_count; i++) {
        int row = candidates[i][0];
        int col = candidates[i][1];
        int score = evaluate_position(game, row, col, ai_player);
        score = score / 2 + (rand() % (score / 4 + 10));
        
        if (score > best_score) {
            best_score = score;
            best_idx = i;
        }
    }
    
    *out_row = candidates[best_idx][0];
    *out_col = candidates[best_idx][1];
    return 1;
}

int game_ai_move_medium(Game *game, int *out_row, int *out_col) {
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
    
    int candidates[BOARD_SIZE * BOARD_SIZE][2];
    int candidate_count = 0;
    int candidate_scores[BOARD_SIZE * BOARD_SIZE];
    
    for (int row = 0; row < BOARD_SIZE; row++) {
        for (int col = 0; col < BOARD_SIZE; col++) {
            if (game->board[row][col] != EMPTY) continue;
            if (!has_neighbor(game, row, col)) continue;
            
            if (current_player == BLACK && game_check_forbidden(game, row, col)) {
                continue;
            }
            
            candidates[candidate_count][0] = row;
            candidates[candidate_count][1] = col;
            candidate_scores[candidate_count] = evaluate_position(game, row, col, current_player);
            candidate_count++;
        }
    }
    
    if (candidate_count == 0) {
        return evaluate_board(game, ai_player);
    }
    
    for (int i = 0; i < candidate_count - 1; i++) {
        for (int j = i + 1; j < candidate_count; j++) {
            if (candidate_scores[j] > candidate_scores[i]) {
                int temp_score = candidate_scores[i];
                candidate_scores[i] = candidate_scores[j];
                candidate_scores[j] = temp_score;
                
                int temp_r = candidates[i][0];
                int temp_c = candidates[i][1];
                candidates[i][0] = candidates[j][0];
                candidates[i][1] = candidates[j][1];
                candidates[j][0] = temp_r;
                candidates[j][1] = temp_c;
            }
        }
    }
    
    int max_consider = (depth == 2) ? 15 : 8;
    if (candidate_count > max_consider) {
        candidate_count = max_consider;
    }
    
    if (is_maximizing) {
        int max_eval = INT_MIN;
        for (int i = 0; i < candidate_count; i++) {
            int row = candidates[i][0];
            int col = candidates[i][1];
            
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
        for (int i = 0; i < candidate_count; i++) {
            int row = candidates[i][0];
            int col = candidates[i][1];
            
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
    
    if (game->move_count == 0) {
        *out_row = BOARD_SIZE / 2;
        *out_col = BOARD_SIZE / 2;
        return 1;
    }
    
    int best_row = BOARD_SIZE / 2;
    int best_col = BOARD_SIZE / 2;
    
    Game temp_game = *game;
    
    int depth = 3;
    if (game->move_count < 5) {
        depth = 2;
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
