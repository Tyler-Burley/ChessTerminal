cmake_minimum_required(VERSION 3.15)

# 1. Project Definition
project(ChessProject 
    VERSION 1.0 
    DESCRIPTION "A Modern C++ Chess Engine"
    LANGUAGES CXX
)

# 2. Standard Settings
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF) # Ensures we use standard C++, not GNU extensions

# 3. Create the Library Target (The Engine)
#    This compiles the logic into a library that can be reused or tested.
add_library(ChessEngine
    src/ChessBoard.cpp
 "include/ChessClock.h"
 "include/ChessBoard.h" "include/ConsoleUtils.h")

#    "PUBLIC include" means: Any target that links to ChessEngine
#    automatically gets access to the files in the 'include' folder.
target_include_directories(ChessEngine PUBLIC include)

# 4. Create the Executable Target (The Game)
add_executable(ChessApp
    app/main.cpp
 "include/ChessClock.h"
 "include/ChessBoard.h" "include/ConsoleUtils.h")

# 5. Link them together
target_link_libraries(ChessApp PRIVATE ChessEngine)

# Optional: Add compiler warnings (Very impressive for interviews)
if(MSVC)
    target_compile_options(ChessEngine PRIVATE /W4)
else()
    target_compile_options(ChessEngine PRIVATE -Wall -Wextra -Wpedantic)
endif()