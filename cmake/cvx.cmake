function(cvx_generate target config)
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
        ${config}
    )

    execute_process(
        COMMAND ${Python3_EXECUTABLE} cvx_generator.py
            --config ${config}
            --compiler gcc
            --list-outputs
            --output ${CMAKE_CURRENT_BINARY_DIR}/generated
        WORKING_DIRECTORY ${PROJECT_SOURCE_DIR}
        OUTPUT_VARIABLE outs
        OUTPUT_STRIP_TRAILING_WHITESPACE
    )

    string(REPLACE "\n" ";" outs "${outs}")
    foreach(out IN LISTS outs)
        message(STATUS "${out}")
    endforeach()

    set(sources "${outs}")
    list(FILTER sources INCLUDE REGEX "\\.c$")

    file(GLOB templates CONFIGURE_DEPENDS
        ${PROJECT_SOURCE_DIR}/cvx/templates/*.h
        ${PROJECT_SOURCE_DIR}/cvx/templates/*.c
    )

    add_custom_command(
        OUTPUT ${outs}
        COMMAND ${Python3_EXECUTABLE} ${PROJECT_SOURCE_DIR}/cvx_generator.py
            --config ${config}
            --compiler gcc
            --output ${CMAKE_CURRENT_BINARY_DIR}/generated
        DEPENDS ${templates}
            ${PROJECT_SOURCE_DIR}/cvx_generator.py
            ${PROJECT_SOURCE_DIR}/cvx/names.h
            ${config}
    )

    add_library(${target} STATIC ${sources})
    target_include_directories(${target} PUBLIC
        ${CMAKE_CURRENT_BINARY_DIR}/generated/includes
        ${PROJECT_SOURCE_DIR}
    )
endfunction()
