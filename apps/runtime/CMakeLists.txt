qt_add_executable(deskbud-runtime
    main.cpp
    CompanionItem.h CompanionItem.cpp
    CompanionWindow.h CompanionWindow.cpp
    MenuStyle.h MenuStyle.cpp
    PerformanceMonitor.h PerformanceMonitor.cpp
    RuntimeController.h RuntimeController.cpp
    RuntimeMenus.h RuntimeMenus.cpp
    ${CMAKE_SOURCE_DIR}/resources/icons/icons.qrc)
set_target_properties(deskbud-runtime PROPERTIES OUTPUT_NAME DeskBud AUTORCC ON WIN32_EXECUTABLE ON)
target_link_libraries(deskbud-runtime PRIVATE
    deskbud_engine deskbud_platform deskbud_warnings Qt6::Widgets Qt6::Quick Qt6::Svg)

if(WIN32)
    target_sources(deskbud-runtime PRIVATE deskbud.rc)
    if(DESKBUD_DEPLOY_QT)
        # Lets the build output run from Explorer without Qt on PATH.
        get_target_property(_qmake Qt6::qmake IMPORTED_LOCATION)
        get_filename_component(_qt_bin ${_qmake} DIRECTORY)
        add_custom_command(TARGET deskbud-runtime POST_BUILD
            COMMAND ${_qt_bin}/windeployqt.exe --verbose 0 --no-translations --no-compiler-runtime
                    --no-opengl-sw --no-system-dxc-compiler --skip-plugin-types qmltooling,generic,networkinformation,tls
                    $<TARGET_FILE:deskbud-runtime>
            COMMENT "Deploying the Qt runtime")
    endif()
endif()
