cmake_minimum_required(VERSION 3.16)
project(ChessEngine CXX)
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)   # fail instead of silently falling back
set(CMAKE_CXX_EXTENSIONS OFF)         # -std=c++23, not -std=gnu++23

# The engine code, compiled once and shared by the program and the tests.
# Add new .cpp files (MoveGen.cpp, ...) here.
add_library(engine Position.cpp MoveGen.cpp)
target_include_directories(engine PUBLIC ../engine)

# In Debug builds, catch memory errors and undefined behaviour at runtime.
if(NOT WIN32)
    target_compile_options(engine PUBLIC $<$<CONFIG:Debug>:-fsanitize=address,undefined>)
    target_link_options(engine PUBLIC $<$<CONFIG:Debug>:-fsanitize=address,undefined>)
endif()

# The engine program itself.
add_executable(ChessEngine ChessEngine.cpp)
target_link_libraries(ChessEngine PRIVATE engine)

# The tests: a separate program, registered with CTest.
enable_testing()
add_executable(tests tests.cpp)
target_link_libraries(tests PRIVATE engine)
add_test(NAME tests COMMAND tests)