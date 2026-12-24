file(GLOB UI_SRCS "${CMAKE_CURRENT_LIST_DIR}/ui/*.c" "${CMAKE_CURRENT_LIST_DIR}/fonts/*.c")
file(GLOB ART "${CMAKE_CURRENT_LIST_DIR}/art/*.jpg")
idf_component_register(
    SRCS main.c plat_sys.c net_wifi.c net_bt.c ${UI_SRCS}
    INCLUDE_DIRS "." "ui"
    EMBED_FILES ${ART})
target_compile_options(${COMPONENT_LIB} PRIVATE -Wno-unused-function -Wno-format-truncation)
