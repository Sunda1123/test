cmake_minimum_required(VERSION 3.20)
project(gameEngine LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(SDL3_DIR "${CMAKE_CURRENT_SOURCE_DIR}/third_party/SDL3" CACHE PATH "SDL3 SDK root")
if(NOT EXISTS "${SDL3_DIR}/include/SDL3/SDL.h")
    message(FATAL_ERROR "SDL3 SDK not found at ${SDL3_DIR}")
endif()

add_library(SDL3::SDL3 SHARED IMPORTED)
set_target_properties(SDL3::SDL3 PROPERTIES
    IMPORTED_LOCATION "${SDL3_DIR}/bin/SDL3.dll"
    IMPORTED_IMPLIB "${SDL3_DIR}/lib/libSDL3.dll.a"
    INTERFACE_INCLUDE_DIRECTORIES "${SDL3_DIR}/include"
)

set(GAMEPLAY_SOURCES
    game/gameplay/GameData.cpp
    game/gameplay/Map/Map.cpp
    game/gameplay/World/World.cpp
    game/gameplay/Player/Player.cpp
    game/gameplay/Wave/WaveManager.cpp
    game/gameplay/Bullet/Bullet.cpp
    game/gameplay/Command/PlaceTowerCommand.cpp
    game/gameplay/Tower/Tower.cpp
    game/gameplay/Tower/ArrowTower.cpp
    game/gameplay/Tower/CannonTower.cpp
    game/gameplay/Tower/MagicTower.cpp
    game/gameplay/Tower/IceTower.cpp
    game/gameplay/Tower/TarTower.cpp
    game/gameplay/Tower/GoldTower.cpp
    game/gameplay/Tower/TowerFactory.cpp
    game/gameplay/Monster/Monster.cpp
    game/gameplay/Monster/MonsterFactory.cpp
    game/gameplay/Monster/OrdinaryMonster.cpp
    game/gameplay/Monster/TankMonster.cpp
    game/gameplay/Monster/FastMonster.cpp
    game/gameplay/Monster/SplitMonster.cpp
    game/gameplay/Monster/BomMonster.cpp
    game/gameplay/Monster/PoisonMonster.cpp
    game/gameplay/Monster/BossMonster.cpp
)

set(ENGINE_SOURCES
    engine/GameApp.cpp
    engine/Scene.cpp
    engine/SceneRegistry.cpp
    engine/UI/Button.cpp
    engine/UI/TextRenderer.cpp
    engine/UI/HealthBar.cpp
    engine/audio/Audio.cpp
    engine/fx/ParticleSystem.cpp
)

set(GAME_SOURCES
    main.cpp
    game/TowerDefenseApp.cpp
    game/UI/MainMenuScene.cpp
    game/UI/GameScene.cpp
    game/UI/GameSceneRender.cpp
    game/UI/ResultScene.cpp
    game/UI/SettingsScene.cpp
    game/UI/HUD.cpp
)

# 注意：这里必须用 OBJECT 而不是 STATIC。
# 塔/怪工厂靠"每个 .cpp 末尾的静态对象"自动报名；
# 静态库链接时会把"没人直接引用"的 .o 丢掉，报名代码就永远不执行。
# OBJECT 库把所有 .o 原样带进可执行文件，自注册才能正常工作。
add_library(gameplay OBJECT ${GAMEPLAY_SOURCES})
target_include_directories(gameplay PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(gameplay PUBLIC SDL3::SDL3)

add_executable(game ${ENGINE_SOURCES} ${GAME_SOURCES} $<TARGET_OBJECTS:gameplay>)
target_include_directories(game PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(game PRIVATE SDL3::SDL3 gdi32 user32)
set_target_properties(game PROPERTIES WIN32_EXECUTABLE TRUE OUTPUT_NAME game)
set_target_properties(game PROPERTIES OUTPUT_NAME game)

# Put runtime assets next to the exe (same behaviour as build.bat)
add_custom_command(TARGET game POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_FILE_DIR:game>/data"
    COMMAND ${CMAKE_COMMAND} -E copy_directory
            "${CMAKE_CURRENT_SOURCE_DIR}/game/data" "$<TARGET_FILE_DIR:game>/data"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${SDL3_DIR}/bin/SDL3.dll" "$<TARGET_FILE_DIR:game>/SDL3.dll"
)

# MinGW runtime DLLs (winpthread is still imported even with -static-libstdc++)
get_filename_component(MINGW_BIN "${CMAKE_CXX_COMPILER}" DIRECTORY)
foreach(runtime_dll libwinpthread-1.dll libstdc++-6.dll libgcc_s_seh-1.dll)
    if(EXISTS "${MINGW_BIN}/${runtime_dll}")
        add_custom_command(TARGET game POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                    "${MINGW_BIN}/${runtime_dll}" "$<TARGET_FILE_DIR:game>/${runtime_dll}")
    endif()
endforeach()

# ---------------- tests ----------------
enable_testing()
add_executable(gameplay_tests test/gameplay_tests.cpp $<TARGET_OBJECTS:gameplay>)
target_include_directories(gameplay_tests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(gameplay_tests PRIVATE SDL3::SDL3)
add_custom_command(TARGET gameplay_tests POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${SDL3_DIR}/bin/SDL3.dll" "$<TARGET_FILE_DIR:gameplay_tests>/SDL3.dll"
)
foreach(runtime_dll libwinpthread-1.dll libstdc++-6.dll libgcc_s_seh-1.dll)
    if(EXISTS "${MINGW_BIN}/${runtime_dll}")
        add_custom_command(TARGET gameplay_tests POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                    "${MINGW_BIN}/${runtime_dll}" "$<TARGET_FILE_DIR:gameplay_tests>/${runtime_dll}")
    endif()
endforeach()
add_test(NAME gameplay
         COMMAND gameplay_tests
         WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/project_root")
