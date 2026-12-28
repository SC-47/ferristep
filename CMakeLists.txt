cmake_minimum_required(VERSION 3.21)
project(ferristep LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()

find_package(Qt6 REQUIRED COMPONENTS Core Gui Network Qml Quick QuickControls2 QuickTest Test)

# Everything but main.cpp, shared by the app and the tests, so each source
# compiles once and a new file in src/ needs no line here.
file(GLOB ferristep_sources CONFIGURE_DEPENDS src/*.cpp src/*.h)
list(REMOVE_ITEM ferristep_sources ${CMAKE_SOURCE_DIR}/src/main.cpp)
add_library(ferristep_core STATIC ${ferristep_sources})
target_include_directories(ferristep_core PUBLIC src)
target_link_libraries(ferristep_core PUBLIC
  Qt6::Core Qt6::Gui Qt6::Network Qt6::Qml Qt6::Quick Qt6::QuickControls2)
target_compile_options(ferristep_core PUBLIC -Wall -Wextra)

# The QML, translations, icon and lessons, embedded once for the app and the
# tests. en.json is what translators work from; its texts are already in the code.
file(GLOB ui_files CONFIGURE_DEPENDS src/*.qml src/i18n/*.json)
list(REMOVE_ITEM ui_files ${CMAKE_SOURCE_DIR}/src/i18n/en.json)
file(GLOB lesson_files CONFIGURE_DEPENDS lessons/*.md lessons/*.json lessons/en/*.md lessons/en/*.json)
qt_add_resources(ferristep_core ui PREFIX "/" BASE "${CMAKE_SOURCE_DIR}/src" FILES ${ui_files})
qt_add_resources(ferristep_core icon PREFIX "/" BASE "${CMAKE_SOURCE_DIR}/share" FILES share/ferristep.svg)
qt_add_resources(ferristep_core curriculum PREFIX "/" BASE "${CMAKE_SOURCE_DIR}" FILES ${lesson_files})

add_executable(ferristep src/main.cpp)
target_link_libraries(ferristep PRIVATE ferristep_core)

enable_testing()
foreach(target ferristep_tests course_tests)
  add_executable(${target} tests/${target}.cpp)
  target_link_libraries(${target} PRIVATE ferristep_core Qt6::QuickTest Qt6::Test)
  target_compile_definitions(${target} PRIVATE CARGO_FIXTURE_DIR="${CMAKE_SOURCE_DIR}/tests/fixtures/cargo")
  add_test(NAME ${target} COMMAND ${target})
endforeach()
set_tests_properties(ferristep_tests PROPERTIES ENVIRONMENT QT_QPA_PLATFORM=offscreen)

# `cmake --install build --prefix ~/.local` puts the app in the launcher
# before it is packaged; a package installs the same files under /usr.
include(GNUInstallDirs)
install(TARGETS ferristep RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(FILES share/ferristep.desktop DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
install(FILES share/ferristep.svg DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps)
install(FILES LICENSE DESTINATION ${CMAKE_INSTALL_DATADIR}/licenses/ferristep)
