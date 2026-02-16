#include "ChessBoard.h"
#include "ChessClock.h"
#include "ConsoleUtils.h"
#include <iostream>
#include <cmath>
#include <thread>
#include <chrono>
#include <atomic>
#include <future>


// ---------------------------------------------------------
// Constructor & Initialization
// ---------------------------------------------------------

// Initializes the board with the standard chess setup.
ChessBoard::ChessBoard() {
    setTop();
    setMiddle();
    setBottom();
}

// Sets up Black's pieces (Rows 0-1).
void ChessBoard::setTop() {
    for (int col = 0; col < 8; col++) this->board[1][col] = Piece::Pawn | Piece::Black;
    this->board[0][0] = this->board[0][7] = Piece::Rook | Piece::Black;
    this->board[0][1] = this->board[0][6] = Piece::Knight | Piece::Black;
    this->board[0][2] = this->board[0][5] = Piece::Bishop | Piece::Black;
    this->board[0][3] = Piece::Queen | Piece::Black;
    this->board[0][4] = Piece::King | Piece::Black;
}

// Sets up White's pieces (Rows 6-7).
void ChessBoard::setBottom() {
    for (int col = 0; col < 8; col++) this->board[6][col] = Piece::Pawn | Piece::White;
    this->board[7][0] = this->board[7][7] = Piece::Rook | Piece::White;
    this->board[7][1] = this->board[7][6] = Piece::Knight | Piece::White;
    this->board[7][2] = this->board[7][5] = Piece::Bishop | Piece::White;
    this->board[7][3] = Piece::Queen | Piece::White;
    this->board[7][4] = Piece::King | Piece::White;
}

// Clears the middle rows (2-5).
void ChessBoard::setMiddle() {
    for (int row = 2; row < 6; row++)
        for (int col = 0; col < 8; col++)
            this->board[row][col] = Piece::None;
}

// ---------------------------------------------------------
// Input & Validation Helpers
// ---------------------------------------------------------

// Parses algebraic notation (e.g., "e2") into array indices.
bool ChessBoard::checkFormat(const std::string& pos, int& row, int& col) const {
    if (pos.size() == 2 && (pos[0] >= 'a' && pos[0] <= 'h') && (pos[1] >= '1' && pos[1] <= '8')) {
        col = pos[0] - 'a';
        row = 8 - (pos[1] - '0');
        return true;
    }
    return false;
}

// Verifies if the piece at the given location matches the current player's color.
bool ChessBoard::checkColor(bool isWhitesTurn, uint8_t piece) const {
    return isWhitesTurn == ((piece & colorMask) == whiteMask);
}

// Locates the King for a specific color to check for check/checkmate.
void ChessBoard::findKing(uint8_t color, int& r, int& c) const {
    for (int i = 0; i < 8; i++) {
        for (int j = 0; j < 8; j++) {
            if ((board[i][j] & typeMask) == Piece::King && (board[i][j] & colorMask) == color) {
                r = i; c = j; return;
            }
        }
    }
    r = -1; c = -1;
}

