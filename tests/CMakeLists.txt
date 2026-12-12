# One executable per area keeps failures isolated and lets ctest run them in parallel.
function(deskbud_test name)
    qt_add_executable(${name} ${name}.cpp TestSupport.h)
    target_link_libraries(${name} PRIVATE deskbud_engine Qt6::Test deskbud_warnings)
    target_compile_definitions(${name} PRIVATE DESKBUD_RESOURCES="${CMAKE_SOURCE_DIR}/resources")
    add_test(NAME ${name} COMMAND ${name} -o ${name}.txt,txt -o -,txt) # The file helps where stdout is lost.
endfunction()

deskbud_test(tst_animation)
deskbud_test(tst_assets)
deskbud_test(tst_behaviour)
deskbud_test(tst_companion)
deskbud_test(tst_input)
deskbud_test(tst_persistence)
deskbud_test(tst_physics)
deskbud_test(tst_ipc)
deskbud_test(tst_package)

# Studio's editing code, without its interface.
set(_studio ${CMAKE_SOURCE_DIR}/apps/studio)
foreach(_test tst_studio tst_animationeditor)
    deskbud_test(${_test})
    target_sources(${_test} PRIVATE
        ${_studio}/backend/AnimationEditor.h ${_studio}/backend/AnimationEditor.cpp ${_studio}/backend/AnimationKeys.cpp
        ${_studio}/backend/CharacterCatalog.h ${_studio}/backend/CharacterCatalog.cpp
        ${_studio}/backend/CharacterEditor.h ${_studio}/backend/CharacterEditor.cpp
        ${_studio}/backend/ClipEdits.h ${_studio}/backend/ClipEdits.cpp
        ${_studio}/backend/ClipUses.h ${_studio}/backend/ClipUses.cpp
        ${_studio}/backend/RigEdits.h ${_studio}/backend/RigEdits.cpp
        ${_studio}/backend/Workshop.h ${_studio}/backend/Workshop.cpp
        ${_studio}/resources/studio.qrc)
    target_include_directories(${_test} PRIVATE ${_studio}/backend)
    target_link_libraries(${_test} PRIVATE deskbud_ui)
    set_target_properties(${_test} PROPERTIES AUTORCC ON)
    add_dependencies(${_test} deskbud-runtime) # Puts the built-in characters and animations next to the test.
endforeach()
