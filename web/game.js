const BOARD_SIZE = 15;
const EMPTY = 0;
const BLACK = 1;
const WHITE = 2;
const WIN_COUNT = 5;
const CELL_SIZE = 38;
const PADDING = 20;

const GAME_PLAYING = 0;
const GAME_BLACK_WIN = 1;
const GAME_WHITE_WIN = 2;
const GAME_DRAW = 3;
const GAME_FORBIDDEN_MOVE = 4;

const FORBIDDEN_NONE = 0;
const FORBIDDEN_DOUBLE_THREE = 1;
const FORBIDDEN_DOUBLE_FOUR = 2;
const FORBIDDEN_LONG_CHAIN = 3;

const directions = [
    [0, 1],
    [1, 0],
    [1, 1],
    [1, -1]
];

const forbiddenNames = {
    [FORBIDDEN_NONE]: "无禁手",
    [FORBIDDEN_DOUBLE_THREE]: "三三禁手",
    [FORBIDDEN_DOUBLE_FOUR]: "四四禁手",
    [FORBIDDEN_LONG_CHAIN]: "长连禁手"
};

const forbiddenDescriptions = {
    [FORBIDDEN_DOUBLE_THREE]: "一着棋同时形成两个或更多活三（包括连活三和跳活三）",
    [FORBIDDEN_DOUBLE_FOUR]: "一着棋同时形成两个或更多四（包括活四和冲四）",
    [FORBIDDEN_LONG_CHAIN]: "形成了超过五颗棋子的连续连线"
};

let game = {
    board: [],
    currentPlayer: BLACK,
    status: GAME_PLAYING,
    forbiddenType: FORBIDDEN_NONE,
    lastMoveRow: -1,
    lastMoveCol: -1,
    moveCount: 0,
    playerChoice: BLACK,
    aiPlayer: WHITE
};

let canvas, ctx;

function initGame() {
    game.board = [];
    for (let i = 0; i < BOARD_SIZE; i++) {
        game.board[i] = [];
        for (let j = 0; j < BOARD_SIZE; j++) {
            game.board[i][j] = EMPTY;
        }
    }
    game.currentPlayer = BLACK;
    game.status = GAME_PLAYING;
    game.forbiddenType = FORBIDDEN_NONE;
    game.lastMoveRow = -1;
    game.lastMoveCol = -1;
    game.moveCount = 0;
}

function isPointEmpty(row, col) {
    return row >= 0 && row < BOARD_SIZE && col >= 0 && col < BOARD_SIZE && game.board[row][col] === EMPTY;
}

function isPointOpponent(row, col, player) {
    const opponent = (player === BLACK) ? WHITE : BLACK;
    return row >= 0 && row < BOARD_SIZE && col >= 0 && col < BOARD_SIZE && game.board[row][col] === opponent;
}

function isPointValid(row, col) {
    return row >= 0 && row < BOARD_SIZE && col >= 0 && col < BOARD_SIZE;
}

function drawBoard() {
    ctx.clearRect(0, 0, canvas.width, canvas.height);
    
    ctx.fillStyle = '#DEB887';
    ctx.fillRect(0, 0, canvas.width, canvas.height);
    
    ctx.strokeStyle = '#8B4513';
    ctx.lineWidth = 1;
    
    for (let i = 0; i < BOARD_SIZE; i++) {
        ctx.beginPath();
        ctx.moveTo(PADDING, PADDING + i * CELL_SIZE);
        ctx.lineTo(PADDING + (BOARD_SIZE - 1) * CELL_SIZE, PADDING + i * CELL_SIZE);
        ctx.stroke();
        
        ctx.beginPath();
        ctx.moveTo(PADDING + i * CELL_SIZE, PADDING);
        ctx.lineTo(PADDING + i * CELL_SIZE, PADDING + (BOARD_SIZE - 1) * CELL_SIZE);
        ctx.stroke();
    }
    
    const starPoints = [
        [3, 3], [3, 11], [7, 7], [11, 3], [11, 11],
        [3, 7], [7, 3], [7, 11], [11, 7]
    ];
    
    ctx.fillStyle = '#8B4513';
    for (let point of starPoints) {
        const x = PADDING + point[1] * CELL_SIZE;
        const y = PADDING + point[0] * CELL_SIZE;
        ctx.beginPath();
        ctx.arc(x, y, 4, 0, Math.PI * 2);
        ctx.fill();
    }
    
    for (let i = 0; i < BOARD_SIZE; i++) {
        for (let j = 0; j < BOARD_SIZE; j++) {
            if (game.board[i][j] !== EMPTY) {
                drawStone(i, j, game.board[i][j]);
            }
        }
    }
    
    if (game.lastMoveRow >= 0 && game.lastMoveCol >= 0) {
        const x = PADDING + game.lastMoveCol * CELL_SIZE;
        const y = PADDING + game.lastMoveRow * CELL_SIZE;
        ctx.strokeStyle = '#ff0000';
        ctx.lineWidth = 2;
        ctx.beginPath();
        ctx.moveTo(x - 8, y - 8);
        ctx.lineTo(x + 8, y + 8);
        ctx.moveTo(x + 8, y - 8);
        ctx.lineTo(x - 8, y + 8);
        ctx.stroke();
    }
}

