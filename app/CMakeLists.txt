cmake_minimum_required(VERSION 3.21)
project(erazer-control VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()

find_package(Qt6 REQUIRED COMPONENTS Widgets Network)
find_package(PkgConfig REQUIRED)
pkg_check_modules(XKB REQUIRED IMPORTED_TARGET xkbcommon)

add_executable(erazer-control
  src/main.cpp
  src/device.cpp
  src/controller.cpp
  src/mainwindow.cpp
  src/preview.cpp
  src/colorwheel.cpp
  src/widgets.cpp
  src/sysstats.cpp
  src/icons.cpp
  src/kblayout.cpp
  src/i18n.cpp
  src/cli.cpp
  icons.qrc
)
target_compile_definitions(erazer-control PRIVATE APP_VERSION="${PROJECT_VERSION}" QT_NO_KEYWORDS)
target_link_libraries(erazer-control PRIVATE Qt6::Widgets Qt6::Network PkgConfig::XKB ${CMAKE_DL_LIBS})
if(CMAKE_BUILD_TYPE STREQUAL "Release")
  target_link_options(erazer-control PRIVATE -s)
endif()

install(TARGETS erazer-control RUNTIME DESTINATION bin)
install(FILES erazer-control.desktop DESTINATION share/applications)
install(DIRECTORY icons/hicolor DESTINATION share/icons)
# Distribution packages install the udev rule so users can reach the RGB controller without root.
option(INSTALL_UDEV_RULE "Install the udev rule into lib/udev/rules.d" OFF)
if(INSTALL_UDEV_RULE)
  install(FILES ../udev/99-erazer-kbd.rules DESTINATION lib/udev/rules.d)
endif()
# `erazer` = the same binary in CLI mode (it checks its own name)
install(CODE "execute_process(COMMAND \${CMAKE_COMMAND} -E create_symlink erazer-control \"\$ENV{DESTDIR}\${CMAKE_INSTALL_PREFIX}/bin/erazer\")")
