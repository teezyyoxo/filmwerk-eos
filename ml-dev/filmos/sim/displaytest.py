"""Run the camera's actual startup, HUD and recovery code against a fake LCD.
The 60D trace has a sleeping LCD at capture and a lost hold 418 ms after wake.
This tests scheduling and menu ownership. Physical LCD latency requires a camera.
"""
from pathlib import Path
import subprocess
import tempfile

HERE = Path(__file__).resolve().parent
camera = (HERE / "../../fork/src/filmroll.c").read_text()
hook = (HERE / "../../fork/src/filmhook.c").read_text()


def section(start, end):
    i = camera.index(start)
    return camera[i:camera.index(end, i)]


stub = r"""
#include <stdint.h>
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "fos.h"
#define FOS_LV_ONLY 0
#define HUD_HOLDS 1
#define BMPPITCH 960
#define AFTER_CANON_MENU 1
#define GUIMODE_ML_MENU (lv ? 0x45 : 2)
#define SHOOTMODE_M 3
#define SHOOTMODE_TV 4
#define SHOOTMODE_AV 5
#define DIGITAL digital
#define ROLL_IN_PROGRESS roll_loaded
#define dbg(...) ((void)0)
#define DBG_STATE(x) ((void)0)
static int ms=1300, lv, movie, idle=1, DISPLAY_IS_ON=1, CURRENT_GUI_MODE, ml_started=1;
static int half, ml_shutdown_requested, held, requests, takes, releases, draws, clears, last_draw;
static int roll_loaded=1, hud_enabled=1, startup_picker=2, boot_anim=1, digital=1;
static int last_shot_ms=-100000, last_key_ms, hud_dirty=1, hud_stale, plate_on_screen;
static int shooting_mode, need_wind, frames_shot, leds_until, leds_on_half;
static int ui_running, ui_abort, ui_after, ui_last_mode_poke, canon_handover, opened;
static int keyq_in, keyq_out, applied;
static const char *ui_left_for;
static struct {int job_state,raw_shutter;} lens_info;
static uint8_t buffer[2], *band=buffer, *shown=buffer;
static const uint8_t *vram_shown;
static int wake_at, lost_at, flip_at;
static int sensor_cleaning;
static void (*clock_step)(void);
static void msleep(int t) {
    ms+=t;
    if (wake_at && ms>=wake_at) { DISPLAY_IS_ON=1; lens_info.job_state=half=wake_at=0; }
    if (lost_at && ms>=lost_at) { held=lost_at=0; }
    if (flip_at && ms>=flip_at) { shown=buffer+1; flip_at=0; }
    if (clock_step) clock_step();
}
#define get_ms_clock() ms
#define get_halfshutter_pressed() half
#define display_idle() (idle && CURRENT_GUI_MODE==0)
#define display_is_on() DISPLAY_IS_ON
#define film_movie_mode() movie
#define job_state_ready_to_take_pic() (!lens_info.job_state)
#define shooting_screen() (display_idle() && !movie)
static int canon_gui_front_buffer_disabled(void) { return held; }
static void canon_gui_disable_front_buffer(void) { takes++; held=1; }
static void canon_gui_enable_front_buffer(int redraw) { releases++; held=0; }
#define SetGUIRequestMode(mode) (requests++,CURRENT_GUI_MODE=(mode))
static uint8_t *bmp_vram(void) { return shown; }
#define bmp_on() ((void)0)
#define bmp_off() ((void)0)
#define palette_canon() ((void)0)
#define NotifyBoxHide() ((void)0)
#define CancelDateTimer() ((void)0)
#define clrscr() (clears++)
#define redraw() ((void)0)
#define hud_all_stale() ((void)0)
#define hud_wipe_around() ((void)0)
#define hold_again(name) 0
#define plate_overdrawn() 0
#define current_fstop() 0
#define get_ae_value() 0
#define hud_clear() ((void)0)
#define fos_hud_plate_clear(...) (clears++)
#define apply_film(f) (applied=draws)
static void hud_draw(int lit,int blink,int plate,int all,int stale) {
    assert(DISPLAY_IS_ON && !ui_running && display_idle());
    draws++; last_draw=ms; vram_shown=shown;
}
"""
cover = r"""
#ifdef CONFIG_60D_111
#define MODULE 1
#define is_movie_mode() movie
#define fos_fonts_ready() 1
#define MODULE_PATH "ML/modules/"
#define FIO_GetFileSize(name,p) (*(p)=1,missing)
#define DISPLAY_STATEOBJ 1
#define EXT_MONITOR_CONNECTED external
#define BMP_LOCK(body) {body}
#define COLOR_BLACK 2
#define COLOR_WHITE 1
#define BMP_W_MINUS 0
#define BMP_H_MINUS 0
#define BMP_TOTAL_WIDTH 720
#define BMP_TOTAL_HEIGHT 480
#define FONT_MED_LARGE 3
#define FONT_ALIGN_CENTER 4
#define fontspec_font(id) (&font)
#define bmp_draw_rect(...) ((void)0)
static struct {int bitmap;} font={1};
static int ml_gui_initialized=1, module_autoload_disabled, external, missing;
static int blacks, labels, wakes, blocked, step, begin, finish;
static void display_on(void) {
    assert(!sensor_cleaning && !DISPLAY_IS_ON && !half && !ml_shutdown_requested);
    wakes++;
    if (!blocked) wake_at=ms+30;
}
static void bmp_fill(int color,int x,int y,int w,int h) {
    assert(held && DISPLAY_IS_ON && !lv && idle && !CURRENT_GUI_MODE);
    if (color==COLOR_BLACK && w==720 && h==480) blacks++;
}
static void bmp_printf(int font_id,int x,int y,const char *text) {
    assert(held && blacks && sensor_cleaning && !strcmp(text,"Sensor cleaning"));
    labels++;
}
""" + hook[hook.index("enum { BOOT_PENDING"):hook.index("extern int ml_started;")] + (
    hook[hook.index("static void filmboot_paint"):hook.index("\n#endif", hook.index("int filmboot_finish"))]
) + r"""
static void events(void) {
    if (ms==begin) sensor_cleaning=1;
    if (ms==finish) sensor_cleaning=0;
    if (ms==1450) {
        switch(step) {
            case 1: half=1; break;
            case 2: ml_shutdown_requested=1; break;
            case 3: CURRENT_GUI_MODE=2; break;
            case 4: lv=1; break;
            case 5: DISPLAY_IS_ON=0; break;
            case 6: boot_interrupted=1; break;
            case 7: external=1; break;
            case 8: boot_request=BOOT_RELEASE; break;
            case 9: boot_request=BOOT_ANIMATE; break;
        }
    }
}
static void reset_boot(void) {
    ms=1300; DISPLAY_IS_ON=1; boot_result=BOOT_RUNNING;
    boot_request=BOOT_PENDING; clock_step=events;
    boot_sweep=boot_wake=boot_interrupted=held=half=ml_shutdown_requested=lv=CURRENT_GUI_MODE=external=0;
    sensor_cleaning=begin=finish=step=lost_at=flip_at=wake_at=blocked=missing=0;
    blacks=labels=wakes=requests=releases=takes=clears=0;
    shown=buffer;
}
static void run_cover(void) {
    clock_step=events;
    boot_result=filmboot_cover();
}
#endif
"""