// Determines if a specific square is under attack by any piece of the specified color.
bool ChessBoard::isSquareAttacked(int r, int c, uint8_t attackerColor) const {
    // Knight
    int knightMoves[8][2] = { {-2,-1}, {-2,1}, {-1,-2}, {-1,2}, {1,-2}, {1,2}, {2,-1}, {2,1} };
    for (auto& move : knightMoves) {
        int nr = r + move[0];
        int nc = c + move[1];
        if (nr >= 0 && nr < 8 && nc >= 0 && nc < 8) {
            uint8_t p = board[nr][nc];
            if ((p & typeMask) == Piece::Knight && (p & colorMask) == attackerColor) return true;
        }
    }

    // Rook/Queen
    int straightDirs[4][2] = { {-1,0}, {1,0}, {0,-1}, {0,1} };
    for (auto& dir : straightDirs) {
        for (int dist = 1; dist < 8; dist++) {
            int nr = r + (dir[0] * dist);
            int nc = c + (dir[1] * dist);
            if (nr < 0 || nr >= 8 || nc < 0 || nc >= 8) break;
            uint8_t p = board[nr][nc];
            if (p != Piece::None) {
                if ((p & colorMask) == attackerColor &&
                    ((p & typeMask) == Piece::Rook || (p & typeMask) == Piece::Queen)) return true;
                break;
            }
        }
    }

    // Bishop/Queen
    int diagDirs[4][2] = { {-1,-1}, {-1,1}, {1,-1}, {1,1} };
    for (auto& dir : diagDirs) {
        for (int dist = 1; dist < 8; dist++) {
            int nr = r + (dir[0] * dist);
            int nc = c + (dir[1] * dist);
            if (nr < 0 || nr >= 8 || nc < 0 || nc >= 8) break;
            uint8_t p = board[nr][nc];
            if (p != Piece::None) {
                if ((p & colorMask) == attackerColor &&
                    ((p & typeMask) == Piece::Bishop || (p & typeMask) == Piece::Queen)) return true;
                break;
            }
        }
    }

    // Pawn
    int pawnRowDir = (attackerColor == Piece::White) ? 1 : -1; // Invert check direction
    int pawnAttacks[2][2] = { {pawnRowDir, -1}, {pawnRowDir, 1} };
    for (auto& attack : pawnAttacks) {
        int nr = r + attack[0];
        int nc = c + attack[1];
        if (nr >= 0 && nr < 8 && nc >= 0 && nc < 8) {
            uint8_t p = board[nr][nc];
            if ((p & typeMask) == Piece::Pawn && (p & colorMask) == attackerColor) return true;
        }
    }

    // King Attacks
    int kingMoves[8][2] = { {-1,-1}, {-1,0}, {-1,1}, {0,-1}, {0,1}, {1,-1}, {1,0}, {1,1} };
    for (auto& move : kingMoves) {
        int nr = r + move[0];
        int nc = c + move[1];
        if (nr >= 0 && nr < 8 && nc >= 0 && nc < 8) {
            uint8_t p = board[nr][nc];
            if ((p & typeMask) == Piece::King && (p & colorMask) == attackerColor) return true;
        }
    }

    return false;
}

// Validates piece movement rules (geometry, path obstruction, capture rules).
bool ChessBoard::validateGeometry(int currR, int currC, int moveR, int moveC) const {
    uint8_t piece = board[currR][currC];
    if (piece == Piece::None) return false;
    uint8_t target = board[moveR][moveC];

    // Friendly fire check
    if (target != Piece::None) {
        if ((piece & colorMask) == (target & colorMask)) return false;
    }

    int rowDiff = moveR - currR;
    int colDiff = moveC - currC;
    int absRow = std::abs(rowDiff);
    int absCol = std::abs(colDiff);

    switch (piece & typeMask) {
    case Piece::Pawn: {
        int direction = (piece & Piece::White) ? -1 : 1;
        // normal
        if (colDiff == 0 && rowDiff == direction) return target == Piece::None;
        // first movement rule
        if (colDiff == 0 && rowDiff == 2 * direction) {
            int startRow = (piece & Piece::White) ? 6 : 1;
            if (currR == startRow && target == Piece::None && board[currR + direction][currC] == Piece::None) return true;
        }
        // capture
        if (absCol == 1 && rowDiff == direction) return target != Piece::None;
        return false;
    }
    case Piece::Knight:
        return (absRow == 2 && absCol == 1) || (absRow == 1 && absCol == 2);
    case Piece::King:
        return (absRow <= 1 && absCol <= 1);
    case Piece::Rook:
    case Piece::Bishop:
    case Piece::Queen: {
        bool isStraight = (currR == moveR || currC == moveC);
        bool isDiagonal = (absRow == absCol);
        uint8_t type = piece & typeMask;
        if (type == Piece::Rook && !isStraight) return false;
        if (type == Piece::Bishop && !isDiagonal) return false;
        if (type == Piece::Queen && !isStraight && !isDiagonal) return false;

        int rowStep = (rowDiff == 0) ? 0 : (rowDiff > 0 ? 1 : -1);
        int colStep = (colDiff == 0) ? 0 : (colDiff > 0 ? 1 : -1);
        int steps = std::max(absRow, absCol);
        for (int i = 1; i < steps; i++) {
            if (board[currR + (i * rowStep)][currC + (i * colStep)] != Piece::None) return false;
        }
        return true;
    }
    default: return false;
    }
}

