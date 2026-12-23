# parh_tunebench (23.12.2026): every factory preset of a synth playing one note, for Tools/tuning_audit.py -- where the
# energy of a sound lies against the pitch of its note (after Phosphene's phos_tunebench of 10.11.2026).
add_executable(parh_tunebench main.cpp)
target_link_libraries(parh_tunebench PRIVATE ParhelionCore)
if(MSVC)
    target_compile_options(parh_tunebench PRIVATE /W4 /permissive- /utf-8)
    target_compile_definitions(parh_tunebench PRIVATE _CRT_SECURE_NO_WARNINGS)
endif()
