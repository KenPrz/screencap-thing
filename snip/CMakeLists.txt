cmake_minimum_required(VERSION 3.22)
project(screencap-thing VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()

include(GNUInstallDirs)
find_package(Qt6 REQUIRED COMPONENTS Widgets DBus)
find_package(PkgConfig REQUIRED)
pkg_check_modules(XCB REQUIRED IMPORTED_TARGET xcb)

add_executable(screencap-thing main.cpp snipper.cpp overlay.cpp toolbar.cpp toast.cpp windows.cpp)
target_compile_options(screencap-thing PRIVATE -Wall -Wextra)
target_link_libraries(screencap-thing PRIVATE Qt6::Widgets Qt6::DBus PkgConfig::XCB)

foreach(f screencap-thing.desktop screencap-thing-autostart.desktop io.github.KenPrz.ScreencapThing.service)
  configure_file(data/${f}.in ${f} @ONLY)
endforeach()

install(TARGETS screencap-thing RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(FILES ${CMAKE_CURRENT_BINARY_DIR}/screencap-thing.desktop
        DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
install(FILES ${CMAKE_CURRENT_BINARY_DIR}/io.github.KenPrz.ScreencapThing.service
        DESTINATION ${CMAKE_INSTALL_DATADIR}/dbus-1/services)
install(FILES ${CMAKE_CURRENT_BINARY_DIR}/screencap-thing-autostart.desktop
        DESTINATION /etc/xdg/autostart RENAME screencap-thing.desktop)
install(FILES ../LICENSE DESTINATION ${CMAKE_INSTALL_DATADIR}/doc/screencap-thing RENAME copyright)

set(CPACK_GENERATOR DEB)
set(CPACK_PACKAGING_INSTALL_PREFIX /usr)
set(CPACK_PACKAGE_CONTACT "KenPrz")
set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "Minimal background screen snipping tool for X11")
set(CPACK_DEBIAN_FILE_NAME DEB-DEFAULT)
set(CPACK_DEBIAN_PACKAGE_SECTION graphics)
set(CPACK_DEBIAN_PACKAGE_SHLIBDEPS ON)
set(CPACK_STRIP_FILES ON)
include(CPack)
