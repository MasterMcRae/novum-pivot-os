# The UI layer lives outside the component tree on purpose: the same sources are
# built by the host simulator (sim/build.sh) and by this component.
set(NP_UI_DIR "${CMAKE_CURRENT_LIST_DIR}/../../../ui")

idf_component_register(
    SRCS "${NP_UI_DIR}/ui_theme.c" "${NP_UI_DIR}/ui_shell.c"
         "${NP_UI_DIR}/ui_launcher.c" "${NP_UI_DIR}/ui_selftest.c"
         "${NP_UI_DIR}/apps/apps.c" "${NP_UI_DIR}/apps/app_todo.c"
         "${NP_UI_DIR}/apps/app_calendar.c" "${NP_UI_DIR}/apps/app_stopwatch.c"
         "${NP_UI_DIR}/apps/app_conv.c" "${NP_UI_DIR}/apps/app_pomo.c"
         "${NP_UI_DIR}/apps/app_snake.c" "${NP_UI_DIR}/apps/app_reader.c"
         "${NP_UI_DIR}/apps/app_sketch.c" "${NP_UI_DIR}/apps/app_script.c"
         "${NP_UI_DIR}/core/np_calc.c" "${NP_UI_DIR}/core/np_conv.c"
         "${NP_UI_DIR}/core/np_todo.c" "${NP_UI_DIR}/core/np_store.c"
         "${NP_UI_DIR}/core/np_time.c" "${NP_UI_DIR}/core/np_pomo.c"
         "${NP_UI_DIR}/core/np_snake.c" "${NP_UI_DIR}/core/np_reader.c" "${NP_UI_DIR}/core/np_vm.c"
         "${NP_UI_DIR}/core/np_pkg.c"
         "${NP_UI_DIR}/ui_i18n.c"
         "${NP_UI_DIR}/fonts/np_font_12.c" "${NP_UI_DIR}/fonts/np_font_14.c"
         "${NP_UI_DIR}/fonts/np_font_16.c" "${NP_UI_DIR}/fonts/np_font_20.c"
         "${NP_UI_DIR}/fonts/np_font_24.c" "${NP_UI_DIR}/fonts/np_font_28.c"
    INCLUDE_DIRS "${NP_UI_DIR}" "${NP_UI_DIR}/core" "${NP_UI_DIR}/../../third_party/lua"
    REQUIRES lvgl np_lua)
