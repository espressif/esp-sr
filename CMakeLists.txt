if(("${IDF_TARGET}" STREQUAL "esp32s3") OR ("${IDF_TARGET}" STREQUAL "esp32p4") OR ("${IDF_TARGET}" STREQUAL "esp32") OR ("${IDF_TARGET}" STREQUAL "esp32c3") OR ("${IDF_TARGET}" STREQUAL "esp32c5") OR ("${IDF_TARGET}" STREQUAL "esp32c6") OR ("${IDF_TARGET}" STREQUAL "esp32s2") OR ("${IDF_TARGET}" STREQUAL "esp32s31"))
    set(TARGET_LIB_PATH "${IDF_TARGET}")
    
    if(CONFIG_IDF_TARGET_ESP32P4)
        if(CONFIG_ESP32P4_SELECTS_REV_LESS_V3)
            # Chip revision < v3
            if(IDF_VERSION_MAJOR EQUAL 5)
                set(TARGET_LIB_PATH "esp32p4_less_v3")
            elseif(IDF_VERSION_MAJOR GREATER_EQUAL 6)
                set(TARGET_LIB_PATH "esp32p4_less_v3_idf6")
            endif()
        else()
            # Chip revision >= v3, requires IDF >= 5.5.3
            if(IDF_VERSION_MAJOR EQUAL 5 AND (IDF_VERSION_MINOR LESS 5 OR (IDF_VERSION_MINOR EQUAL 5 AND IDF_VERSION_PATCH LESS 3)))
                set(TARGET_LIB_PATH "esp32p4_less_v3")
            endif()
        endif()
    endif()

    message(STATUS "CONFIG_ESP32P4_SELECTS_REV_LESS_V3 is ${CONFIG_ESP32P4_SELECTS_REV_LESS_V3}")
    message(STATUS "IDF_VERSION_MAJOR is ${IDF_VERSION_MAJOR}")
    message(STATUS "IDF_VERSION_MINOR is ${IDF_VERSION_MINOR}")
    message(STATUS "IDF_VERSION_PATCH is ${IDF_VERSION_PATCH}")
    message(STATUS "TARGET_LIB_PATH is set to: ${TARGET_LIB_PATH}")

    set(include_dirs
        "esp-tts/esp_tts_chinese/include"
        "include/${TARGET_LIB_PATH}"
        "src/include"
        )
        
    set(srcs
        "src/model_path.c"
        "src/esp_sr_debug.c"
        "src/esp_mn_speech_commands.c"
        "src/esp_process_sdkconfig.c"
        )

    set(aecnet_lib_path "${CMAKE_CURRENT_SOURCE_DIR}/lib/${TARGET_LIB_PATH}/libaecnet.a")
    set(has_sr_engines FALSE)
    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/src/sr_engines.cmake")
        set(has_sr_engines TRUE)
        list(APPEND srcs
            "src/esp_wn_models.c"
            "src/esp_nsn_models.c"
            "src/esp_vadn_models.c"
            )
        if(EXISTS "${aecnet_lib_path}")
            list(APPEND srcs "src/esp_aec_models.c")
        endif()
    endif()

    set(requires
        spiffs
        cjson
        )

    IF (IDF_VERSION_MAJOR GREATER 4)
        list(APPEND requires esp_partition)
    ENDIF (IDF_VERSION_MAJOR GREATER 4)

    idf_component_register(SRCS ${srcs}
                        INCLUDE_DIRS ${include_dirs}
                        REQUIRES ${requires}
                        PRIV_REQUIRES spi_flash esp_timer)

    set(wn_engines "")
    set(aec_engines "")
    if(has_sr_engines)
        include("${CMAKE_CURRENT_SOURCE_DIR}/src/sr_engines.cmake")
        esp_sr_wakenet_link_engines("src/esp_wn_models.c" wn_engines)
        esp_sr_nsnet_link_engines("src/esp_nsn_models.c" ns_engines)
        esp_sr_vadnet_link_engines("src/esp_vadn_models.c")
        if(EXISTS "${aecnet_lib_path}")
            esp_sr_aec_link_engines("src/esp_aec_models.c" aec_engines)
        endif()
    endif()

    # Register the op/kernel subset for esp-dl compile-time stripping
    # (effective when CONFIG_ESPDL_COMPILE_STRIP=y).
    idf_build_get_property(build_components BUILD_COMPONENTS)
    if("espressif__esp-dl" IN_LIST build_components)
        idf_component_get_property(espdl_dir espressif__esp-dl COMPONENT_DIR)
    elseif("esp-dl" IN_LIST build_components)
        idf_component_get_property(espdl_dir esp-dl COMPONENT_DIR)
    endif()
    if(espdl_dir AND EXISTS "${espdl_dir}/cmake/strip.cmake")
        include(${espdl_dir}/cmake/strip.cmake)
        if(NOT has_sr_engines OR "WN10" IN_LIST wn_engines)
            esp_dl_strip_add(${COMPONENT_DIR}/tool/esp-sr-req.yml)
        endif()
        if("AECNET1" IN_LIST aec_engines AND EXISTS "${COMPONENT_DIR}/tool/aecnet1-req.yml")
            esp_dl_strip_add(${COMPONENT_DIR}/tool/aecnet1-req.yml)
        endif()
    endif()

    target_link_libraries(${COMPONENT_TARGET} "-L \"${CMAKE_CURRENT_SOURCE_DIR}/lib/${TARGET_LIB_PATH}\"")
    target_link_libraries(${COMPONENT_TARGET} "-L \"${CMAKE_CURRENT_SOURCE_DIR}/esp-tts/esp_tts_chinese/${IDF_TARGET}\"")
    add_prebuilt_library(dl_lib "${CMAKE_CURRENT_SOURCE_DIR}/lib/${TARGET_LIB_PATH}/libdl_lib.a" PRIV_REQUIRES ${COMPONENT_NAME})
    add_prebuilt_library(c_speech_features "${CMAKE_CURRENT_SOURCE_DIR}/lib/${TARGET_LIB_PATH}/libc_speech_features.a" PRIV_REQUIRES ${COMPONENT_NAME})
    add_prebuilt_library(esp_audio_processor "${CMAKE_CURRENT_SOURCE_DIR}/lib/${TARGET_LIB_PATH}/libesp_audio_processor.a" PRIV_REQUIRES ${COMPONENT_NAME})
    add_prebuilt_library(esp_audio_front_end "${CMAKE_CURRENT_SOURCE_DIR}/lib/${TARGET_LIB_PATH}/libesp_audio_front_end.a" PRIV_REQUIRES ${COMPONENT_NAME})
    add_prebuilt_library(esp_tts_chinese "${CMAKE_CURRENT_SOURCE_DIR}/esp-tts/esp_tts_chinese/${IDF_TARGET}/libesp_tts_chinese.a" PRIV_REQUIRES ${COMPONENT_NAME})
    add_prebuilt_library(voice_set_xiaole "${CMAKE_CURRENT_SOURCE_DIR}/esp-tts/esp_tts_chinese/${IDF_TARGET}/libvoice_set_xiaole.a" PRIV_REQUIRES ${COMPONENT_NAME})
    add_prebuilt_library(fst "${CMAKE_CURRENT_SOURCE_DIR}/lib/${TARGET_LIB_PATH}/libfst.a" PRIV_REQUIRES ${COMPONENT_NAME})
    add_prebuilt_library(flite_g2p "${CMAKE_CURRENT_SOURCE_DIR}/lib/${TARGET_LIB_PATH}/libflite_g2p.a" PRIV_REQUIRES ${COMPONENT_NAME})
    add_prebuilt_library(multinet "${CMAKE_CURRENT_SOURCE_DIR}/lib/${TARGET_LIB_PATH}/libmultinet.a" PRIV_REQUIRES ${COMPONENT_NAME})
    add_prebuilt_library(hufzip "${CMAKE_CURRENT_SOURCE_DIR}/lib/${TARGET_LIB_PATH}/libhufzip.a" PRIV_REQUIRES ${COMPONENT_NAME})
    add_prebuilt_library(vadnet "${CMAKE_CURRENT_SOURCE_DIR}/lib/${TARGET_LIB_PATH}/libvadnet.a" PRIV_REQUIRES ${COMPONENT_NAME})
    add_prebuilt_library(wakenet "${CMAKE_CURRENT_SOURCE_DIR}/lib/${TARGET_LIB_PATH}/libwakenet.a" PRIV_REQUIRES ${COMPONENT_NAME})
    add_prebuilt_library(nsnet "${CMAKE_CURRENT_SOURCE_DIR}/lib/${TARGET_LIB_PATH}/libnsnet.a" PRIV_REQUIRES ${COMPONENT_NAME})
    idf_component_get_property(dl_fft_lib espressif__dl_fft COMPONENT_LIB)
    idf_component_get_property(cjson_lib espressif__cjson COMPONENT_LIB)

    set(sr_libs
        esp_audio_front_end
        esp_tts_chinese
        voice_set_xiaole
        multinet
        nsnet
        vadnet
        wakenet)

    if("${IDF_TARGET}" STREQUAL "esp32")
        add_prebuilt_library(multinet2_ch "${CMAKE_CURRENT_SOURCE_DIR}/lib/${TARGET_LIB_PATH}/libmultinet2_ch.a" PRIV_REQUIRES ${COMPONENT_NAME})
        list(APPEND sr_libs multinet2_ch)
    endif()

    # libnsnet3.a only exists on targets whose libnsnet.a references esp_nsnet3
    # (esp32s3 / esp32p4* / esp32s31).
    set(nsnet3_lib_path "${CMAKE_CURRENT_SOURCE_DIR}/lib/${TARGET_LIB_PATH}/libnsnet3.a")
    if(EXISTS "${nsnet3_lib_path}")
        add_prebuilt_library(nsnet3 "${nsnet3_lib_path}" PRIV_REQUIRES ${COMPONENT_NAME})
        list(APPEND sr_libs nsnet3)
    endif()

    # libnsnet4.a only exists on targets whose libnsnet.a references esp_nsnet4
    # (esp32s3 / esp32p4* / esp32s31).
    set(nsnet4_lib_path "${CMAKE_CURRENT_SOURCE_DIR}/lib/${TARGET_LIB_PATH}/libnsnet4.a")
    if(EXISTS "${nsnet4_lib_path}")
        add_prebuilt_library(nsnet4 "${nsnet4_lib_path}" PRIV_REQUIRES ${COMPONENT_NAME})
        list(APPEND sr_libs nsnet4)
    endif()

    # libaecnet.a holds AEC backends (SR_AEC, VCAEC, DR_AEC, AECNET1),
    # selected via src/esp_aec_models.c and src/sr_engines.cmake.
    if(EXISTS "${aecnet_lib_path}")
        add_prebuilt_library(aecnet "${aecnet_lib_path}" PRIV_REQUIRES ${COMPONENT_NAME})
        list(APPEND sr_libs aecnet)
    endif()

    # libnn_beamforming_v2.a (GTCRN-MVDR pipeline) ships with the same targets
    # as nsnet4 (esp32s3 / esp32p4* / esp32s31).
    set(nn_beamforming_v2_lib_path "${CMAKE_CURRENT_SOURCE_DIR}/lib/${TARGET_LIB_PATH}/libnn_beamforming_v2.a")
    if(EXISTS "${nn_beamforming_v2_lib_path}")
        add_prebuilt_library(nn_beamforming_v2 "${nn_beamforming_v2_lib_path}" PRIV_REQUIRES ${COMPONENT_NAME})
        list(APPEND sr_libs nn_beamforming_v2)
    endif()

    # Base libraries placed after high-level engines so cross-archive references
    # (e.g. aecnet -> esp_audio_processor / dl_lib) resolve cleanly in link order.
    list(APPEND sr_libs
        esp_audio_processor
        c_speech_features
        fst
        flite_g2p
        hufzip
        dl_lib
        $<TARGET_FILE:${dl_fft_lib}>
        $<TARGET_FILE:${cjson_lib}>)

    # Prebuilt archives and libesp-sr.a form multi-hop static-library cycles
    # (e.g. afe -> esp_wn_models -> wakenet -> esp_sr_debug). Increase
    # LINK_INTERFACE_MULTIPLICITY (default 2) so CMake repeats the strongly
    # connected component enough times to resolve all cross-archive symbols.
    set_target_properties(${COMPONENT_TARGET} PROPERTIES LINK_INTERFACE_MULTIPLICITY 4)
    target_link_libraries(${COMPONENT_TARGET} ${sr_libs})


endif()

# Add model partition and flash srmodels.bin
if(CONFIG_PARTITION_TABLE_CUSTOM)
    partition_table_get_partition_info(size "--partition-name model" "size")
    partition_table_get_partition_info(offset "--partition-name model" "offset")

    if("${size}" AND "${offset}")
        set(MVMODEL_EXE ${COMPONENT_PATH}/model/movemodel.py)
        idf_build_get_property(build_dir BUILD_DIR)
        set(image_file ${build_dir}/srmodels/srmodels.bin)

        add_custom_command(
            OUTPUT ${image_file}
            COMMENT "Move and Pack models..."
            COMMAND python ${MVMODEL_EXE} -d1 ${SDKCONFIG} -d2 ${COMPONENT_PATH} -d3 ${build_dir}
            DEPENDS ${SDKCONFIG}
            VERBATIM)

        add_custom_target(srmodels_bin ALL DEPENDS ${image_file})
        add_dependencies(flash srmodels_bin)
        esptool_py_flash_to_partition(flash "model" "${image_file}")
    else()
        set(message "Failed to find model in partition table file"
                    "Please add a line(Name=model) to the partition file if you want to use esp-sr models.")
    endif()
endif()