function drawStone(row, col, player) {
    const x = PADDING + col * CELL_SIZE;
    const y = PADDING + row * CELL_SIZE;
    const radius = CELL_SIZE / 2 - 2;
    
    const gradient = ctx.createRadialGradient(x - 3, y - 3, radius * 0.1, x, y, radius);
    
    if (player === BLACK) {
        gradient.addColorStop(0, '#666');
        gradient.addColorStop(1, '#111');
        ctx.fillStyle = gradient;
        ctx.beginPath();
        ctx.arc(x, y, radius, 0, Math.PI * 2);
        ctx.fill();
        
        ctx.beginPath();
        ctx.arc(x - 3, y - 3, radius * 0.3, 0, Math.PI * 2);
        ctx.fillStyle = 'rgba(255, 255, 255, 0.1)';
        ctx.fill();
    } else {
        gradient.addColorStop(0, '#fff');
        gradient.addColorStop(1, '#ccc');
        ctx.fillStyle = gradient;
        ctx.beginPath();
        ctx.arc(x, y, radius, 0, Math.PI * 2);
        ctx.fill();
        
        ctx.strokeStyle = '#aaa';
        ctx.lineWidth = 1;
        ctx.stroke();
    }
}

function countConsecutive(row, col, player, dx, dy) {
    let count = 0;
    let r = row + dx;
    let c = col + dy;
    
    while (r >= 0 && r < BOARD_SIZE && c >= 0 && c < BOARD_SIZE && game.board[r][c] === player) {
        count++;
        r += dx;
        c += dy;
    }
    
    r = row - dx;
    c = col - dy;
    while (r >= 0 && r < BOARD_SIZE && c >= 0 && c < BOARD_SIZE && game.board[r][c] === player) {
        count++;
        r -= dx;
        c -= dy;
    }
    
    return count + 1;
}

function checkWin(row, col) {
    const player = game.board[row][col];
    if (player === EMPTY) return false;
    
    for (let d = 0; d < 4; d++) {
        const count = countConsecutive(row, col, player, directions[d][0], directions[d][1]);
        if (count >= WIN_COUNT) {
            return true;
        }
    }
    return false;
}

function checkPattern(row, col, player, dx, dy) {
    let count = 1;
    let openEnds = 0;
    
    let r = row + dx;
    let c = col + dy;
    while (isPointValid(r, c) && game.board[r][c] === player) {
        count++;
        r += dx;
        c += dy;
    }
    if (isPointEmpty(r, c)) {
        openEnds++;
    }
    
    r = row - dx;
    c = col - dy;
    while (isPointValid(r, c) && game.board[r][c] === player) {
        count++;
        r -= dx;
        c -= dy;
    }
    if (isPointEmpty(r, c)) {
        openEnds++;
    }
    
    return { count, isOpen: openEnds === 2, isHalfOpen: openEnds === 1 };
}

