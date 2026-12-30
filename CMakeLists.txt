cmake_minimum_required(VERSION 3.20)
project(chushogi VERSION 0.2.0 LANGUAGES CXX)

set(CMAKE_CXX_EXTENSIONS OFF)
if(MSVC)
    add_compile_options(/W4 /permissive- /utf-8)
else()
    add_compile_options(-Wall -Wextra -Wpedantic)
endif()

# Keep the rules independent of the eventual raylib client.
add_library(chushogi_engine engine/board.cpp engine/game.cpp engine/record.cpp)
target_compile_features(chushogi_engine PUBLIC cxx_std_20)
target_include_directories(chushogi_engine PUBLIC engine/include)

add_executable(chushogi_cli cli/main.cpp)
target_link_libraries(chushogi_cli PRIVATE chushogi_engine)

include(CTest)
if(BUILD_TESTING)
    add_executable(engine_tests tests/engine_tests.cpp)
    target_link_libraries(engine_tests PRIVATE chushogi_engine)
    add_test(NAME engine COMMAND engine_tests)
    add_executable(rules_tests tests/rules_tests.cpp)
    target_link_libraries(rules_tests PRIVATE chushogi_engine)
    add_test(NAME rules COMMAND rules_tests)
    set_tests_properties(rules PROPERTIES TIMEOUT 15)
    add_test(NAME cli COMMAND ${CMAKE_COMMAND}
        -DCLI=$<TARGET_FILE:chushogi_cli> -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/cli.cmake)
endif()
