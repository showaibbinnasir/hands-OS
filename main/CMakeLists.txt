file(GLOB UI_SRCS "${CMAKE_CURRENT_LIST_DIR}/ui/*.c" "${CMAKE_CURRENT_LIST_DIR}/fonts/*.c" "${CMAKE_CURRENT_LIST_DIR}/media/*.c" "${CMAKE_CURRENT_LIST_DIR}/weather/*.c")
file(GLOB ART "${CMAKE_CURRENT_LIST_DIR}/art/*.jpg" "${CMAKE_CURRENT_LIST_DIR}/art/*.png")
idf_component_register(
    SRCS main.c plat_sys.c net_wifi.c net_bt.c plat_music.c plat_weather.c ${UI_SRCS}
    INCLUDE_DIRS "." "ui"
    EMBED_FILES ${ART})
target_compile_options(${COMPONENT_LIB} PRIVATE -Wno-unused-function -Wno-format-truncation)
set_source_files_properties(media/media.c media/cover.c weather/scene.c weather/ambient.c PROPERTIES COMPILE_OPTIONS "-w;-O3")
# Songs in the "music" folder next to this project are copied to the board's own storage when flashing over USB.
# The folder is not part of the repository. Remove or rename it once the songs are on the board to make flashing quick again.
get_filename_component(SONGS "${CMAKE_CURRENT_LIST_DIR}/../music" ABSOLUTE)
if(EXISTS "${SONGS}")
    fatfs_create_rawflash_image(storage "${SONGS}" FLASH_IN_PROJECT)
endif()