// ---------------------------------------------------------
// Game Logic
// ---------------------------------------------------------

// Checks geometry and simulates the move to ensure the King is not left in check.
bool ChessBoard::isSafeMove(int currR, int currC, int moveR, int moveC) {

    if (!validateGeometry(currR, currC, moveR, moveC)) return false;

    uint8_t originalSource = board[currR][currC];
    uint8_t originalDest = board[moveR][moveC];

    board[moveR][moveC] = originalSource;
    board[currR][currC] = Piece::None;

    uint8_t myColor = originalSource & colorMask;
    uint8_t enemyColor = (myColor == Piece::White) ? Piece::Black : Piece::White;

    int kR, kC;
    findKing(myColor, kR, kC);
    bool inCheck = isSquareAttacked(kR, kC, enemyColor);

    board[currR][currC] = originalSource;
    board[moveR][moveC] = originalDest;

    return !inCheck;
}

// Brute-force check to see if the player has any valid move (for Checkmate/Stalemate detection).
bool ChessBoard::hasAnyLegalMoves(uint8_t color) {
    for (int r = 0; r < 8; r++) {
        for (int c = 0; c < 8; c++) {
            if ((board[r][c] & colorMask) == color) {
                // Try moving this piece to every square
                for (int tr = 0; tr < 8; tr++) {
                    for (int tc = 0; tc < 8; tc++) {
                        if (isSafeMove(r, c, tr, tc)) return true;
                    }
                }
            }
        }
    }
    return false;
}

// Analyzes the board state to return Check, Checkmate, Stalemate, or Playing.
GameState ChessBoard::getGameState(uint8_t playerColor) {
    int kR, kC;
    uint8_t enemyColor = (playerColor == Piece::White) ? Piece::Black : Piece::White;
    findKing(playerColor, kR, kC);

    bool inCheck = isSquareAttacked(kR, kC, enemyColor);
    bool hasMoves = hasAnyLegalMoves(playerColor);

    if (inCheck && !hasMoves) return GameState::Checkmate;
    if (inCheck) return GameState::Check;
    if (!hasMoves) return GameState::Stalemate;
    return GameState::Playing;
}

// ---------------------------------------------------------
// Rendering
// ---------------------------------------------------------

// Generates the string representation for a single piece (with color and highlighting).
std::string ChessBoard::getPieceString(uint8_t piece, bool highlight) const {
    std::string s;
    char c = '.';
    switch (piece & typeMask) {
    case Piece::Pawn:   c = 'P'; break;
    case Piece::Rook:   c = 'R'; break;
    case Piece::Bishop: c = 'B'; break;
    case Piece::Knight: c = 'N'; break;
    case Piece::Queen:  c = 'Q'; break;
    case Piece::King:   c = 'K'; break;
    }

    std::string_view colorCode;
    if (piece & Piece::White)      colorCode = Console::TXT_WHITE;
    else if (piece & Piece::Black) colorCode = Console::TXT_BLUE;
    else                           colorCode = Console::TXT_GRAY;

    s = (highlight ? std::string(Console::BG_HIGHLIGHT) : "") +
        std::string(colorCode) + c + std::string(Console::TXT_RESET) + " ";
    return s;
}

