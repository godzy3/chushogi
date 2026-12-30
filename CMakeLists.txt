cmake_minimum_required(VERSION 3.20)
project(chushogi VERSION 0.6.0 LANGUAGES CXX)

set(CMAKE_CXX_EXTENSIONS OFF)
option(CHUSHOGI_BUILD_GUI "Build the raylib 3D client" OFF)
if(CHUSHOGI_BUILD_GUI)
    enable_language(C)
    include(FetchContent)
    set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
    set(BUILD_GAMES OFF CACHE BOOL "" FORCE)
    FetchContent_Declare(raylib
        GIT_REPOSITORY https://github.com/raysan5/raylib.git
        GIT_TAG 5.5
        GIT_SHALLOW TRUE
        GIT_SUBMODULES ""
        UPDATE_DISCONNECTED TRUE)
    FetchContent_MakeAvailable(raylib)
    target_compile_definitions(raylib PRIVATE SUPPORT_FILEFORMAT_BMP=1)
endif()

if(MSVC)
    add_compile_options(/W4 /permissive- /utf-8)
else()
    add_compile_options(-Wall -Wextra -Wpedantic)
endif()

# Both clients share the rules without a graphics dependency in the engine.
add_library(chushogi_engine engine/board.cpp engine/game.cpp engine/record.cpp)
target_compile_features(chushogi_engine PUBLIC cxx_std_20)
target_include_directories(chushogi_engine PUBLIC engine/include)

add_executable(chushogi_cli cli/main.cpp)
target_link_libraries(chushogi_cli PRIVATE chushogi_engine)

include(CTest)
if(CHUSHOGI_BUILD_GUI)
    add_library(chushogi_lan lan/tcp.cpp lan/session.cpp)
    target_include_directories(chushogi_lan PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
    target_link_libraries(chushogi_lan PUBLIC chushogi_engine PRIVATE ws2_32 iphlpapi)
    add_subdirectory(gui)
endif()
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
    if(CHUSHOGI_BUILD_GUI)
        add_executable(match_tests tests/match_tests.cpp)
        target_link_libraries(match_tests PRIVATE chushogi_lan)
        target_include_directories(match_tests PRIVATE gui)
        add_test(NAME match COMMAND match_tests)
        add_executable(lan_tests tests/lan_tests.cpp)
        target_link_libraries(lan_tests PRIVATE chushogi_lan)
        target_include_directories(lan_tests PRIVATE gui)
        add_test(NAME lan COMMAND lan_tests)
        add_test(NAME lan_pair COMMAND ${CMAKE_COMMAND}
            -DTEST_EXE=$<TARGET_FILE:lan_tests> -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/lan_pair.cmake)
        set_tests_properties(lan lan_pair PROPERTIES TIMEOUT 20)
        add_test(NAME gui_render COMMAND chushogi --verify)
        set_tests_properties(gui_render PROPERTIES TIMEOUT 30)
    endif()
endif()
