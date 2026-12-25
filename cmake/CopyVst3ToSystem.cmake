if(NOT DEFINED SRC_BUNDLE OR NOT DEFINED DST_DIR)
    message(FATAL_ERROR "SRC_BUNDLE and DST_DIR must be defined")
endif()

# 1. Try installing to the default system VST3 directory (C:/Program Files/Common Files/VST3)
set(DST_BUNDLE "${DST_DIR}/Larus.vst3")
execute_process(
    COMMAND "${CMAKE_COMMAND}" -E make_directory "${DST_DIR}"
    RESULT_VARIABLE mk_res
    ERROR_VARIABLE mk_err
)

if(mk_res EQUAL 0)
    execute_process(
        COMMAND "${CMAKE_COMMAND}" -E remove_directory "${DST_BUNDLE}"
        RESULT_VARIABLE rm_res
        ERROR_QUIET
    )
    execute_process(
        COMMAND "${CMAKE_COMMAND}" -E copy_directory "${SRC_BUNDLE}" "${DST_BUNDLE}"
        RESULT_VARIABLE cp_res
        ERROR_VARIABLE cp_err
    )
    if(cp_res EQUAL 0)
        message(STATUS "Larus: Installed VST3 -> ${DST_BUNDLE}")
    else()
        message(WARNING "Larus: C:/Program Files/Common Files/VST3 requires Administrator rights. Run build as Admin or use build_and_install.ps1.")
    endif()
else()
    message(WARNING "Larus: Could not access ${DST_DIR}: ${mk_err}")
endif()

# 2. Also install to the official Steinberg per-user VST3 folder (%LOCALAPPDATA%/Programs/Common/VST3)
if(DEFINED ENV{LOCALAPPDATA} AND NOT "$ENV{LOCALAPPDATA}" STREQUAL "")
    file(TO_CMAKE_PATH "$ENV{LOCALAPPDATA}/Programs/Common/VST3" USER_VST3_DIR)
    set(USER_VST3_BUNDLE "${USER_VST3_DIR}/Larus.vst3")
    execute_process(
        COMMAND "${CMAKE_COMMAND}" -E make_directory "${USER_VST3_DIR}"
        RESULT_VARIABLE umk_res
        ERROR_QUIET
    )
    if(umk_res EQUAL 0)
        execute_process(
            COMMAND "${CMAKE_COMMAND}" -E remove_directory "${USER_VST3_BUNDLE}"
            ERROR_QUIET
        )
        execute_process(
            COMMAND "${CMAKE_COMMAND}" -E copy_directory "${SRC_BUNDLE}" "${USER_VST3_BUNDLE}"
            RESULT_VARIABLE ucp_res
            ERROR_QUIET
        )
        if(ucp_res EQUAL 0)
            message(STATUS "Larus: Installed User VST3 -> ${USER_VST3_BUNDLE}")
        endif()
    endif()
endif()
