SET(SOURCES ui_comp_alarm_comp.c
    ui_comp_clock_dot.c
    ui_comp_scrolldots.c
    ui_comp_small_label.c
    ui_comp.c
    ui_Clock.c
    ui.c
    ui_comp_hook.c
    ui_helpers.c
    ui_img_pattern_png.c
    ui_img_clock_min_png.c
    ui_img_clock_hour_png.c
    ui_img_clock_sec_png.c
    fonts/ui_font_Number.c)

add_library(ui ${SOURCES})