function checkJumpThree(row, col, player, dx, dy) {
    let r1, c1, r2, c2;
    
    r1 = row + dx;
    c1 = col + dy;
    r2 = row + 2 * dx;
    c2 = col + 2 * dy;
    if (isPointValid(r2, c2) && 
        game.board[r1][c1] === EMPTY && 
        game.board[r2][c2] === player) {
        let leftEmpty = isPointEmpty(row - dx, col - dy);
        let rightEmpty = false;
        let rr = r2 + dx;
        let cc = c2 + dy;
        if (isPointValid(rr, cc)) {
            if (game.board[rr][cc] === player) {
                return false;
            }
            rightEmpty = isPointEmpty(rr, cc);
        }
        if (leftEmpty && rightEmpty) {
            let totalCount = 3;
            let lr = row - dx;
            let lc = col - dy;
            while (isPointValid(lr, lc) && game.board[lr][lc] === player) {
                totalCount++;
                lr -= dx;
                lc -= dy;
            }
            rr = r2 + dx;
            cc = c2 + dy;
            while (isPointValid(rr, cc) && game.board[rr][cc] === player) {
                totalCount++;
                rr += dx;
                cc += dy;
            }
            if (totalCount === 3) {
                return true;
            }
        }
    }
    
    r1 = row - dx;
    c1 = col - dy;
    r2 = row - 2 * dx;
    c2 = col - 2 * dy;
    if (isPointValid(r2, c2) && 
        game.board[r1][c1] === EMPTY && 
        game.board[r2][c2] === player) {
        let rightEmpty = isPointEmpty(row + dx, col + dy);
        let leftEmpty = false;
        let lr = r2 - dx;
        let lc = c2 - dy;
        if (isPointValid(lr, lc)) {
            if (game.board[lr][lc] === player) {
                return false;
            }
            leftEmpty = isPointEmpty(lr, lc);
        }
        if (leftEmpty && rightEmpty) {
            let totalCount = 3;
            let rr = row + dx;
            let cc = col + dy;
            while (isPointValid(rr, cc) && game.board[rr][cc] === player) {
                totalCount++;
                rr += dx;
                cc += dy;
            }
            lr = r2 - dx;
            lc = c2 - dy;
            while (isPointValid(lr, lc) && game.board[lr][lc] === player) {
                totalCount++;
                lr -= dx;
                lc -= dy;
            }
            if (totalCount === 3) {
                return true;
            }
        }
    }
    
    return false;
}

function isLiveThree(row, col, player, directionIndex) {
    const dx = directions[directionIndex][0];
    const dy = directions[directionIndex][1];
    
    let isOpen, isHalfOpen;
    const pattern = checkPattern(row, col, player, dx, dy);
    isOpen = pattern.isOpen;
    isHalfOpen = pattern.isHalfOpen;
    
    if (pattern.count === 3 && isOpen) {
        let r1 = row + dx;
        let c1 = col + dy;
        let countForward = 1;
        while (isPointValid(r1, c1) && game.board[r1][c1] === player) {
            countForward++;
            r1 += dx;
            c1 += dy;
        }
        
        let r2 = row - dx;
        let c2 = col - dy;
        let countBackward = 1;
        while (isPointValid(r2, c2) && game.board[r2][c2] === player) {
            countBackward++;
            r2 -= dx;
            c2 -= dy;
        }
        
        if (countForward <= 3 && countBackward <= 3 && pattern.count === 3) {
            return true;
        }
    }
    
    if (checkJumpThree(row, col, player, dx, dy)) {
        return true;
    }
    
    return false;
}

function countLiveThrees(row, col, player) {
    let count = 0;
    for (let d = 0; d < 4; d++) {
        if (isLiveThree(row, col, player, d)) {
            count++;
        }
    }
    return count;
}

function isOpenFour(row, col, player, dx, dy) {
    const pattern = checkPattern(row, col, player, dx, dy);
    
    if (pattern.count === 4 && pattern.isOpen) {
        return true;
    }
    return false;
}

