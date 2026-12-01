add_executable(logic_tests
    test_main.cpp
    test_level.cpp
    test_raycaster.cpp
    test_mods_and_walls.cpp
    test_entities.cpp
    test_rules.cpp
)
target_link_libraries(logic_tests PRIVATE square_wave_logic)
target_compile_definitions(logic_tests PRIVATE SQUARE_WAVE_ASSETS="${PROJECT_SOURCE_DIR}/assets")

add_test(NAME logic_tests COMMAND logic_tests)
