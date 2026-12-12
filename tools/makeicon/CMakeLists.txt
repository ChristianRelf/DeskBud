# Regenerates resources/icons/deskbud.ico from app.svg. Run by hand when the artwork changes.
qt_add_executable(makeicon EXCLUDE_FROM_ALL main.cpp)
target_link_libraries(makeicon PRIVATE Qt6::Gui Qt6::Svg deskbud_warnings)
