add_library(deskbud_platform STATIC interfaces/DesktopPlatform.h)
target_include_directories(deskbud_platform PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/interfaces)
target_link_libraries(deskbud_platform PUBLIC deskbud_engine Qt6::Gui PRIVATE deskbud_warnings)

if(WIN32)
    target_sources(deskbud_platform PRIVATE
        windows/WindowsPlatform.h windows/WindowsPlatform.cpp
        windows/WindowsInputRegion.h windows/WindowsInputRegion.cpp)
    target_link_libraries(deskbud_platform PRIVATE user32 gdi32 dwmapi shcore psapi)
elseif(UNIX AND NOT APPLE)
    find_package(PkgConfig REQUIRED)
    pkg_check_modules(XCB REQUIRED IMPORTED_TARGET xcb xcb-shape)
    target_sources(deskbud_platform PRIVATE
        linux/LinuxPlatform.h linux/LinuxPlatform.cpp
        linux/WindowInputRegion.h linux/WindowInputRegion.cpp)
    target_link_libraries(deskbud_platform PRIVATE PkgConfig::XCB)
endif()
