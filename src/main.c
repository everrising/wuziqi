#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include "wuziqi.h"

void print_board(Game *game) {
    printf("    0  1  2  3  4  5  6  7  8  9 10 11 12 13 14\n");
    printf("   +------------------------------------------------+\n");
    for (int i = 0; i < BOARD_SIZE; i++) {
        printf("%2d |", i);
        for (int j = 0; j < BOARD_SIZE; j++) {
            char c = ' ';
            if (game->board[i][j] == BLACK) {
                c = 'X';
            } else if (game->board[i][j] == WHITE) {
                c = 'O';
            }
            if (game->last_move_row == i && game->last_move_col == j) {
                printf("[%c]", c);
            } else {
                printf(" %c ", c);
            }
        }
        printf("|\n");
    }
    printf("   +------------------------------------------------+\n");
}

int main() {
    srand(time(NULL));
    
    Game game;
    game_init(&game);
    
    int player_choice = BLACK;
    int ai_player = WHITE;
    int difficulty_choice = DIFFICULTY_MEDIUM;
    
    printf("=== 五子棋对战 ===\n");
    printf("\n");
    printf("黑棋禁手规则说明：\n");
    printf("  1. 三三禁手：一着棋同时形成两个或更多活三\n");
    printf("     - 活三：两端都未被堵住的三，可以发展成活四\n");
    printf("     - 如果一端被对手或边界堵住，则不是活三\n");
    printf("     - 跳活三（如X_X）两端都为空时也属于活三\n");
    printf("  2. 四四禁手：一着棋同时形成两个或更多四（活四或冲四）\n");
    printf("  3. 长连禁手：形成超过五颗棋子的连续连线\n");
    printf("\n");
    printf("注意：如果黑棋落子同时形成五连和禁手（长连除外），则五连获胜，禁手无效。\n");
    printf("      但长连禁手是例外，长连本身就是禁手，即使形成五连也无效。\n");
    printf("\n");
    
    printf("=== 难度选择 ===\n");
    printf("  1. 简单：\n");
    printf("     - 技术：随机落子为主，偶尔防守\n");
    printf("     - 特点：经常会错过直接获胜的机会\n");
    printf("     - 适合：新手练习\n");
    printf("\n");
    printf("  2. 中等：\n");
    printf("     - 技术：位置评估 + 模式识别\n");
    printf("     - 特点：不会错过直接获胜和防守机会\n");
    printf("     - 适合：有一定基础的玩家\n");
    printf("\n");
    printf("  3. 困难：\n");
    printf("     - 技术：极小极大搜索 + Alpha-Beta剪枝\n");
    printf("     - 特点：会前瞻思考2-3步，有一定策略性\n");
    printf("     - 适合：追求挑战的玩家\n");
    printf("\n");
    printf("选择难度 (1-3, 默认2): ");
    scanf("%d", &difficulty_choice);
    
    if (difficulty_choice < 1 || difficulty_choice > 3) {
        difficulty_choice = DIFFICULTY_MEDIUM;
    }
    
    game_set_difficulty((DifficultyLevel)difficulty_choice);
    printf("\n已选择难度: %s\n", game_get_difficulty_name((DifficultyLevel)difficulty_choice));
    printf("\n");
    
    printf("选择你的棋子 (1: 黑棋, 2: 白棋): ");
    scanf("%d", &player_choice);
    
    if (player_choice == WHITE) {
        ai_player = BLACK;
        int ai_row, ai_col;
        game_ai_move(&game, &ai_row, &ai_col);
        game_make_move(&game, ai_row, ai_col);
        printf("AI 下在 (%d, %d)\n", ai_row, ai_col);
    }
    
    while (game.status == GAME_PLAYING) {
        print_board(&game);
        printf("当前玩家: %s\n", game.current_player == BLACK ? "黑棋(X)" : "白棋(O)");
        if (game.current_player == BLACK) {
            printf("提示：黑棋有禁手限制（三三、四四、长连）\n");
        }
        
        if (game.current_player == player_choice) {
            int row, col;
            printf("请输入行和列 (例如: 7 7): ");
            scanf("%d %d", &row, &col);
            
            if (!game_make_move(&game, row, col)) {
                if (game.status == GAME_FORBIDDEN_MOVE) {
                    printf("\n*** 禁手！黑棋不能下在这里 ***\n");
                    printf("禁手类型: %s\n", game_get_forbidden_name(game.forbidden_type));
                    
                    switch (game.forbidden_type) {
                        case FORBIDDEN_DOUBLE_THREE:
                            printf("原因：一着棋同时形成两个或更多活三\n");
                            printf("说明：活三是指两端都未被堵住的三，可以发展成活四\n");
                            printf("      如果一端被对手或边界堵住，则不是活三\n");
                            break;
                        case FORBIDDEN_DOUBLE_FOUR:
                            printf("原因：一着棋同时形成两个或更多四\n");
                            printf("说明：四包括活四（两端空）和冲四（一端空或被阻挡）\n");
                            break;
                        case FORBIDDEN_LONG_CHAIN:
                            printf("原因：形成了超过五颗棋子的连续连线\n");
                            printf("说明：长连禁手是唯一即使形成五连也无效的禁手\n");
                            break;
                        default:
                            break;
                    }
                    printf("******************************\n\n");
                    game.status = GAME_PLAYING;
                    game.forbidden_type = FORBIDDEN_NONE;
                } else {
                    printf("无效的位置！请重试。\n");
                }
                continue;
            }
        } else {
            int ai_row, ai_col;
            game_ai_move(&game, &ai_row, &ai_col);
            game_make_move(&game, ai_row, ai_col);
            printf("AI 下在 (%d, %d)\n", ai_row, ai_col);
        }
    }
    
    print_board(&game);
    
    switch (game.status) {
        case GAME_BLACK_WIN:
            printf("黑棋获胜！\n");
            break;
        case GAME_WHITE_WIN:
            printf("白棋获胜！\n");
            break;
        case GAME_DRAW:
            printf("平局！\n");
            break;
        case GAME_FORBIDDEN_MOVE:
            printf("黑棋因禁手判负！\n");
            printf("禁手类型: %s\n", game_get_forbidden_name(game.forbidden_type));
            break;
        default:
            break;
    }
    
    return 0;
}
