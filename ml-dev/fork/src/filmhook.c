/* autoexec.bin retains the hooks and, on the 60D, the early startup screen.
 * The film OS itself (filmroll.c, fos_*.c) is ML/modules/filmos.mo,
 * loaded after boot into Canon's memory, so it doesn't count against what the
 * camera can spare at power on (MEMORY.md).
 *
 * These are the three calls ML's core makes into the film OS. Each goes to
 * the module once it is loaded; without it (missing, failed to load, or ML
 * skipped loading modules after a crash) they answer as if there were no
 * film OS, so the camera still has Magic Lantern's own menu. */

#include <dryos.h>
#include <module.h>
#include <fio-ml.h>
#include <notify_box.h>
#include <tasks.h>
#include "filmroll.h"

#ifdef CONFIG_60D_111
#include <bmp.h>
#include <debug.h>
#include <gui.h>
#include <gui-common.h>
#include <lens.h>
#include <propvalues.h>
#include <powersave.h>
#include <zebra.h>

/* One writer for each side of the handshake. Keep the GUI task free to
 * process Canon's buttons, cleaning events, shutdown and the LCD wake. */
enum { BOOT_PENDING, BOOT_ANIMATE, BOOT_RELEASE };
enum { BOOT_INTERRUPTED = -1, BOOT_UNUSED, BOOT_HELD, BOOT_RUNNING };
static volatile int boot_request, boot_result, boot_interrupted;
static volatile int boot_sweep, boot_wake;
static volatile int boot_ready;
extern int ml_started;
extern int ml_gui_initialized;
#endif

/* defined in the module (filmroll.c); 0 until it is loaded */
static int (*filmos_key_used)(struct event *event) = MODULE_FUNCTION(filmos_key_used);
static int (*filmos_menu_open)(void)               = MODULE_FUNCTION(filmos_menu_open);
static int (*filmos_overlays)(void)                = MODULE_FUNCTION(filmos_overlays);

int handle_filmroll_keys(struct event *event)
{
#ifdef CONFIG_60D_111
    if (boot_result == BOOT_RUNNING && !IS_FAKE(event) && event->type == 0 &&
        (event->param == BGMT_MENU || event->param == BGMT_PLAY ||
         event->param == BGMT_Q || event->param == BGMT_LV ||
         event->param == BGMT_INFO || event->param == BGMT_PRESS_HALFSHUTTER))
        boot_interrupted = 1;
#endif
    return filmos_key_used(event) ? 0 : 1;
}

int filmroll_menu_requested()
{
#ifdef CONFIG_60D_111
    if (boot_result == BOOT_RUNNING) boot_interrupted = 1;
#endif
    return filmos_menu_open();
}

int filmroll_overlays_active()
{
    return filmos_overlays();
}

/* Without the module the camera would just show Magic Lantern's own menu,
 * and nothing says why (#46). Once ML has had time to load its modules, say
 * so on the screen, and in ML/FILMROLL.LOG. ML's module task (module.c):
 * with "Disable all modules" on, it only lists the modules; after a power
 * off that wasn't clean (LOADING.LCK left on the card) it skips them, and
 * the list stays empty; otherwise it writes LOADING.LCK, which stays until
 * a clean shutdown, and loads them. So the lock file can't tell these apart,
 * the list can. ML's notify box holds 99 characters. */
extern int module_autoload_disabled;    /* module.c */

#ifdef CONFIG_60D_111
/* Sensor cleaning belongs to Canon. Only read PROP_ACTIVE_SWEEP_STATUS
 * (sensor_cleaning), including when a half-press cuts the sweep short.
 * The first frame we can safely cover is an idle Canon shooting dialog. */
static void filmboot_paint(int cleaning)
{
    BMP_LOCK(
        bmp_fill(COLOR_BLACK, BMP_W_MINUS, BMP_H_MINUS, BMP_TOTAL_WIDTH, BMP_TOTAL_HEIGHT);
        if (cleaning)
        {
            /* Sensor frame and glint, using Canon's normal palette. */
            bmp_draw_rect(COLOR_WHITE, 326, 186, 68, 46);
            bmp_draw_rect(COLOR_WHITE, 330, 190, 60, 38);
            bmp_fill(COLOR_BLACK, 378, 177, 26, 26);
            bmp_fill(COLOR_WHITE, 390, 179, 2, 22);
            bmp_fill(COLOR_WHITE, 380, 189, 22, 2);
            if (fontspec_font(FONT_MED_LARGE)->bitmap)
                bmp_printf(FONT_MED_LARGE | FONT_ALIGN_CENTER, 360, 254, "Sensor cleaning");
        }
    )
}

