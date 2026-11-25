cmake_minimum_required(VERSION 3.21)
project(ferrous LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()

find_package(Qt6 REQUIRED COMPONENTS Core Gui Network Qml Quick QuickControls2 DBus Test)

# Everything but main.cpp, shared by the app and the tests, so each source
# compiles once and a new file in src/ needs no line here.
file(GLOB ferrous_sources CONFIGURE_DEPENDS src/*.cpp src/*.h)
list(REMOVE_ITEM ferrous_sources ${CMAKE_SOURCE_DIR}/src/main.cpp)
add_library(ferrous_core STATIC ${ferrous_sources})
target_include_directories(ferrous_core PUBLIC src)
target_link_libraries(ferrous_core PUBLIC
  Qt6::Core Qt6::Gui Qt6::Network Qt6::Qml Qt6::Quick Qt6::QuickControls2 Qt6::DBus)
target_compile_options(ferrous_core PUBLIC -Wall -Wextra)

add_executable(ferrous src/main.cpp src/resources.qrc)
target_link_libraries(ferrous PRIVATE ferrous_core)

# The tests load the real Main.qml, so they carry the resources too.
enable_testing()
add_executable(ferrous_tests tests/ferrous_tests.cpp src/resources.qrc)
target_link_libraries(ferrous_tests PRIVATE ferrous_core Qt6::Test)
add_test(NAME ferrous_tests COMMAND ferrous_tests)
set_tests_properties(ferrous_tests PROPERTIES ENVIRONMENT QT_QPA_PLATFORM=offscreen)

add_executable(course_tests tests/course_tests.cpp)
target_link_libraries(course_tests PRIVATE ferrous_core Qt6::Test)
add_test(NAME course_tests COMMAND course_tests)

file(GLOB lesson_files CONFIGURE_DEPENDS lessons/*.md lessons/*.json)
foreach(target ferrous ferrous_tests course_tests)
  qt_add_resources(${target} ${target}_curriculum PREFIX "/" BASE "${CMAKE_CURRENT_SOURCE_DIR}" FILES ${lesson_files})
endforeach()

# `cmake --install build --prefix ~/.local` puts the app in the launcher
# before it is packaged; a package installs the same files under /usr.
include(GNUInstallDirs)
install(TARGETS ferrous RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(FILES share/ferrous.desktop DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
install(FILES share/ferrous.svg DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps)
install(FILES LICENSE DESTINATION ${CMAKE_INSTALL_DATADIR}/licenses/ferrous)
