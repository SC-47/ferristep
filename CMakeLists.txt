cmake_minimum_required(VERSION 3.21)
project(ferristep LANGUAGES CXX)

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
file(GLOB ferristep_sources CONFIGURE_DEPENDS src/*.cpp src/*.h)
list(REMOVE_ITEM ferristep_sources ${CMAKE_SOURCE_DIR}/src/main.cpp)
add_library(ferristep_core STATIC ${ferristep_sources})
target_include_directories(ferristep_core PUBLIC src)
target_link_libraries(ferristep_core PUBLIC
  Qt6::Core Qt6::Gui Qt6::Network Qt6::Qml Qt6::Quick Qt6::QuickControls2 Qt6::DBus)
target_compile_options(ferristep_core PUBLIC -Wall -Wextra)

add_executable(ferristep src/main.cpp src/resources.qrc)
target_link_libraries(ferristep PRIVATE ferristep_core)

# The tests load the real Main.qml, so they carry the resources too.
enable_testing()
add_executable(ferristep_tests tests/ferristep_tests.cpp src/resources.qrc)
target_link_libraries(ferristep_tests PRIVATE ferristep_core Qt6::Test)
add_test(NAME ferristep_tests COMMAND ferristep_tests)
set_tests_properties(ferristep_tests PROPERTIES ENVIRONMENT QT_QPA_PLATFORM=offscreen)

add_executable(course_tests tests/course_tests.cpp)
target_link_libraries(course_tests PRIVATE ferristep_core Qt6::Test)
add_test(NAME course_tests COMMAND course_tests)
foreach(target ferristep_tests course_tests)
  target_compile_definitions(${target} PRIVATE CARGO_FIXTURE_DIR="${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/cargo")
endforeach()

file(GLOB lesson_files CONFIGURE_DEPENDS lessons/*.md lessons/*.json lessons/en/*.md lessons/en/*.json)
foreach(target ferristep ferristep_tests course_tests)
  qt_add_resources(${target} ${target}_curriculum PREFIX "/" BASE "${CMAKE_CURRENT_SOURCE_DIR}" FILES ${lesson_files})
endforeach()

# `cmake --install build --prefix ~/.local` puts the app in the launcher
# before it is packaged; a package installs the same files under /usr.
include(GNUInstallDirs)
install(TARGETS ferristep RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(FILES share/ferristep.desktop DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
install(FILES share/ferristep.svg DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps)
install(FILES LICENSE DESTINATION ${CMAKE_INSTALL_DATADIR}/licenses/ferristep)
