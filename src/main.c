#include <stdio.h>
#include <stdlib.h>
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
    Game game;
    game_init(&game);
    
    int player_choice = BLACK;
    int ai_player = WHITE;
    
    printf("=== 五子棋对战 ===\n");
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
        
        if (game.current_player == player_choice) {
            int row, col;
            printf("请输入行和列 (例如: 7 7): ");
            scanf("%d %d", &row, &col);
            
            if (!game_make_move(&game, row, col)) {
                if (game.status == GAME_FORBIDDEN_MOVE) {
                    printf("禁手！黑棋不能下在这里（三三、四四或长连禁手）。\n");
                    game.status = GAME_PLAYING;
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
        default:
            break;
    }
    
    return 0;
}
