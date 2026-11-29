cvx_generate(cvxt_generated ${CMAKE_CURRENT_SOURCE_DIR}/config.json)

target_compile_definitions(cvxt_generated PRIVATE
    cvx_malloc=cvxt_malloc
    cvx_realloc=cvxt_realloc
)
target_link_libraries(cvxt_generated PRIVATE cvxt)

add_library(cvxt STATIC
    src/cvxt_alloc.c
    src/cvxt_funcs.c
)
target_include_directories(cvxt PUBLIC
    include
    ${PROJECT_SOURCE_DIR}
)

set(CVXT_TESTS
    dynamic_array
    hamt
    linked_list
    segment_tree
)

foreach(ds IN LISTS CVXT_TESTS)
    add_executable(${ds}_tests src/${ds}_tests.c)
    target_link_libraries(${ds}_tests PRIVATE cvxt_generated cvxt)
    target_include_directories(${ds}_tests PRIVATE include)
    set_target_properties(${ds}_tests PROPERTIES
        C_STANDARD 23
        C_STANDARD_REQUIRED ON
    )
    add_test(NAME ${ds} COMMAND ${ds}_tests)
endforeach()
