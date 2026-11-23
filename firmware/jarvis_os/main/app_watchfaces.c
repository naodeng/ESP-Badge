#include "app.h"
#include "control_ui.h"
#include "demo_mode.h"
#include "watchface.h"
#include "watchface_picker.h"

static watchface_picker_t s_watchfaces;
static lv_obj_t *s_demo_preview;
static void watchfaces_enter(lv_obj_t *parent) {
    launcher_set_title(tr_app_name("Watchfaces"));
    lv_obj_t *panel=control_surface(parent,0,0,466,466);
    watchface_picker_mount(&s_watchfaces,panel);
}
static void watchfaces_tick(void) {watchface_picker_refresh(&s_watchfaces);}
static void watchfaces_exit(void) {watchface_picker_unmount(&s_watchfaces);}
// 沿用设置页每秒预览节拍；App框架在锁屏/遮挡时暂停tick，不添加独立计时器。
// Keep the settings preview's one-second cadence; the app framework pauses covered ticks without a new timer.
const app_t app_watchfaces={.name="Watchfaces",.color=COL_TXT,.enter=watchfaces_enter,
    .tick=watchfaces_tick,.exit=watchfaces_exit,.tick_period_ms=1000};

static void demo_watchfaces_enter(lv_obj_t *parent,unsigned variant) {
    launcher_set_title(tr_app_name("Watchfaces"));
    s_demo_preview=watchface_create_preview(parent,(int)variant);
    if(s_demo_preview){lv_obj_set_size(s_demo_preview,466,466);lv_obj_center(s_demo_preview);}
}
static void demo_watchfaces_frame(uint32_t elapsed_ms) {
    (void)elapsed_ms;watchface_refresh_preview(s_demo_preview);
}
static void demo_watchfaces_exit(void) {s_demo_preview=NULL;}
static bool demo_watchfaces_fullscreen(unsigned variant) {(void)variant;return true;}
const demo_page_t demo_watchfaces={.count=1,.enter=demo_watchfaces_enter,
    .frame=demo_watchfaces_frame,.exit=demo_watchfaces_exit,.fullscreen=demo_watchfaces_fullscreen};
