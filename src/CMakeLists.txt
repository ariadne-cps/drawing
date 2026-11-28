add_library(DRAWING_SRC OBJECT
    affine_set_draw.cpp
    box_draw.cpp
    curve_draw.cpp
    drawer.cpp
    drawer_manager.cpp
    drawing_command_line_interface.cpp
    figure_draw.cpp
    function_set_draw.cpp
    labelled_curve.cpp
    labelled_figure.cpp
    labelled_point.cpp
)

target_include_directories(DRAWING_SRC PRIVATE
    "${PROJECT_SOURCE_DIR}/include/drawing"
)
