find_package(PkgConfig REQUIRED)
pkg_check_modules(BDWGC REQUIRED IMPORTED_TARGET bdw-gc)

cvx_generate(alloc_generated ${CMAKE_CURRENT_SOURCE_DIR}/config.json)
target_include_directories(alloc_generated PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(alloc_generated PUBLIC PkgConfig::BDWGC)

add_executable(alloc_example main.c arena.c)
target_link_libraries(alloc_example PRIVATE alloc_generated)
set_target_properties(alloc_example PROPERTIES
    C_STANDARD 23
    C_STANDARD_REQUIRED ON
)
