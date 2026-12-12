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

# Studio's editing code, without its interface.
deskbud_test(tst_studio)
set(_studio ${CMAKE_SOURCE_DIR}/apps/studio)
target_sources(tst_studio PRIVATE
    ${_studio}/backend/CharacterCatalog.h ${_studio}/backend/CharacterCatalog.cpp
    ${_studio}/backend/CharacterEditor.h ${_studio}/backend/CharacterEditor.cpp
    ${_studio}/backend/RigEdits.h ${_studio}/backend/RigEdits.cpp
    ${_studio}/resources/studio.qrc)
target_include_directories(tst_studio PRIVATE ${_studio}/backend)
target_link_libraries(tst_studio PRIVATE deskbud_ui)
set_target_properties(tst_studio PROPERTIES AUTORCC ON)
add_dependencies(tst_studio deskbud-runtime) # Puts the built-in characters next to the test.
