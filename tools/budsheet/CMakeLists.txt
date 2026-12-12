qt_add_executable(budsheet main.cpp)
target_link_libraries(budsheet PRIVATE deskbud_engine Qt6::Gui deskbud_warnings)