code = (stub + cover +
        section("#ifdef CONFIG_60D_111\n/* The short startup", "static int ui_last_palette") +
        section("static void film_ui_open()", "static void screen_dim(int on);") +
        section("int fos_port_abort()", "/* Canon drawing over our screen") +
        section("static volatile int hud_showing", "/* Magic Lantern's own LiveView") +
        section("#ifdef CONFIG_60D_111\n/* A burst can cost", "/* ---------------------------------------------------------------- keys") +
        "static void open_ui(int open) { opened=open; ui_running=1;\n" +
        section("    keyq_in = keyq_out = 0;", '    DBG_STATE("film os: open");') + "}\n" +
        section("static void startup_task()", "/* Everything runs from one task") +
        "static void boot(void) {\n" + section("    startup_task();", "    film_capture_check();") + "}\n" + r"""
#ifdef CONFIG_60D_111
static void shooting_loop_step(void) {
""" + section("        /* The startup UI runs", "\n#endif") + r"""
}
static void focus_startup(void) {
    /* A Canon dialog can interrupt the cover before the module loads.
       Neither that interruption nor the animation handoff means ready. */
    boot_result=BOOT_INTERRUPTED;
    assert(!filmboot_af_dialog(0) && !filmboot_af_dialog(1));
    boot_result=BOOT_HELD;
    ui_running=1;
    shooting_loop_step();
    assert(!boot_ready && !filmboot_af_dialog(0) && !filmboot_af_dialog(1));
    ui_running=0;
    shooting_loop_step();
    assert(boot_ready);
    for (int i=0; i<100; i++) assert(!filmboot_af_dialog(1));
    assert(!filmboot_af_dialog(0) && filmboot_af_dialog(1));
    /* A sweep still active at direct start must finish first. */
    sensor_cleaning=1;
    assert(!filmboot_af_dialog(0) && !filmboot_af_dialog(1));
    sensor_cleaning=0;
    assert(!filmboot_af_dialog(1));
    assert(!filmboot_af_dialog(0) && filmboot_af_dialog(1));
    puts("60D: Trap Focus waits for startup, cleaning and a fresh AF dialog");
}
#endif
int main(void) {
#ifdef CONFIG_60D_111
    /* Black until a real cleaning event, then repaint on a buffer change
       and loss of ownership. Keep black after the event until film_main. */
    reset_boot(); begin=1320; flip_at=1350; lost_at=1370; finish=1400; step=9;
    assert(filmboot_cover()==BOOT_HELD && ms==1450 && held && !releases);
    assert(labels==3 && blacks==5 && !wakes && !requests);

    for (int i=1;i<=8;i++) {
        reset_boot(); step=i; sensor_cleaning=1;
        int result=filmboot_cover();
        assert(result==(i==8 ? BOOT_UNUSED : BOOT_INTERRUPTED));
        assert(!held && releases==1 && ms==1450 && !wakes);
    }
    reset_boot(); missing=1; assert(filmboot_cover()==BOOT_UNUSED && !takes);
    reset_boot(); module_autoload_disabled=1;
    assert(filmboot_cover()==BOOT_INTERRUPTED && !takes);
    module_autoload_disabled=0;
    reset_boot(); held=1; assert(filmboot_cover()==BOOT_INTERRUPTED && !releases && !takes);
    reset_boot(); sensor_cleaning=1; boot_request=BOOT_ANIMATE;
    assert(filmboot_cover()==BOOT_INTERRUPTED && !held && ms==5800);
    reset_boot(); assert(filmboot_cover()==BOOT_INTERRUPTED && !held && !labels);
    reset_boot(); DISPLAY_IS_ON=0; blocked=1; boot_request=BOOT_ANIMATE;
    assert(filmboot_cover()==BOOT_INTERRUPTED && wakes==1 && ms==1800 && !takes);

    /* Start dark as remembered by Canon's INFO setting. A request by
       film_main waits for the sweep and a single asynchronous LCD wake. */
    reset_boot(); DISPLAY_IS_ON=0; sensor_cleaning=1; finish=1510; clock_step=run_cover;
    boot();
    assert(ms==1540 && wakes==1 && !labels && blacks==1 && rear_boot && held && !requests);
    assert(boot_sweep==1 && boot_wake==1);
    film_ui_close(); ui_running=canon_handover=0;
    reset_boot(); sensor_cleaning=1; finish=1580; clock_step=run_cover;
    boot();
    assert(ms==1580 && labels==1 && blacks==2 && !wakes && held && rear_boot && !releases);
    assert(boot_sweep==2 && boot_wake==0);
    film_ui_close(); ui_running=canon_handover=0;
    reset_boot(); step=1; sensor_cleaning=1; clock_step=run_cover;
    boot();
    assert(half && !held && !ui_running && !requests && !rear_boot);
    reset_boot(); boot_result=BOOT_UNUSED; clock_step=0;
    puts("60D: cleaning signal, dark start, handoff, interruption and timeouts passed");
#endif
    boot();
#ifdef CONFIG_60D_111
    assert(ms==1300 && rear_boot && held && requests==0);
    ms+=1800; assert(!fos_port_abort());
    film_ui_close(); ui_running=0;
    assert(held && canon_handover && !requests);
    rear_wait();
    assert(draws==1 && last_draw==3110 && held);
    int before=clears, prior=draws;
    last_shot_ms=59681; ms=59694;
    lens_info.job_state=11; half=1; DISPLAY_IS_ON=0;
    hud_step();
    assert(!plate_on_screen && held && clears==before && draws==prior);
    wake_at=60481;
    while (ms<60481) rear_wait();
    assert(last_draw>=60481 && last_draw<=60491 && held);
    lost_at=60899;
    while (ms<60899) rear_wait();
    assert(last_draw>=60899 && last_draw<=60909 && held);
    flip_at=61000;
    while (ms<61000) rear_wait();
    assert(vram_shown==buffer+1 && last_draw<=61010);
    /* A lost hold on the last tick of a 50 ms period must be serviced
       before the normal loop can block on a card write. */
    lost_at=ms+50; rear_wait();
    assert(held && last_draw==ms);
    puts("60D: boot, sleeping LCD, wake, delayed loss and buffer switch passed");

    for (int n=0;n<2;n++) { held=0; hud_step(); assert(held); }
    held=0; int attempts=takes;
    rear_wait(); hud_step(); assert(!held && takes==attempts);
    ms+=3000; hud_step(); assert(held && takes==attempts+1);
    for (int i=0;i<3;i++) {
        last_shot_ms=last_key_ms=ms;
        CURRENT_GUI_MODE=(int[]){1,2,0x21}[i];
        prior=draws; hud_step(); rear_wait();
        assert(!held && draws==prior);
        CURRENT_GUI_MODE=0; hud_step(); assert(held);
    }
    startup_picker=0; applied=0; hud_dirty=1; prior=draws;
    boot(); assert(draws>prior && applied==draws && requests==0);
    for (int i=0;i<3;i++) {
        open_ui(FOS_OPEN_BOOT_LV);
        if (i==0) half=1;
        if (i==1) CURRENT_GUI_MODE=1;
        if (i==2) ml_shutdown_requested=1;
        assert(fos_port_abort());
        film_ui_close(); ui_running=0;
        assert(!requests && CURRENT_GUI_MODE==(i==1));
        half=CURRENT_GUI_MODE=ml_shutdown_requested=0;
    }
    open_ui(FOS_OPEN_BOOT);
    assert(!rear_boot && requests==1 && CURRENT_GUI_MODE==2);
    film_ui_close(); ui_running=0;
    lv=1; open_ui(FOS_OPEN_BOOT_LV);
    assert(!rear_boot && CURRENT_GUI_MODE==0x45);
    puts("60D: bounded retries, PLAY, MENU, Q, direct start, abort, shelf and LV passed");
    focus_startup();
#else
    assert(ms>=1600 && requests==1 && CURRENT_GUI_MODE==2 && held);
    film_ui_close(); assert(requests==2 && CURRENT_GUI_MODE==0);
    puts("Other DSLR: original startup wait and menu transition retained");
#endif
    return 0;
}
""")

with tempfile.TemporaryDirectory() as temp:
    exe = Path(temp) / "display"
    for flags in (["-DCONFIG_60D_111"], []):
        subprocess.run(["cc", "-std=gnu99", "-DFOS_SIMULATOR", *flags, "-I", str(HERE.parent),
                        "-fsanitize=address,undefined", "-fno-sanitize-recover=all", "-x", "c",
                        "-", "-o", str(exe)], check=True, input=code, text=True)
        subprocess.run([exe], check=True)