// Helper to format the list of captured pieces.
std::string ChessBoard::getCapturedListString(const std::array<std::uint8_t, 7>& captureList, uint8_t pieceColor) const {
    std::string s = "";
    for (int type = 1; type <= 5; type++) {
        int count = captureList[type];
        if (count > 0) {
            uint8_t pieceToRender = static_cast<uint8_t>(type | pieceColor);
            for (int i = 0; i < count; i++) s += getPieceString(pieceToRender) + " ";
        }
    }
    return s;
}

// Updates only the top clock line without redrawing the whole board.
void ChessBoard::renderClockOnly(const std::string& wTime, const std::string& bTime) const {
    std::cout << Console::SAVE_CURSOR
        << Console::HOME
        << "      WHITE (" << wTime << ")                      BLACK (" << bTime << ")      "
        << Console::CLEAR_LINE
        << Console::RESTORE_CURSOR
        << std::flush;
}

// Renders the full dual-board UI.
void ChessBoard::render(const std::string& wTime, const std::string& bTime, int selectedR, int selectedC, bool highlight) const {
    std::cout << Console::HOME;
    std::cout << "      WHITE (" << wTime << ")                      BLACK (" << bTime << ")\n\n";

    for (int i = 0; i < 8; i++) {
        // --- White Perspective ---
        int wRow = i;
        std::cout << Console::TXT_GRAY << (8 - wRow) << "   " << Console::TXT_RESET;

        for (int col = 0; col < 8; col++) {
            bool isSelected = (wRow == selectedR && col == selectedC && highlight);
            std::cout << getPieceString(this->board[wRow][col], isSelected) + "  ";
        }

        std::cout << "        ";

        // --- Black Perspective ---
        int bRow = 7 - i;
        std::cout << Console::TXT_GRAY << (8 - bRow) << "   " << Console::TXT_RESET;
        for (int col = 7; col >= 0; col--) {
            bool isSelected = (bRow == selectedR && col == selectedC && highlight);
            std::cout << getPieceString(this->board[bRow][col], isSelected) + "  ";
        }

        // --- Captured Pieces ---
        std::cout << "   ";
        if (i == 0) std::cout << "Taken by White: " << getCapturedListString(whitesTakenPieces, Piece::Black);
        if (i == 1) std::cout << "Taken by Black: " << getCapturedListString(blacksTakenPieces, Piece::White);

        std::cout << "\n\n";
    }

    // --- BOTTOM LABELS ---
    std::cout << Console::TXT_GRAY;
    std::cout << "\n    a   b   c   d   e   f   g   h";          // Left
    std::cout << "          ";
    std::cout << "    h   g   f   e   d   c   b   a\n";          // Right
    std::cout << Console::TXT_RESET << std::flush;
}

// ---------------------------------------------------------
// Main Game Loop Helpers
// ---------------------------------------------------------

// Helper to handle non-blocking input so the clock can update in the background.
std::string ChessBoard::getInputAsync(ChessClock& clock, bool isWhitesTurn) {
    std::future<std::string> inputFuture = std::async(std::launch::async, []() {
        std::string s;
        std::cin >> s;
        return s;
        });

    while (inputFuture.wait_for(std::chrono::milliseconds(100)) != std::future_status::ready) {

        // Update the clock header safely
        renderClockOnly(clock.getFormattedTime(true), clock.getFormattedTime(false));

        // Check for Timeout
        if (!clock.hasTimeLeft(isWhitesTurn)) {
            return "TIMEOUT";
        }
    }

    return inputFuture.get();
}

