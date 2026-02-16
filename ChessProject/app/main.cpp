#include <iostream>
#include "ChessBoard.h"
#include "ChessClock.h"

int main() {
    ChessBoard game;
    ChessClock clock(10); // 10 minute game

    bool isRunning = true;
    bool isWhitesTurn = true;


    std::cout << "\033[2J";
    game.render("10:00", "10:00");

    clock.start(isWhitesTurn);

    while (isRunning) {
        // Pass the clock to makeMove
        game.makeMove(clock, isWhitesTurn, isRunning);

        // Switch turns
        isWhitesTurn = !isWhitesTurn;
        clock.switchTurn();
    }
    return 0;
}