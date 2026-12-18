cmake_minimum_required(VERSION 3.16)
project(AntigravityITP LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(itp_core STATIC
    src/lexer.cpp
    src/AST.cpp
    src/Environment.cpp
    src/parser.cpp
    src/PropAbstraction.cpp
    src/Prover.cpp
    src/DefinitionExpander.cpp
    src/NormalForms.cpp
    src/GraphSearch.cpp
    src/RecycleBin.cpp
    src/Persistence.cpp
    src/Commands.cpp
    src/GameMode.cpp
)
target_include_directories(itp_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_compile_options(itp_core PRIVATE -Wall -Wextra)

add_executable(itp_main src/main.cpp)
target_link_libraries(itp_main PRIVATE itp_core)
target_compile_options(itp_main PRIVATE -Wall -Wextra)

enable_testing()
add_executable(test_parser tests/test_parser.cpp)
target_link_libraries(test_parser PRIVATE itp_core)
target_compile_options(test_parser PRIVATE -Wall -Wextra)
add_test(NAME parser_tests COMMAND test_parser)

add_executable(test_ast tests/test_ast.cpp)
target_link_libraries(test_ast PRIVATE itp_core)
target_compile_options(test_ast PRIVATE -Wall -Wextra)
add_test(NAME ast_tests COMMAND test_ast)

add_executable(test_prop tests/test_prop.cpp)
target_link_libraries(test_prop PRIVATE itp_core)
target_compile_options(test_prop PRIVATE -Wall -Wextra)
add_test(NAME prop_tests COMMAND test_prop)

add_executable(test_prover tests/test_prover.cpp)
target_link_libraries(test_prover PRIVATE itp_core)
target_compile_options(test_prover PRIVATE -Wall -Wextra)
add_test(NAME prover_tests COMMAND test_prover)

add_executable(test_expander tests/test_expander.cpp)
target_link_libraries(test_expander PRIVATE itp_core)
target_compile_options(test_expander PRIVATE -Wall -Wextra)
add_test(NAME expander_tests COMMAND test_expander)

add_executable(test_commands tests/test_commands.cpp)
target_link_libraries(test_commands PRIVATE itp_core)
target_compile_options(test_commands PRIVATE -Wall -Wextra)
add_test(NAME command_tests COMMAND test_commands)

add_executable(test_persistence tests/test_persistence.cpp)
target_link_libraries(test_persistence PRIVATE itp_core)
target_compile_options(test_persistence PRIVATE -Wall -Wextra)
add_test(NAME persistence_tests COMMAND test_persistence)

add_executable(test_gamemode tests/test_gamemode.cpp)
target_link_libraries(test_gamemode PRIVATE itp_core)
target_compile_options(test_gamemode PRIVATE -Wall -Wextra)
add_test(NAME gamemode_tests COMMAND test_gamemode)

add_executable(test_ported_games tests/test_ported_games.cpp)
target_link_libraries(test_ported_games PRIVATE itp_core)
target_compile_options(test_ported_games PRIVATE -Wall -Wextra)
add_test(NAME ported_game_tests COMMAND test_ported_games)