function isFour(row, col, player, dx, dy) {
    const pattern = checkPattern(row, col, player, dx, dy);
    
    if (pattern.count === 4 && (pattern.isOpen || pattern.isHalfOpen)) {
        return true;
    }
    
    if (pattern.count === 3) {
        let r = row + dx;
        let c = col + dy;
        while (isPointValid(r, c) && game.board[r][c] === player) {
            r += dx;
            c += dy;
        }
        if (isPointEmpty(r, c)) {
            r += dx;
            c += dy;
            if (isPointValid(r, c) && game.board[r][c] === player) {
                r = row - dx;
                c = col - dy;
                while (isPointValid(r, c) && game.board[r][c] === player) {
                    r -= dx;
                    c -= dy;
                }
                if (isPointEmpty(r, c) || isPointOpponent(r, c, player) || !isPointValid(r, c)) {
                    return true;
                }
            }
        }
        
        r = row - dx;
        c = col - dy;
        while (isPointValid(r, c) && game.board[r][c] === player) {
            r -= dx;
            c -= dy;
        }
        if (isPointEmpty(r, c)) {
            r -= dx;
            c -= dy;
            if (isPointValid(r, c) && game.board[r][c] === player) {
                r = row + dx;
                c = col + dy;
                while (isPointValid(r, c) && game.board[r][c] === player) {
                    r += dx;
                    c += dy;
                }
                if (isPointEmpty(r, c) || isPointOpponent(r, c, player) || !isPointValid(r, c)) {
                    return true;
                }
            }
        }
    }
    
    return false;
}

function countFours(row, col, player) {
    let count = 0;
    for (let d = 0; d < 4; d++) {
        if (isFour(row, col, player, directions[d][0], directions[d][1])) {
            count++;
        }
    }
    return count;
}

function countOpenFours(row, col, player) {
    let count = 0;
    for (let d = 0; d < 4; d++) {
        if (isOpenFour(row, col, player, directions[d][0], directions[d][1])) {
            count++;
        }
    }
    return count;
}

function checkLongChain(row, col, player) {
    for (let d = 0; d < 4; d++) {
        const count = countConsecutive(row, col, player, directions[d][0], directions[d][1]);
        if (count > WIN_COUNT) {
            return true;
        }
    }
    return false;
}

function checkForbiddenDetail(row, col) {
    if (game.currentPlayer !== BLACK) {
        return FORBIDDEN_NONE;
    }
    
    game.board[row][col] = BLACK;
    
    let forbidden = FORBIDDEN_NONE;
    
    if (checkLongChain(row, col, BLACK)) {
        forbidden = FORBIDDEN_LONG_CHAIN;
    }
    
    const fours = countFours(row, col, BLACK);
    if (fours >= 2) {
        forbidden = FORBIDDEN_DOUBLE_FOUR;
    }
    
    const threes = countLiveThrees(row, col, BLACK);
    if (threes >= 2) {
        forbidden = FORBIDDEN_DOUBLE_THREE;
    }
    
    const hasWon = checkWin(row, col);
    if (hasWon) {
        const isLong = checkLongChain(row, col, BLACK);
        if (isLong) {
            game.board[row][col] = EMPTY;
            return FORBIDDEN_LONG_CHAIN;
        }
        game.board[row][col] = EMPTY;
        return FORBIDDEN_NONE;
    }
    
    game.board[row][col] = EMPTY;
    return forbidden;
}

function checkForbidden(row, col) {
    return checkForbiddenDetail(row, col) !== FORBIDDEN_NONE;
}

function isValidMove(row, col) {
    if (row < 0 || row >= BOARD_SIZE || col < 0 || col >= BOARD_SIZE) {
        return false;
    }
    if (game.board[row][col] !== EMPTY) {
        return false;
    }
    if (game.status !== GAME_PLAYING) {
        return false;
    }
    return true;
}

function makeMove(row, col) {
    if (!isValidMove(row, col)) {
        return false;
    }
    
    const forbiddenType = checkForbiddenDetail(row, col);
    if (forbiddenType !== FORBIDDEN_NONE) {
        const message = `禁手！${forbiddenNames[forbiddenType]}\n${forbiddenDescriptions[forbiddenType]}`;
        showDetailedMessage(forbiddenNames[forbiddenType], forbiddenDescriptions[forbiddenType]);
        game.forbiddenType = forbiddenType;
        return false;
    }
    
    game.board[row][col] = game.currentPlayer;
    game.lastMoveRow = row;
    game.lastMoveCol = col;
    game.moveCount++;
    
    drawBoard();
    
    if (checkWin(row, col)) {
        game.status = (game.currentPlayer === BLACK) ? GAME_BLACK_WIN : GAME_WHITE_WIN;
        showGameOver();
        return true;
    }
    
    if (game.moveCount >= BOARD_SIZE * BOARD_SIZE) {
        game.status = GAME_DRAW;
        showGameOver();
        return true;
    }
    
    game.currentPlayer = (game.currentPlayer === BLACK) ? WHITE : BLACK;
    updatePlayerDisplay();
    
    return true;
}

