cvx_generate(cvxb_generated ${CMAKE_CURRENT_SOURCE_DIR}/config.json)

add_library(cvxb STATIC
    src/cvxb_bench.c
    src/cvxb_random.c
    src/cvxb_funcs.c
)
target_include_directories(cvxb PUBLIC
    include
)

set(CVXB_BENCH
    hamt
    heap
)

foreach(ds IN LISTS CVXB_BENCH)
    add_executable(${ds}_bench src/${ds}_bench.c)
    target_link_libraries(${ds}_bench PRIVATE cvxb_generated cvxb)
    target_include_directories(${ds}_bench PRIVATE include)
    set_target_properties(${ds}_bench PROPERTIES
        C_STANDARD 23
        C_STANDARD_REQUIRED ON
    )
    add_test(NAME ${ds} COMMAND ${ds}_bench)
endforeach()

