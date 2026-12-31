add_library(chushogi_assets assets.cpp motion.cpp)
target_link_libraries(chushogi_assets PUBLIC chushogi_engine raylib)
target_include_directories(chushogi_assets PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
add_library(chushogi_ui scene.cpp panel.cpp ai_panel.cpp lan_panel.cpp characters.cpp figures.cpp)
target_link_libraries(chushogi_ui PUBLIC chushogi_assets chushogi_lan)
add_executable(chushogi main.cpp)
target_link_libraries(chushogi PRIVATE chushogi_ui)
set_target_properties(chushogi PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}")
if(CHUSHOGI_EOS_SDK)
    add_custom_command(TARGET chushogi POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different "${eos_dll}" "$<TARGET_FILE_DIR:chushogi>"
        VERBATIM)
endif()
if(MSVC)
    target_link_options(chushogi PRIVATE /SUBSYSTEM:WINDOWS /ENTRY:mainCRTStartup)
endif()

# The executable is relocatable together with DATA/NORMAL. Leave the archive untouched.
file(GLOB originals CONFIGURE_DEPENDS
    "${PROJECT_SOURCE_DIR}/DATA/NORMAL/*.X" "${PROJECT_SOURCE_DIR}/DATA/NORMAL/*.bmp")
add_custom_command(TARGET chushogi POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_FILE_DIR:chushogi>/DATA/NORMAL"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different ${originals} "$<TARGET_FILE_DIR:chushogi>/DATA/NORMAL"
    VERBATIM)

# Base poses and textures.
set(characters CHU/CHU DOU/dou HAK/hak HEN/hen HIS/his HON/HON HUH/huh HYO/hyo
    KAK/kak KEI/kei KYO/kyo MAP/map RYU/ryu SHO/sho SHU/SHU TAI/tai UMA/uma ZOU/zou)
list(TRANSFORM characters APPEND ".X")
list(APPEND characters MAP/fild.bmp MAP/wood_eda.bmp HYO/mou_kawa.PPM)
foreach(asset IN LISTS characters)
    get_filename_component(subdir "${asset}" DIRECTORY)
    add_custom_command(TARGET chushogi POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_FILE_DIR:chushogi>/DATA/CHAR/${subdir}"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different "${PROJECT_SOURCE_DIR}/DATA/CHAR/${asset}"
            "$<TARGET_FILE_DIR:chushogi>/DATA/CHAR/${asset}" VERBATIM)
endforeach()

# Keep the earlier LightWave exports separate from the final numbered takes.
foreach(group HUH CHU DOU HON HAK KEI EARLY)
    if(group STREQUAL "EARLY")
        set(early "${PROJECT_SOURCE_DIR}/MATERIAL/CHAR/[DELETED]/hohei/scenes")
        set(takes "${early}/huh_03.X" "${early}/huh_04.X" "${early}/huh_12.X" "${early}/huh_13.X")
    else()
        file(GLOB takes CONFIGURE_DEPENDS "${PROJECT_SOURCE_DIR}/DATA/CHAR/${group}/*_*.X")
        # Static meshes without AnimationSet and the byte-identical HUH_08 copy.
        list(FILTER takes EXCLUDE REGEX "/(huh_(09|11|14)|hak_01)\\.X$")
    endif()
    set(dest "$<TARGET_FILE_DIR:chushogi>/DATA/CHAR/${group}")
    add_custom_command(TARGET chushogi POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E make_directory "${dest}"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different ${takes} "${dest}" VERBATIM)
endforeach()

if(BUILD_TESTING)
    add_executable(motion_tests ../tests/motion_tests.cpp)
    target_link_libraries(motion_tests PRIVATE chushogi_assets)
    add_test(NAME motion COMMAND motion_tests "${PROJECT_SOURCE_DIR}")
    add_executable(motion_preview EXCLUDE_FROM_ALL ../tests/motion_preview.cpp)
    target_link_libraries(motion_preview PRIVATE chushogi_ui)
    add_dependencies(motion_preview chushogi)
    set_target_properties(motion_preview PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}")
endif()
