# Compile the exact Phase 7 AI in a separate namespace. The engine and rules
# are shared. No Git operations in normal builds, no checkout in this build.
find_package(Git REQUIRED)
set(reference 172570a001526ff5e48ee7e4cae9afb969ed232b)
foreach(source IN ITEMS engine/ai.cpp engine/include/chushogi/ai.hpp)
    execute_process(COMMAND "${GIT_EXECUTABLE}" show "${reference}:${source}"
        WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
        RESULT_VARIABLE status OUTPUT_VARIABLE code)
    if(NOT status EQUAL 0)
        message(FATAL_ERROR "ai_arena requires commit ${reference} in the local Git history")
    endif()
    string(REPLACE "chushogi::ai" "chushogi::phase7" code "${code}")
    string(REPLACE "chushogi/ai.hpp" "phase7.hpp" code "${code}")
    get_filename_component(ext "${source}" LAST_EXT)
    file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/phase7${ext}" "${code}")
endforeach()
add_executable(ai_arena tests/ai_arena.cpp "${CMAKE_CURRENT_BINARY_DIR}/phase7.cpp")
target_link_libraries(ai_arena PRIVATE chushogi_engine)
target_include_directories(ai_arena PRIVATE "${CMAKE_CURRENT_BINARY_DIR}")
