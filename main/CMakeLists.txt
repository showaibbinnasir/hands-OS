file(GLOB UI_SRCS "${CMAKE_CURRENT_LIST_DIR}/ui/*.c" "${CMAKE_CURRENT_LIST_DIR}/fonts/*.c" "${CMAKE_CURRENT_LIST_DIR}/media/*.c" "${CMAKE_CURRENT_LIST_DIR}/weather/*.c" "${CMAKE_CURRENT_LIST_DIR}/games/*.c" "${CMAKE_CURRENT_LIST_DIR}/files/*.c" "${CMAKE_CURRENT_LIST_DIR}/robo/*.c" "${CMAKE_CURRENT_LIST_DIR}/agents/*.c" "${CMAKE_CURRENT_LIST_DIR}/remote/*.c" "${CMAKE_CURRENT_LIST_DIR}/apps/*.c" "${CMAKE_CURRENT_LIST_DIR}/share/*.c" "${CMAKE_CURRENT_LIST_DIR}/lua/*.c" "${CMAKE_CURRENT_LIST_DIR}/video/*.c" "${CMAKE_CURRENT_LIST_DIR}/pics/*.c" "${CMAKE_CURRENT_LIST_DIR}/webp/src/*/*.c")
file(GLOB ART "${CMAKE_CURRENT_LIST_DIR}/art/*.jpg" "${CMAKE_CURRENT_LIST_DIR}/art/*.png" "${CMAKE_CURRENT_LIST_DIR}/art/*.bin")
idf_component_register(
    SRCS main.c plat_sys.c net_wifi.c net_bt.c plat_music.c plat_weather.c plat_games.c plat_robo.c plat_agents.c plat_remote.c plat_store.c plat_share.c plat_video.c ${UI_SRCS}
    INCLUDE_DIRS "." "ui"
    PRIV_INCLUDE_DIRS "webp"
    LDFRAGMENTS games/games.lf
    EMBED_FILES ${ART})
target_compile_options(${COMPONENT_LIB} PRIVATE -Wno-unused-function -Wno-format-truncation)
set_source_files_properties(media/media.c media/cover.c weather/scene.c weather/ambient.c PROPERTIES COMPILE_OPTIONS "-w;-O3")
file(GLOB WEBP "${CMAKE_CURRENT_LIST_DIR}/webp/src/*/*.c")
set_source_files_properties(${WEBP} pics/pics.c PROPERTIES COMPILE_OPTIONS "-w;-Os")
set_source_files_properties(robo/r3d.c PROPERTIES COMPILE_OPTIONS "-w;-O3;-ffast-math")
file(GLOB LUA "${CMAKE_CURRENT_LIST_DIR}/lua/*.c")
set_source_files_properties(${LUA} PROPERTIES COMPILE_OPTIONS "-w;-O2;-DLUAI_MAXCCALLS=100")
set_source_files_properties(apps/sound.c PROPERTIES COMPILE_OPTIONS "-w;-O3")
set_source_files_properties(apps/draw.c PROPERTIES COMPILE_OPTIONS "-O2;-ffast-math;-fno-finite-math-only")
file(GLOB GAMES "${CMAKE_CURRENT_LIST_DIR}/games/*.c")
set_source_files_properties(${GAMES} PROPERTIES COMPILE_OPTIONS "-w;-O2;-ffast-math;-includegames/names.h")
# Songs in the "music" folder next to this project are copied to the board's own storage when flashing over USB.
# The folder is not part of the repository. This writes the board's storage anew, installed apps included. Once the songs are on the board, put a file
# called on_board.txt into the folder: from then on the storage is left alone, which also makes flashing quicker.
get_filename_component(SONGS "${CMAKE_CURRENT_LIST_DIR}/../music" ABSOLUTE)
if(EXISTS "${SONGS}" AND NOT EXISTS "${SONGS}/on_board.txt" AND NOT CMAKE_BUILD_EARLY_EXPANSION)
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
