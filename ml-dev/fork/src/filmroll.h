#ifndef _filmroll_h_
#define _filmroll_h_

struct event;

/* The optical startup cover is part of the 60D core, before filmos.mo loads. */
#ifdef CONFIG_60D_111
void filmboot_start(void);
int filmboot_finish(int animate, int *sweep, int *wake);
void filmboot_ready(void);
int filmboot_af_dialog(int open);
#endif

/* button hook, called from handle_common_events_by_feature; 0 = handled */
int handle_filmroll_keys(struct event *event);

/* called instead of opening the Magic Lantern menu (menu.c). With the film OS
 * as a module (FEATURE_FILMOS_MODULE): 1 = it took it, 0 = open ML's menu as
 * usual (the module isn't loaded) */
#if defined(FEATURE_FILMOS_MODULE) || defined(MODULE)
int filmroll_menu_requested();
#else
void filmroll_menu_requested();
#endif

/* ML's own LiveView overlays stay out of the way of the film OS and the
 * viewfinder HUD (always, in this fork) */
int filmroll_overlays_active();

#endif