static int filmboot_cover(void)
{
    uint32_t size;
    if (FIO_GetFileSize("ML/SETTINGS/filmos.en", &size) ||
        FIO_GetFileSize(MODULE_PATH "FILMOS.MO", &size) || !size)
        return BOOT_UNUSED;

    const uint8_t *shown = 0;
    int held = 0, painted = -1, retries = 0;
    uint32_t start = get_ms_clock(), wake = 0;
    /* Stop even if the module never starts, a property sticks, or the LCD
     * stays off. Do not trap a missing-module warning behind a black screen. */
    while ((uint32_t)get_ms_clock() - start < 4500u)
    {
        int cleaning = !!sensor_cleaning;
        if (cleaning && !boot_sweep) boot_sweep = 1; /* observed, LCD may be off */
        if (boot_interrupted || ml_shutdown_requested || get_halfshutter_pressed() ||
            lv || is_movie_mode() || EXT_MONITOR_CONNECTED ||
            boot_request == BOOT_RELEASE || (ml_started && module_autoload_disabled))
            break;

        if (boot_wake && (uint32_t)get_ms_clock() - wake >= 500u) break;
        if (!ml_gui_initialized || !DISPLAY_STATEOBJ || CURRENT_GUI_MODE != 0 || !display_idle())
        {
            /* Let the shooting dialog settle after a wake. Never draw on a
             * menu, and surrender a previously held screen immediately. */
            if (held || CURRENT_GUI_MODE != 0) break;
            msleep(10);
            continue;
        }

        if (!DISPLAY_IS_ON)
        {
            if (held) break; /* don't undo INFO, a folded LCD or power-off */
            if (!boot_wake && boot_request == BOOT_ANIMATE && !cleaning &&
                job_state_ready_to_take_pic())
            {
                /* A remembered dark INFO screen. One request through ML's
                 * GUI queue, only when the film animation is ready to draw. */
                boot_wake = 1;
                wake = get_ms_clock();
                display_on();
            }
            msleep(10);
            continue;
        }

        const uint8_t *vram = bmp_vram();
        if (!vram) break;
        if (!held || !canon_gui_front_buffer_disabled())
        {
            if (!held && canon_gui_front_buffer_disabled()) break;
            if (++retries > 4) break;
            canon_gui_disable_front_buffer();
            held = 1;
            painted = -1;
        }
        if (shown != vram || painted != cleaning)
        {
            filmboot_paint(cleaning);
            if (cleaning) boot_sweep = 2; /* indicator drawn */
            shown = vram;
            painted = cleaning;
        }
        if (boot_request == BOOT_ANIMATE && !sensor_cleaning &&
            !cleaning && job_state_ready_to_take_pic())
            return BOOT_HELD; /* film_ui_open inherits the same front buffer */
        msleep(10);
    }
    if (held && canon_gui_front_buffer_disabled())
        canon_gui_enable_front_buffer(!ml_shutdown_requested);
    return boot_request == BOOT_RELEASE ? BOOT_UNUSED : BOOT_INTERRUPTED;
}

/* Called once from film_main, after settings, fonts and the roll are ready. */
int filmboot_finish(int animate, int *sweep, int *wake)
{
    boot_request = animate ? BOOT_ANIMATE : BOOT_RELEASE;
    for (int i = 0; boot_result == BOOT_RUNNING && i < 480; i++)
        msleep(10);
    *sweep = boot_sweep;
    *wake = boot_wake;
    if (boot_result == BOOT_RUNNING)
    {
        boot_request = BOOT_RELEASE;
        return BOOT_INTERRUPTED;
    }
    return boot_result;
}

/* The cover may give way to a Canon dialog before film_main even starts.
 * Wait for the module's first normal shooting loop, including any animation. */
void filmboot_ready(void)
{
    boot_ready = 1;
}

/* Only focus_misc_task owns armed. A dialog held across startup must close
 * before ML can toggle Trap Focus and simulate a half-press. Leave Canon's
 * dialog and any saved Trap Focus setting alone. */
int filmboot_af_dialog(int open)
{
    static int armed;
    if (!boot_ready || !ml_started || sensor_cleaning)
        armed = 0;
    else if (!open)
        armed = 1;
    return armed && open;
}
#endif

static void filmhook_note(const char *why)
{
    NotifyBox(15000, "M-Film didn't start: %s", why);
    FILE *f = FIO_CreateFileOrAppend("ML/FILMROLL.LOG");
    if (f)
    {
        char line[160];
        snprintf(line, sizeof(line), "filmhook: the film OS module isn't loaded: %s\n", why);
        FIO_WriteFile(f, line, strlen(line));
        FIO_CloseFile(f);
    }
}

static void filmhook_task()
{
#ifdef CONFIG_60D_111
    boot_result = filmboot_cover();
#endif
    for (int i = 0; i < 30 && filmos_menu_open == (void *) ret_0; i++)
        msleep(500);                    /* ML loads modules a few seconds after start-up */
    if (filmos_menu_open != (void *) ret_0) return;
#ifdef CONFIG_60D_111
    filmboot_ready();   /* No module to signal readiness. Restore ML's shortcut. */
#endif
    uint32_t size;
    if (module_autoload_disabled)
        filmhook_note("'Disable all modules' is on: MENU > Debug > Modules debug.");
    else if (FIO_GetFileSize(MODULE_PATH "FILMOS.MO", &size) != 0)
        filmhook_note("ML/modules/filmos.mo isn't on the card. Copy the zip again.");
    else if (module_get_number("filmos") < 0)
        filmhook_note("ML skipped its modules (battery pulled?). Switch off, then on.");
    else
        filmhook_note("its module didn't load. MENU > Modules says why.");
}

#ifdef CONFIG_60D_111
void filmboot_start(void)
{
    boot_result = BOOT_RUNNING;
    task_create("filmhook_task", 0x1e, 0x2000, filmhook_task, 0);
}
#else
TASK_CREATE("filmhook_task", filmhook_task, 0, 0x1f, 0x1000);
#endif

