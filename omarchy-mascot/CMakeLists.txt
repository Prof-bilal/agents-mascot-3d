cmake_minimum_required(VERSION 3.22)
project(omarchy-mascot VERSION 0.2.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(GNUInstallDirs)

find_package(Qt6 6.5 REQUIRED COMPONENTS
    Core
    Gui
    Network
    Quick
    Svg
    Test
)
find_package(LayerShellQt REQUIRED)
find_package(PkgConfig REQUIRED)
pkg_check_modules(WAYLAND_CLIENT REQUIRED IMPORTED_TARGET wayland-client)
pkg_check_modules(VTERM REQUIRED IMPORTED_TARGET vterm)

qt_standard_project_setup(REQUIRES 6.5)

add_library(omarchy_mascot_core STATIC
    src/ThemeLoader.h
    src/ThemeLoader.cpp
    src/OverlayController.h
    src/OverlayController.cpp
    src/PhysicsEngine.h
    src/PhysicsEngine.cpp
    src/IconTextureProvider.h
    src/IconTextureProvider.cpp
    src/ArenaEngine.h
    src/ArenaEngine.cpp
    src/ManifestLoader.h
    src/ManifestLoader.cpp
    src/IStreamAdapter.h
    src/adapters/ClaudeCodeAdapter.h
    src/adapters/ClaudeCodeAdapter.cpp
    src/adapters/RawTailAdapter.h
    src/adapters/RawTailAdapter.cpp
    src/CliRunner.h
    src/CliRunner.cpp
    src/PtyTerminal.h
    src/PtyTerminal.cpp
)

target_include_directories(omarchy_mascot_core PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/src
)

target_compile_definitions(omarchy_mascot_core PUBLIC
    OMARCHY_MASCOT_DATA_DIR="${CMAKE_INSTALL_FULL_DATADIR}/omarchy-mascot"
    OMARCHY_MASCOT_SOURCE_DATA_DIR="${CMAKE_CURRENT_SOURCE_DIR}/data"
    OMARCHY_MASCOT_SPRITES_DIR="${CMAKE_CURRENT_SOURCE_DIR}/data/sprites"
    OMARCHY_MASCOT_INSTALLED_SPRITES_DIR="${CMAKE_INSTALL_FULL_DATADIR}/omarchy-mascot/sprites"
)

target_compile_options(omarchy_mascot_core PRIVATE
    -Wall -Wextra -Wpedantic
)

target_link_libraries(omarchy_mascot_core PUBLIC
    Qt6::Core
    Qt6::Gui
    Qt6::Network
    Qt6::Quick
    Qt6::Svg
    LayerShellQt::Interface
    PkgConfig::WAYLAND_CLIENT
    PkgConfig::VTERM
    util
)

qt_add_executable(omarchy-mascot
    src/main.cpp
)

target_compile_options(omarchy-mascot PRIVATE
    -Wall -Wextra -Wpedantic
)

qt_add_qml_module(omarchy-mascot
    URI OmarchyMascot
    VERSION 1.0
    QML_FILES
        qml/Main.qml
        qml/MascotBalloon.qml
        qml/ChatBar.qml
)

target_link_libraries(omarchy-mascot PRIVATE
    omarchy_mascot_core
)

install(TARGETS omarchy-mascot
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)
install(FILES data/agents.json
    DESTINATION ${CMAKE_INSTALL_DATADIR}/omarchy-mascot
)
install(DIRECTORY data/sprites
    DESTINATION ${CMAKE_INSTALL_DATADIR}/omarchy-mascot
)
install(FILES data/omarchy-mascot.desktop
    DESTINATION ${CMAKE_INSTALL_DATADIR}/applications
)
install(FILES data/sprites/claude.svg
    DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps
    RENAME omarchy-mascot.svg
)

enable_testing()

add_executable(test_physics tests/test_physics.cpp)
target_compile_options(test_physics PRIVATE -Wall -Wextra -Wpedantic)
target_link_libraries(test_physics PRIVATE omarchy_mascot_core Qt6::Test)
add_test(NAME test_physics COMMAND test_physics)

add_executable(test_icon_pillow tests/test_icon_pillow.cpp)
target_compile_options(test_icon_pillow PRIVATE -Wall -Wextra -Wpedantic)
target_link_libraries(test_icon_pillow PRIVATE omarchy_mascot_core Qt6::Test)
add_test(NAME test_icon_pillow COMMAND test_icon_pillow)

add_executable(test_adapters tests/test_adapters.cpp)
target_compile_definitions(test_adapters PRIVATE
    TEST_FIXTURES_DIR="${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
)
target_compile_options(test_adapters PRIVATE -Wall -Wextra -Wpedantic)
target_link_libraries(test_adapters PRIVATE omarchy_mascot_core Qt6::Test)
add_test(NAME test_adapters COMMAND test_adapters)

add_executable(test_manifest tests/test_manifest.cpp)
target_compile_options(test_manifest PRIVATE -Wall -Wextra -Wpedantic)
target_link_libraries(test_manifest PRIVATE omarchy_mascot_core Qt6::Test)
add_test(NAME test_manifest COMMAND test_manifest)

add_executable(test_runner tests/test_runner.cpp)
target_compile_definitions(test_runner PRIVATE
    TEST_MOCK_CLI="${CMAKE_CURRENT_SOURCE_DIR}/tests/mock_cli.py"
)
target_compile_options(test_runner PRIVATE -Wall -Wextra -Wpedantic)
target_link_libraries(test_runner PRIVATE omarchy_mascot_core Qt6::Test)
add_test(NAME test_runner COMMAND test_runner)

add_executable(test_arena tests/test_arena.cpp)
target_compile_options(test_arena PRIVATE -Wall -Wextra -Wpedantic)
target_link_libraries(test_arena PRIVATE omarchy_mascot_core Qt6::Test)
add_test(NAME test_arena COMMAND test_arena)

add_executable(test_pty tests/test_pty.cpp)
target_compile_options(test_pty PRIVATE -Wall -Wextra -Wpedantic)
target_link_libraries(test_pty PRIVATE omarchy_mascot_core Qt6::Test)
add_test(NAME test_pty COMMAND test_pty)
