cmake_minimum_required(VERSION 3.19)
project(DLBROEPRS01_D-Programmierung-in-C-und-CPP LANGUAGES CXX)

find_package(Qt6 6.7 REQUIRED COMPONENTS Core Widgets SerialPort Concurrent)

qt_standard_project_setup()

qt_add_executable(DLBROEPRS01_D-Programmierung-in-C-und-CPP
    WIN32 MACOSX_BUNDLE
    main.cpp
    mainwindow.cpp
    mainwindow.h
    mainwindow.ui
    serialmanager.h serialmanager.cpp
    datalogger.h datalogger.cpp
    resources.qrc
    protocol.h
    protocol.cpp
    icons/Logo512x512.png
)

if(WIN32)
    enable_language(RC)
    set(APP_RC "${CMAKE_CURRENT_BINARY_DIR}/app.rc")
    file(GENERATE OUTPUT "${APP_RC}" CONTENT "IDI_ICON1 ICON \"${CMAKE_CURRENT_SOURCE_DIR}/icons/Logo32x32.ico\"\n")
    target_sources(DLBROEPRS01_D-Programmierung-in-C-und-CPP PRIVATE "${APP_RC}")
endif()

target_link_libraries(DLBROEPRS01_D-Programmierung-in-C-und-CPP
    PRIVATE
        Qt::Core
        Qt::Widgets
        Qt::SerialPort
        Qt::Concurrent
)

install(TARGETS DLBROEPRS01_D-Programmierung-in-C-und-CPP
    BUNDLE  DESTINATION .
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
)

qt_generate_deploy_app_script(
    TARGET DLBROEPRS01_D-Programmierung-in-C-und-CPP
    OUTPUT_SCRIPT deploy_script
    NO_UNSUPPORTED_PLATFORM_ERROR
)
install(SCRIPT ${deploy_script})
