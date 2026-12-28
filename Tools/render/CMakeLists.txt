add_executable(parh_render main.cpp)
target_link_libraries(parh_render PRIVATE ParhelionCore)
# The wavetable library beside it, as beside the program (28.12.2026): a build with PARH_SHIP knows no other place, and went on
# without a word with the built-in waves; the sound check's golden levels were recorded that way.
add_custom_command(TARGET parh_render POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different "${CMAKE_SOURCE_DIR}/Core/data/library.phoswt"
            "$<TARGET_FILE_DIR:parh_render>/library.phoswt"
    VERBATIM)
if(MSVC)
    target_compile_options(parh_render PRIVATE /W4 /permissive- /utf-8)
    target_compile_definitions(parh_render PRIVATE _CRT_SECURE_NO_WARNINGS)
endif()

# Into bin/<preset> after every build (cmake/Family.cmake, 01.10.2026).
family_bin(parh_render)
