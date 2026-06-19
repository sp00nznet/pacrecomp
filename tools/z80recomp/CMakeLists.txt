# z80recomp - the Namco Pac-Man static-recompiler CLI.
add_executable(z80recomp
    main.c
    decode.c
    analyze.c
    emit.c
)
target_link_libraries(z80recomp PRIVATE pacrecomp)
set_target_properties(z80recomp PROPERTIES C_STANDARD 11 C_STANDARD_REQUIRED ON)
target_include_directories(z80recomp PRIVATE ${PROJECT_SOURCE_DIR}/include)
if(MSVC)
    target_compile_options(z80recomp PRIVATE /W3)
else()
    target_compile_options(z80recomp PRIVATE -Wall -Wextra)
endif()
