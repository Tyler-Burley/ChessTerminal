#pragma once
#include <chrono>
#include <string>
#include <sstream>
#include <iomanip>

class ChessClock {
private:
    using Clock = std::chrono::steady_clock;
    using TimePoint = std::chrono::time_point<Clock>;
    using Duration = std::chrono::milliseconds;

    Duration timeWhite;
    Duration timeBlack;
    TimePoint lastTurnStart;
    bool isWhiteTurn;
    bool isRunning;

public:
    // Initialize with minutes per side
    ChessClock(int minutes)
        : timeWhite(std::chrono::minutes(minutes)),
        timeBlack(std::chrono::minutes(minutes)),
        isRunning(false),
        isWhiteTurn(false) {
    }

    void start(bool whiteTurn) {
        isWhiteTurn = whiteTurn;
        lastTurnStart = Clock::now();
        isRunning = true;
    }

    void stop() {
        if (!isRunning) return;

        auto now = Clock::now();
        auto elapsed = std::chrono::duration_cast<Duration>(now - lastTurnStart);

        if (isWhiteTurn) timeWhite -= elapsed;
        else             timeBlack -= elapsed;

        isRunning = false;
    }

    // Call this when switching turns
    void switchTurn() {
        stop();
        start(!isWhiteTurn);
    }

    bool hasTimeLeft(bool white) const {
        return getRemainingMs(white) > 0;
    }

    // Helper to get time for display (considering current elapsed time if running)
    long long getRemainingMs(bool white) const {
        auto remaining = (white) ? timeWhite : timeBlack;

        if (isRunning && (white == isWhiteTurn)) {
            auto now = Clock::now();
            auto elapsed = std::chrono::duration_cast<Duration>(now - lastTurnStart);
            remaining -= elapsed;
        }
        return (remaining.count() > 0) ? remaining.count() : 0;
    }

    std::string getFormattedTime(bool white) const {
        long long ms = getRemainingMs(white);
        long long totalSeconds = ms / 1000;
        long long minutes = totalSeconds / 60;
        long long seconds = totalSeconds % 60;

        std::stringstream ss;
        ss << std::setw(2) << std::setfill('0') << minutes << ":"
            << std::setw(2) << std::setfill('0') << seconds;
        return ss.str();
    }
};