function showDetailedMessage(title, description) {
    const messageEl = document.getElementById('message');
    messageEl.innerHTML = `<strong>${title}</strong><br><span style="font-size: 0.9em;">${description}</span>`;
    messageEl.classList.add('show');
    
    setTimeout(() => {
        messageEl.classList.remove('show');
    }, 5000);
}

function hasNeighbor(row, col) {
    for (let dr = -2; dr <= 2; dr++) {
        for (let dc = -2; dc <= 2; dc++) {
            if (dr === 0 && dc === 0) continue;
            const r = row + dr;
            const c = col + dc;
            if (r >= 0 && r < BOARD_SIZE && c >= 0 && c < BOARD_SIZE) {
                if (game.board[r][c] !== EMPTY) {
                    return true;
                }
            }
        }
    }
    return false;
}

function evaluatePosition(row, col, player) {
    let score = 0;
    const opponent = (player === BLACK) ? WHITE : BLACK;
    
    game.board[row][col] = player;
    
    for (let d = 0; d < 4; d++) {
        const pattern = checkPattern(row, col, player, directions[d][0], directions[d][1]);
        
        if (pattern.count >= 5) {
            score += 100000;
        } else if (pattern.count === 4) {
            if (pattern.isOpen) {
                score += 10000;
            } else if (pattern.isHalfOpen) {
                score += 1000;
            }
        } else if (pattern.count === 3) {
            if (pattern.isOpen) {
                score += 1000;
            } else if (pattern.isHalfOpen) {
                score += 100;
            }
        } else if (pattern.count === 2) {
            if (pattern.isOpen) {
                score += 100;
            } else if (pattern.isHalfOpen) {
                score += 10;
            }
        }
        
        if (isLiveThree(row, col, player, d)) {
            score += 1000;
        }
    }
    
    game.board[row][col] = EMPTY;
    
    game.board[row][col] = opponent;
    for (let d = 0; d < 4; d++) {
        const pattern = checkPattern(row, col, opponent, directions[d][0], directions[d][1]);
        
        if (pattern.count >= 5) {
            score += 50000;
        } else if (pattern.count === 4) {
            if (pattern.isOpen) {
                score += 5000;
            } else if (pattern.isHalfOpen) {
                score += 500;
            }
        } else if (pattern.count === 3) {
            if (pattern.isOpen) {
                score += 500;
            } else if (pattern.isHalfOpen) {
                score += 50;
            }
        }
    }
    game.board[row][col] = EMPTY;
    
    return score;
}

function aiMove() {
    let bestScore = -1;
    let bestRow = Math.floor(BOARD_SIZE / 2);
    let bestCol = Math.floor(BOARD_SIZE / 2);
    const aiPlayer = game.currentPlayer;
    
    if (game.moveCount === 0) {
        return { row: Math.floor(BOARD_SIZE / 2), col: Math.floor(BOARD_SIZE / 2) };
    }
    
    for (let row = 0; row < BOARD_SIZE; row++) {
        for (let col = 0; col < BOARD_SIZE; col++) {
            if (game.board[row][col] !== EMPTY) continue;
            if (!hasNeighbor(row, col)) continue;
            
            if (aiPlayer === BLACK) {
                game.board[row][col] = BLACK;
                const isForbidden = checkForbidden(row, col);
                game.board[row][col] = EMPTY;
                if (isForbidden) continue;
            }
            
            const score = evaluatePosition(row, col, aiPlayer);
            
            if (score > bestScore) {
                bestScore = score;
                bestRow = row;
                bestCol = col;
            }
        }
    }
    
    if (bestScore === -1) {
        for (let row = 0; row < BOARD_SIZE; row++) {
            for (let col = 0; col < BOARD_SIZE; col++) {
                if (game.board[row][col] === EMPTY) {
                    return { row, col };
                }
            }
        }
    }
    
    return { row: bestRow, col: bestCol };
}

