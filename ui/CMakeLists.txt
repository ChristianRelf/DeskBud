# Character drawing shared by the runtime's windows and Studio's previews.
add_library(deskbud_ui STATIC companion/CharacterHandle.h companion/CompanionItem.h companion/CompanionItem.cpp)
target_include_directories(deskbud_ui PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/companion)
target_link_libraries(deskbud_ui PUBLIC deskbud_engine Qt6::Quick PRIVATE deskbud_warnings)
