add_executable(chushogi main.cpp assets.cpp scene.cpp panel.cpp characters.cpp figures.cpp)
target_link_libraries(chushogi PRIVATE chushogi_engine raylib)
set_target_properties(chushogi PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}")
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

# Use the base poses. Numbered motion takes are separate files in the archive.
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
