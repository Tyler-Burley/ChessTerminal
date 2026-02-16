#pragma once
#include <string_view>

namespace Console {
    constexpr std::string_view HOME = "\033[H";       // Move cursor to (0,0)
    constexpr std::string_view CLS = "\033[2J";      // Clear entire screen
    constexpr std::string_view CLEAR_LINE = "\033[K";       // Clear current line
    constexpr std::string_view SAVE_CURSOR = "\0337";        // Save cursor position
    constexpr std::string_view RESTORE_CURSOR = "\0338";      // Restore cursor position

    // Colors
    constexpr std::string_view TXT_WHITE = "\033[1;37m";   // Bold White
    constexpr std::string_view TXT_BLUE = "\033[1;34m";   // Bold Blue
    constexpr std::string_view TXT_GRAY = "\033[90m";     // Gray (for labels)
    constexpr std::string_view TXT_RESET = "\033[0m";      // Reset all attributes
    constexpr std::string_view BG_HIGHLIGHT = "\033[7m";      // Reverse Video (Highlight)
}