// Main interaction loop: handles selection, validation, movement, and turn switching.
void ChessBoard::makeMove(ChessClock& clock, bool isWhitesTurn, bool& isRunning) {
    std::string pos1, pos2;
    int currR, currC, moveR, moveC;

    while (true) {
        std::cout << "\nPiece to move " << ((isWhitesTurn) ? "(white)" : "(black)") << " : ";

        // --- Select a piece ---
        while (true) {
            pos1 = getInputAsync(clock, isWhitesTurn);

            if (pos1 == "TIMEOUT") {
                std::cout << "\n\nTIME UP! " << (isWhitesTurn ? "White" : "Black") << " loses on time.\n";
                isRunning = false;
                return;
            }

            if (checkFormat(pos1, currR, currC) && checkColor(isWhitesTurn, this->board[currR][currC])) {
                break;
            }

            // Clear invalid input line
            std::cout << "Invalid selection.                                  ";
            std::cout << Console::SAVE_CURSOR << Console::HOME << Console::RESTORE_CURSOR; // Refresh cursor
        }

        std::cout << Console::HOME << Console::CLS;

        // --- Select Destination (Flicker Effect) ---
        std::atomic<bool> keepFlickering{ true };

        // Launch background thread to flicker the selected piece
        std::thread flickerThread([this, &clock, &keepFlickering, isWhitesTurn, currR, currC]() {
            bool highlight = false;
            while (keepFlickering) {
                std::string wTime = clock.getFormattedTime(true);
                std::string bTime = clock.getFormattedTime(false);

                std::cout << Console::HOME;
                this->render(wTime, bTime, currR, currC, highlight);

                highlight = !highlight;
                std::cout << "\nSelected: " << (char)('a' + currC) << 8 - currR << "\n";
                std::cout << "Move to (type 'x' to cancel): ";
                std::cout.flush();
                std::this_thread::sleep_for(std::chrono::milliseconds(500));
            }
            });

        // Blocking input is okay here because the flicker thread is animating the screen
        std::cin >> pos2;

        // Stop flickering
        keepFlickering = false;
        if (flickerThread.joinable()) flickerThread.join();

        // Handle Cancellation
        if (pos2 == "x" || pos2 == "X") {
            std::cout << Console::HOME << Console::CLS;
            render(clock.getFormattedTime(true), clock.getFormattedTime(false));
            continue;
        }

        if (!checkFormat(pos2, moveR, moveC)) {
            std::cout << Console::HOME << Console::CLS;
            render(clock.getFormattedTime(true), clock.getFormattedTime(false));
            std::cout << "\nInvalid format!\n";
            continue;
        }

        // --- EXECUTE MOVE ---
        if (isSafeMove(currR, currC, moveR, moveC)) {
            // Capture Logic
            uint8_t target = this->board[moveR][moveC];
            if (target != Piece::None) {
                if (isWhitesTurn) this->whitesTakenPieces[target & typeMask]++;
                else this->blacksTakenPieces[target & typeMask]++;
            }

            // Commit Move
            board[moveR][moveC] = board[currR][currC];
            board[currR][currC] = Piece::None;

            std::cout << Console::HOME << Console::CLS;
            render(clock.getFormattedTime(true), clock.getFormattedTime(false));

            // Check End Game Conditions
            uint8_t opponentColor = isWhitesTurn ? Piece::Black : Piece::White;
            GameState state = getGameState(opponentColor);

            if (state == GameState::Checkmate) {
                std::cout << "\nCHECKMATE! " << (isWhitesTurn ? "White" : "Black") << " wins!\n";
                isRunning = false;
            }
            else if (state == GameState::Stalemate) {
                std::cout << "\nSTALEMATE! It's a draw.\n";
                isRunning = false;
            }
            else if (state == GameState::Check) {
                std::cout << "\nCHECK!\n";
            }
            return;
        }
        else {
            std::cout << Console::HOME << Console::CLS;
            render(clock.getFormattedTime(true), clock.getFormattedTime(false));
            std::cout << "\nIllegal Move! (Rule violation or King is in check)\n";
        }
    }
}

/*
* Add special rules (castle, en-passant, promotion)
* Create (dumb) chess bot
* Create (smart) chess bot
* Optimize code
*/