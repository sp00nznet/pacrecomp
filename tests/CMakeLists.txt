# Unit tests - synthetic inputs only, no ROM data. Run with `ctest`.
add_executable(test_decode
    test_decode.c
    ${CMAKE_SOURCE_DIR}/tools/z80recomp/decode.c
)
target_include_directories(test_decode PRIVATE ${CMAKE_SOURCE_DIR}/tools/z80recomp)

add_executable(test_rt test_rt.c)
target_link_libraries(test_rt PRIVATE pacrecomp)

foreach(t test_decode test_rt)
    set_target_properties(${t} PROPERTIES C_STANDARD 11 C_STANDARD_REQUIRED ON)
    add_test(NAME ${t} COMMAND ${t})
endforeach()
