file(GLOB UI_SRCS "${CMAKE_CURRENT_LIST_DIR}/ui/*.c" "${CMAKE_CURRENT_LIST_DIR}/fonts/*.c" "${CMAKE_CURRENT_LIST_DIR}/media/*.c" "${CMAKE_CURRENT_LIST_DIR}/weather/*.c" "${CMAKE_CURRENT_LIST_DIR}/games/*.c" "${CMAKE_CURRENT_LIST_DIR}/files/*.c" "${CMAKE_CURRENT_LIST_DIR}/robo/*.c")
file(GLOB ART "${CMAKE_CURRENT_LIST_DIR}/art/*.jpg" "${CMAKE_CURRENT_LIST_DIR}/art/*.png" "${CMAKE_CURRENT_LIST_DIR}/art/*.bin")
idf_component_register(
    SRCS main.c plat_sys.c net_wifi.c net_bt.c plat_music.c plat_weather.c plat_games.c plat_robo.c ${UI_SRCS}
    INCLUDE_DIRS "." "ui"
    LDFRAGMENTS games/games.lf
    EMBED_FILES ${ART})
target_compile_options(${COMPONENT_LIB} PRIVATE -Wno-unused-function -Wno-format-truncation)
set_source_files_properties(media/media.c media/cover.c weather/scene.c weather/ambient.c PROPERTIES COMPILE_OPTIONS "-w;-O3")
set_source_files_properties(robo/r3d.c PROPERTIES COMPILE_OPTIONS "-w;-O3;-ffast-math")
file(GLOB GAMES "${CMAKE_CURRENT_LIST_DIR}/games/*.c")
set_source_files_properties(${GAMES} PROPERTIES COMPILE_OPTIONS "-w;-O2;-ffast-math;-includegames/names.h")
# Songs in the "music" folder next to this project are copied to the board's own storage when flashing over USB.
# The folder is not part of the repository. Remove or rename it once the songs are on the board to make flashing quick again.
get_filename_component(SONGS "${CMAKE_CURRENT_LIST_DIR}/../music" ABSOLUTE)
if(EXISTS "${SONGS}" AND NOT CMAKE_BUILD_EARLY_EXPANSION)
    # The image tool spoils short names that contain a space ("My song.mp3"), so those get an underscore in the copy that goes to the board.
    set(COPY "${CMAKE_BINARY_DIR}/storage_files")
    file(REMOVE_RECURSE "${COPY}")
    file(MAKE_DIRECTORY "${COPY}")
    file(GLOB_RECURSE FILES CONFIGURE_DEPENDS RELATIVE "${SONGS}" "${SONGS}/*")
    foreach(F IN LISTS FILES)
        string(REPLACE "/" ";" PARTS "${F}")
        set(OUT "")
        foreach(P IN LISTS PARTS)
            if(P MATCHES "^[^.]?[^.]?[^.]?[^.]?[^.]?[^.]?[^.]?[^.]?([.][^.]?[^.]?[^.]?)?$")
                string(REPLACE " " "_" P "${P}")
            endif()
            string(APPEND OUT "/${P}")
        endforeach()
        get_filename_component(D "${COPY}${OUT}" DIRECTORY)
        file(MAKE_DIRECTORY "${D}")
        configure_file("${SONGS}/${F}" "${COPY}${OUT}" COPYONLY)
    endforeach()
    fatfs_create_rawflash_image(storage "${COPY}" FLASH_IN_PROJECT)
endif()
