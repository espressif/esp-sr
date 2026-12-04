idf_component_register(SRCS "app_main.cpp" "test_aecnet.cpp"
                       INCLUDE_DIRS "." "../../esp-sr-afe/main/samples"
                       REQUIRES unity esp-sr esp_timer
                       WHOLE_ARCHIVE)

target_compile_options(${COMPONENT_LIB} PRIVATE "-Wno-format")
