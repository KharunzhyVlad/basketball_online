cmake_minimum_required(VERSION 3.16)
project(BSUBasketball VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

find_package(Qt6 REQUIRED COMPONENTS Core Widgets Multimedia Network Test)

add_library(BasketCore SHARED
    BasketCoreExport.h
    CoreLogic.h
    CoreLogic.cpp
)
target_compile_definitions(BasketCore PRIVATE BASKETCORE_LIBRARY)
target_link_libraries(BasketCore PUBLIC Qt6::Core)

add_executable(BSUBasketball
    main.cpp
    mainwindow.h
    mainwindow.cpp
    mainwindow.ui
    GameSceneWidget.h
    GameSceneWidget.cpp
    NetworkManager.h
    NetworkManager.cpp
    resources.qrc
)
target_link_libraries(BSUBasketball PRIVATE
    BasketCore
    Qt6::Widgets
    Qt6::Multimedia
    Qt6::Network
)

if(WIN32)
    # Иконка самого .exe (проводник, панель задач) и нативная безрамочная интеграция DWM
    target_sources(BSUBasketball PRIVATE app.rc)
    target_link_libraries(BSUBasketball PRIVATE dwmapi user32)
    add_custom_command(TARGET BSUBasketball POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
        $<TARGET_FILE:BasketCore>
        $<TARGET_FILE_DIR:BSUBasketball>
    )
endif()

enable_testing()
add_executable(BasketTests tests/TestCoreLogic.cpp)
target_link_libraries(BasketTests PRIVATE BasketCore Qt6::Test)
add_test(NAME CoreLogicTests COMMAND BasketTests)

add_executable(NetworkTests tests/TestNetwork.cpp NetworkManager.h NetworkManager.cpp)
target_link_libraries(NetworkTests PRIVATE Qt6::Network Qt6::Test)
add_test(NAME NetworkTests COMMAND NetworkTests)
