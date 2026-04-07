cmake_minimum_required(VERSION 3.16)

project(mbus_tester VERSION 0.1 LANGUAGES CXX)

set(CMAKE_AUTOMOC ON)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets SerialPort StateMachine SerialBus)

qt_add_executable(appmbus_tester
    main.cpp
    Lang.h
    ModbusSerial.h      ModbusSerial.cpp
    RuleModel.h         RuleModel.cpp
    ModbusStateMachine.h ModbusStateMachine.cpp
    ModbusController.h  ModbusController.cpp
    MainWindow.h       MainWindow.cpp
)

set_target_properties(appmbus_tester PROPERTIES
    MACOSX_BUNDLE_BUNDLE_VERSION ${PROJECT_VERSION}
    MACOSX_BUNDLE_SHORT_VERSION_STRING ${PROJECT_VERSION_MAJOR}.${PROJECT_VERSION_MINOR}
    MACOSX_BUNDLE TRUE
    WIN32_EXECUTABLE TRUE
)

target_link_libraries(appmbus_tester
    PRIVATE
        Qt6::Widgets
        Qt6::SerialPort
        Qt6::StateMachine
        Qt6::SerialBus
)

include(GNUInstallDirs)
install(TARGETS appmbus_tester
    BUNDLE DESTINATION .
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)
