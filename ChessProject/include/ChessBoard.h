#pragma once
#include <array>
#include <string>
#include <vector>
#include <cstdint>
#include <future>

class ChessClock;

// Enums and Structs

enum Piece : uint8_t {

    None = 0,

    Pawn = 1,

    Rook = 2,

    Knight = 3,

    Bishop = 4,

    Queen = 5,

    King = 6,

    White = 8,

    Black = 16,

    // Masks

    typeMask = 0b00000111,

    colorMask = 0b00011000,

    whiteMask = 0b00001000,

    blackMask = 0b00010000

};

enum class GameState {

    Playing,

    Check,

    Checkmate,

    Stalemate

};

class ChessBoard {
private:
    // --- Data ---
    std::array<std::array<std::uint8_t, 8>, 8> board;
    std::array<std::uint8_t, 7> whitesTakenPieces = { 0 };
    std::array<std::uint8_t, 7> blacksTakenPieces = { 0 };

    // --- Internal Helpers ---
    void setTop();
    void setMiddle();
    void setBottom();

    // Logic Helpers
    bool checkFormat(const std::string& pos, int& row, int& col) const;
    bool checkColor(bool isWhitesTurn, uint8_t piece) const;
    void findKing(uint8_t color, int& r, int& c) const;
    bool isSquareAttacked(int r, int c, uint8_t attackerColor) const;
    bool validateGeometry(int currR, int currC, int moveR, int moveC) const;
    bool isSafeMove(int currR, int currC, int moveR, int moveC);
    bool hasAnyLegalMoves(uint8_t color);
    GameState getGameState(uint8_t playerColor);

    // Rendering Helpers
    std::string getPieceString(uint8_t piece, bool highlight = false) const;
    std::string getCapturedListString(const std::array<std::uint8_t, 7>& list, uint8_t color) const;
    void renderClockOnly(const std::string& wTime, const std::string& bTime) const;

    // Input Helpers
    std::string getInputAsync(ChessClock& clock, bool isWhitesTurn);

public:
    // --- Interface ---
    ChessBoard();

    /**
     * Renders the full board state including timers and captured pieces.
     * @param highlight If true, highlights the selected square (r, c).
     */
    void render(const std::string& wTime, const std::string& bTime, int r = -1, int c = -1, bool highlight = false) const;

    /**
     * Main game loop step. Handles input, validation, movement, and win condition checks.
     * Updates isRunning to false if the game ends.
     */
    void makeMove(ChessClock& clock, bool isWhitesTurn, bool& isRunning);
};