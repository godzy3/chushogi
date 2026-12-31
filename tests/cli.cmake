execute_process(COMMAND "${CLI}"
    INPUT_FILE "${CMAKE_CURRENT_LIST_DIR}/cli.txt"
    OUTPUT_VARIABLE kanji OUTPUT_STRIP_TRAILING_WHITESPACE ENCODING UTF-8
    RESULT_VARIABLE status TIMEOUT 10)
if(NOT status EQUAL 0)
    message(FATAL_ERROR "CLI failed: ${status}")
endif()
foreach(row IN ITEMS
        "a -香  -豹  -銅  -銀  -金  -酔  -玉  -金  -銀  -銅  -豹  -香"
        "j +横  +竪  +飛  +馬  +龍  +獅  +奔  +龍  +馬  +飛  +竪  +横")
    string(FIND "${kanji}" "${row}" pos)
    if(pos LESS 0)
        message(FATAL_ERROR "Missing UTF-8 board row: ${row}")
    endif()
endforeach()

execute_process(COMMAND "${CLI}" --ascii
    INPUT_FILE "${CMAKE_CURRENT_LIST_DIR}/cli.txt"
    OUTPUT_VARIABLE output RESULT_VARIABLE status TIMEOUT 10)
if(NOT status EQUAL 0)
    message(FATAL_ERROR "CLI failed: ${status}")
endif()
# All 144 cells transcribed from CBan::iDefaultKomaNo and iDefaultKomaType.
file(READ "${CMAKE_CURRENT_LIST_DIR}/initial.txt" initial)
string(REGEX REPLACE "[ \r\n]+" " " normalized "${output}")
string(REGEX REPLACE "[ \r\n]+" " " expected_board "${initial}")
string(FIND "${normalized}" "${expected_board}Ply 0 | Black (+)" pos)
if(pos LESS 0)
    message(FATAL_ERROR "Board differs from the original starting position")
endif()
foreach(expected IN ITEMS "Moves (1) 4g" "Invalid move." "Ply 1 | White (-)"
        "Ply 2 | Black (+)" "Ply 3 | White (-)" "Ply 2 | Black (+)"
        "Ply 0 | Black (+)" "Nothing to undo." "Invalid square." "Invalid square."
        "Promotion not allowed." "4d 4d+" "+DE*" "Ply 7 | White (-)" "7. 4e 4d+"
        "accept or decline?" "Ply 7 | White (-)" "accept or decline?" "Draw by agreement."
        "Game over." "Ply 7 | White (-)" "Black wins by resignation." "Invalid record name."
        "AI plays white (easy)." "AI move " "Ply 2 | Black (+)" "Ply 0 | Black (+)"
        "AI declines the draw." "AI off." "AI plays black (easy)."
        "AI move " "Ply 1 | White (-)" "Nothing to undo." "AI off." "Usage: ai "
        "AI plays white (long)." "AI off."
        "AI plays black (normal)." "AI accepts the draw." "Draw by agreement." "Ply 7 | White (-)")
    string(FIND "${output}" "${expected}" pos)
    if(pos LESS 0)
        message(FATAL_ERROR "Missing CLI output: ${expected}")
    endif()
    string(LENGTH "${expected}" length)
    math(EXPR next "${pos} + ${length}")
    string(SUBSTRING "${output}" ${next} -1 output)
endforeach()
