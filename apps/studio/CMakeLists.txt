qt_add_executable(deskbud-studio
    main.cpp
    backend/AnimationEditor.h backend/AnimationEditor.cpp backend/AnimationKeys.cpp
    backend/CharacterEditor.h backend/CharacterEditor.cpp
    backend/ClipEdits.h backend/ClipEdits.cpp
    backend/ClipUses.h backend/ClipUses.cpp
    backend/IconProvider.h backend/IconProvider.cpp
    backend/Preferences.h backend/Preferences.cpp
    backend/RigEdits.h backend/RigEdits.cpp
    backend/RuntimeLink.h backend/RuntimeLink.cpp
    backend/StudioApp.h backend/StudioApp.cpp
    backend/Workshop.h backend/Workshop.cpp
    resources/studio.qrc
    ${CMAKE_SOURCE_DIR}/resources/fonts/fonts.qrc
    ${CMAKE_SOURCE_DIR}/resources/icons/icons.qrc)
set_target_properties(deskbud-studio PROPERTIES OUTPUT_NAME DeskBudStudio AUTORCC ON WIN32_EXECUTABLE ON)
target_include_directories(deskbud-studio PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/backend ${CMAKE_CURRENT_SOURCE_DIR}/preview)
target_link_libraries(deskbud-studio PRIVATE deskbud_ui deskbud_warnings Qt6::QuickControls2 Qt6::Svg)

file(GLOB _qml RELATIVE ${CMAKE_CURRENT_SOURCE_DIR} CONFIGURE_DEPENDS qml/*.qml qml/*/*.qml)
foreach(_file IN LISTS _qml)
    # One flat module, so files find each other whichever folder they are in.
    get_filename_component(_name ${_file} NAME)
    set_source_files_properties(${_file} PROPERTIES QT_RESOURCE_ALIAS ${_name})
endforeach()
set_source_files_properties(qml/controls/Theme.qml qml/controls/Tips.qml qml/Nav.qml qml/Ideas.qml PROPERTIES QT_QML_SINGLETON_TYPE TRUE)
qt_add_qml_module(deskbud-studio
    URI DeskBud.Studio
    VERSION 1.0
    RESOURCE_PREFIX /qt/qml
    IMPORTS QtQuick
    SOURCES
        backend/CharacterCatalog.h backend/CharacterCatalog.cpp
        preview/KeyframeSheet.h preview/KeyframeSheet.cpp
        preview/BudPreview.h preview/BudPreview.cpp
        preview/PartCanvas.h preview/PartCanvas.cpp
    QML_FILES ${_qml})

if(WIN32)
    target_sources(deskbud-studio PRIVATE studio.rc)
    if(DESKBUD_DEPLOY_QT)
        get_target_property(_qmake Qt6::qmake IMPORTED_LOCATION)
        get_filename_component(_qt_bin ${_qmake} DIRECTORY)
        add_custom_command(TARGET deskbud-studio POST_BUILD
            COMMAND ${_qt_bin}/windeployqt.exe --verbose 0 --no-translations --no-compiler-runtime
                    --no-opengl-sw --no-system-dxc-compiler --skip-plugin-types qmltooling,generic,networkinformation,tls
                    --qmldir ${CMAKE_CURRENT_SOURCE_DIR}/qml $<TARGET_FILE:deskbud-studio>
            COMMENT "Deploying the Qt runtime for Studio")
        # Both programs share one folder, so they must not be deployed at the same time.
        add_dependencies(deskbud-studio deskbud-runtime)
    endif()
endif()
if(MSVC)
    target_compile_options(deskbud-studio PRIVATE /wd4702) # Unreachable code inside Qt's own headers.
endif()
