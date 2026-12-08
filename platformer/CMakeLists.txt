add_executable(${PROJECT_NAME}
    main.cpp
    scenes/GameScene.cpp
    scenes/MenuScene.cpp
    scenes/PauseScene.cpp
    scenes/VictoryScene.cpp
)

target_include_directories(${PROJECT_NAME} PUBLIC
    ${CMAKE_SOURCE_DIR}/engine
    ${CMAKE_CURRENT_SOURCE_DIR}
)
target_compile_features(${PROJECT_NAME} PRIVATE cxx_std_20)
target_link_libraries(${PROJECT_NAME} PRIVATE ECS)
enable_warnings(${PROJECT_NAME})
