cmake_minimum_required(VERSION 3.16)

project(car-core VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

option(CORE_BUILD_TESTS "Build the frame and state tests" ON)

find_package(Qt6 6.2 REQUIRED COMPONENTS Core Gui Qml Quick)

set(CMAKE_AUTOMOC ON)

# Everything except the window: state and rules, CAN frames, CAN socket.
add_library(core_lib STATIC
    src/car_state.cpp
    src/car_state.h
    src/bus_monitor.cpp
    src/bus_monitor.h
    src/core_link.cpp
    src/core_link.h
    src/display_settings.cpp
    src/display_settings.h
    src/local_body.cpp
    src/local_body.h
    src/can/frames.cpp
    src/can/frames.h
    src/can/can_socket.cpp
    src/can/can_socket.h
)
target_include_directories(core_lib PUBLIC src)
target_link_libraries(core_lib PUBLIC Qt6::Core)
target_compile_definitions(core_lib PUBLIC QT_NO_KEYWORDS)
target_compile_options(core_lib PRIVATE -Wall -Wextra -Wpedantic)

add_executable(car-core src/main.cpp)

qt_add_resources(car-core "core_qml"
    PREFIX "/"
    FILES
        qtquickcontrols2.conf
        qml/Main.qml
        qml/style/Theme.qml
        qml/Icons.js
        qml/Icon.qml
        qml/StatusBar.qml
        qml/ClimateBar.qml
        qml/Notice.qml
        qml/CarView.qml
        qml/Home.qml
        qml/Tile.qml
        qml/Sheet.qml
        qml/Service.qml
        qml/sheets/LightsSheet.qml
        qml/sheets/WindowsSheet.qml
        qml/sheets/DriveSheet.qml
        qml/controls/PanelButton.qml
        qml/controls/Segmented.qml
        qml/controls/LevelSlider.qml
)

target_link_libraries(car-core PRIVATE core_lib Qt6::Gui Qt6::Qml Qt6::Quick)
target_compile_definitions(car-core PRIVATE CORE_VERSION="${PROJECT_VERSION}")
target_compile_options(car-core PRIVATE -Wall -Wextra -Wpedantic)

install(TARGETS car-core RUNTIME DESTINATION bin)

if(CORE_BUILD_TESTS)
    find_package(Qt6 REQUIRED COMPONENTS Test)
    enable_testing()
    add_executable(car_test tests/car_test.cpp)
    target_link_libraries(car_test PRIVATE core_lib Qt6::Test)
    add_test(NAME car COMMAND car_test)
endif()