function handleClick(event) {
    if (game.status !== GAME_PLAYING) return;
    if (game.currentPlayer !== game.playerChoice) return;
    
    const rect = canvas.getBoundingClientRect();
    const x = event.clientX - rect.left;
    const y = event.clientY - rect.top;
    
    const col = Math.round((x - PADDING) / CELL_SIZE);
    const row = Math.round((y - PADDING) / CELL_SIZE);
    
    if (makeMove(row, col)) {
        if (game.status === GAME_PLAYING && game.currentPlayer === game.aiPlayer) {
            document.getElementById('statusText').textContent = 'AI正在思考...';
            setTimeout(() => {
                const move = aiMove();
                makeMove(move.row, move.col);
                if (game.status === GAME_PLAYING) {
                    document.getElementById('statusText').textContent = '点击棋盘交叉点落子';
                }
            }, 500);
        }
    }
}

function updatePlayerDisplay() {
    const playerDisplay = document.getElementById('currentPlayer');
    const playerText = document.getElementById('playerText');
    
    playerDisplay.className = 'current-player ' + (game.currentPlayer === BLACK ? 'black' : 'white');
    playerText.textContent = '当前：' + (game.currentPlayer === BLACK ? '黑棋' : '白棋');
    
    const statusText = document.getElementById('statusText');
    if (game.currentPlayer === BLACK) {
        statusText.textContent = '点击棋盘交叉点落子（黑棋有禁手限制）';
    } else {
        statusText.textContent = '点击棋盘交叉点落子';
    }
}

function showMessage(text) {
    const messageEl = document.getElementById('message');
    messageEl.textContent = text;
    messageEl.classList.add('show');
    
    setTimeout(() => {
        messageEl.classList.remove('show');
    }, 3000);
}

function showGameOver() {
    const gameOverEl = document.getElementById('gameOver');
    const contentEl = document.getElementById('gameOverContent');
    const winnerText = document.getElementById('winnerText');
    
    contentEl.className = 'game-over-content';
    
    if (game.status === GAME_BLACK_WIN) {
        winnerText.textContent = '黑棋获胜！';
        contentEl.classList.add('black-win');
    } else if (game.status === GAME_WHITE_WIN) {
        winnerText.textContent = '白棋获胜！';
        contentEl.classList.add('white-win');
    } else if (game.status === GAME_DRAW) {
        winnerText.textContent = '平局！';
        contentEl.classList.add('draw');
    }
    
    gameOverEl.classList.add('show');
}

function startGame(choice) {
    game.playerChoice = (choice === 'black') ? BLACK : WHITE;
    game.aiPlayer = (choice === 'black') ? WHITE : BLACK;
    
    initGame();
    
    document.getElementById('gameSetup').style.display = 'none';
    document.getElementById('gameArea').style.display = 'block';
    document.getElementById('gameOver').classList.remove('show');
    
    updatePlayerDisplay();
    document.getElementById('statusText').textContent = '点击棋盘交叉点落子';
    
    drawBoard();
    
    if (game.playerChoice === WHITE) {
        document.getElementById('statusText').textContent = 'AI正在思考...';
        setTimeout(() => {
            const move = aiMove();
            makeMove(move.row, move.col);
            document.getElementById('statusText').textContent = '点击棋盘交叉点落子';
        }, 500);
    }
}

function restartGame() {
    initGame();
    document.getElementById('gameOver').classList.remove('show');
    updatePlayerDisplay();
    document.getElementById('statusText').textContent = '点击棋盘交叉点落子';
    drawBoard();
    
    if (game.playerChoice === WHITE) {
        document.getElementById('statusText').textContent = 'AI正在思考...';
        setTimeout(() => {
            const move = aiMove();
            makeMove(move.row, move.col);
            document.getElementById('statusText').textContent = '点击棋盘交叉点落子';
        }, 500);
    }
}

function newGame() {
    document.getElementById('gameSetup').style.display = 'block';
    document.getElementById('gameArea').style.display = 'none';
    document.getElementById('gameOver').classList.remove('show');
}

window.onload = function() {
    canvas = document.getElementById('boardCanvas');
    ctx = canvas.getContext('2d');
    canvas.addEventListener('click', handleClick);
};
