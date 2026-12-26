execute_process(COMMAND "${SIM}" --list-sizes OUTPUT_VARIABLE output
                OUTPUT_STRIP_TRAILING_WHITESPACE COMMAND_ERROR_IS_FATAL ANY)
string(REPLACE "\n" ";" sizes "${output}")
if(NOT sizes STREQUAL EXPECTED_SIZES)
    message(FATAL_ERROR "Unexpected --list-sizes output: ${output}")
endif()

foreach(size IN LISTS sizes)
    set(bmp "cli-${size}.bmp")
    execute_process(COMMAND "${SIM}" --size "${size}" --example settings --page home
                    --snapshot "${bmp}" COMMAND_ERROR_IS_FATAL ANY)
    # The BMP header stores width and height as little-endian integers.
    file(READ "${bmp}" header OFFSET 18 LIMIT 8 HEX)
    foreach(axis IN ITEMS width height)
        string(SUBSTRING "${header}" 0 2 low)
        string(SUBSTRING "${header}" 2 2 high)
        math(EXPR ${axis} "0x${high}${low}")
        string(SUBSTRING "${header}" 8 -1 header)
    endforeach()
    if(NOT "${width}x${height}" STREQUAL size)
        message(FATAL_ERROR "${bmp} has dimensions ${width}x${height}")
    endif()
endforeach()

execute_process(COMMAND "${SIM}" --snapshot cli-default.bmp COMMAND_ERROR_IS_FATAL ANY)
execute_process(COMMAND "${CMAKE_COMMAND}" -E compare_files cli-default.bmp cli-320x480.bmp
                COMMAND_ERROR_IS_FATAL ANY)

foreach(size IN ITEMS 360x480 800x800 0320x480 320X480 320x480px +320x480)
    execute_process(COMMAND "${SIM}" --size "${size}" --snapshot cli-invalid.bmp
                    RESULT_VARIABLE status ERROR_VARIABLE error)
    if(NOT status EQUAL 2 OR NOT error MATCHES "Invalid --size")
        message(FATAL_ERROR "Expected --size ${size} to fail with a size hint")
    endif()
endforeach()
