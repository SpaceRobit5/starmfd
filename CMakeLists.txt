cmake_minimum_required(VERSION 3.21)
project(starmfd LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()

find_package(Qt6 REQUIRED COMPONENTS Core Gui Network Qml Quick QuickControls2 DBus Test)
find_package(PkgConfig REQUIRED)
pkg_check_modules(NGHTTP2 REQUIRED IMPORTED_TARGET libnghttp2)

# Everything but main.cpp, shared by the app and the tests, so each source
# compiles once and a new file in src/ needs no line here.
file(GLOB starmfd_sources CONFIGURE_DEPENDS src/*.cpp src/*.h)
list(REMOVE_ITEM starmfd_sources ${CMAKE_SOURCE_DIR}/src/main.cpp)
add_library(starmfd_core STATIC ${starmfd_sources})
target_include_directories(starmfd_core PUBLIC src)
target_link_libraries(starmfd_core PUBLIC
  Qt6::Core Qt6::Gui Qt6::Network Qt6::Qml Qt6::Quick Qt6::QuickControls2 Qt6::DBus PkgConfig::NGHTTP2)
target_compile_options(starmfd_core PUBLIC -Wall -Wextra)

add_executable(starmfd src/main.cpp src/resources.qrc)
target_link_libraries(starmfd PRIVATE starmfd_core)

# The tests load the real Main.qml, so they carry the resources too.
enable_testing()
add_executable(starmfd_tests tests/starmfd_tests.cpp src/resources.qrc)
target_link_libraries(starmfd_tests PRIVATE starmfd_core Qt6::Test)
add_test(NAME starmfd_tests COMMAND starmfd_tests)
set_tests_properties(starmfd_tests PROPERTIES ENVIRONMENT QT_QPA_PLATFORM=offscreen)

# `cmake --install build --prefix ~/.local` puts the app in the launcher
# before it is packaged; a package installs the same files under /usr.
include(GNUInstallDirs)
install(TARGETS starmfd RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(FILES share/starmfd.desktop DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
install(FILES share/starmfd.svg DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps)
install(FILES LICENSE DESTINATION ${CMAKE_INSTALL_DATADIR}/licenses/starmfd)
