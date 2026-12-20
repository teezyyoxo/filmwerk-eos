/* fos_lab: the rolls on the card and their prints, for the darkroom.
 *
 * A roll is what its logs say: DCIM/xxxCANON/ROLL_nnn.TXT, written by the
 * camera frame by frame (a roll that ran into a new DCIM folder has a log
 * in each). Its prints are kept in ML/DARKROOM/Rnnn/, Fnn.BMP for frame nn
 * and SHEET.BMP for the contact sheet. Each frame also needs its JPEG
 * in DCIM. A roll out of the camera can be deleted here too: its prints,
 * or with them the frames its logs list and the logs.
 */

#include "fos.h"
#include "fos_dev.h"
#include "fos_roll_ids.h"
#include <string.h>
#include <stdlib.h>

#define LOG_MAX (16 * 1024)
/* A key is local to the UI, never written to the card. Bit 0 distinguishes
 * two independent rolls with the same three-digit number. Do not retain
 * fos_port_card()'s mutable buffer as the owner of an existing roll. */
static const char *other_card(const char *card)
{
    return !strcmp(card, "A:/") ? "B:/" : !strcmp(card, "B:/") ? "A:/" : 0;
}

static int roll_key(const char *card, int number)
{
    return 2 * number + (!strcmp(card, "B:/") ? 1 : 0);
}

int fos_lab_key(int number) { return roll_key(fos_port_card(), number); }

static const char *roll_card(int key)
{
    const char *root = fos_port_card();
    return other_card(root) ? (key & 1 ? "B:/" : "A:/") : root;
}

const char *fos_lab_slot(int key)
{
    return other_card(fos_port_card()) ? (key & 1 ? "B: " : "A: ") : "";
}

void fos_lab_print_path(char *buf, int size, int key, int frame)
{
    int roll = key / 2;
    const char *card = roll_card(key);
    if (frame) snprintf(buf, size, "%sML/DARKROOM/R%03d/F%02d.BMP", card, roll, frame);
    else snprintf(buf, size, "%sML/DARKROOM/R%03d/SHEET.BMP", card, roll);
}

void fos_lab_zoom_path(char *buf, int size, int key, int frame)
{
    snprintf(buf, size, "%sML/DARKROOM/R%03d/F%02d.ZOM", roll_card(key), key / 2, frame);
}

void fos_lab_cache_dir(char *buf, int size)
{
    snprintf(buf, size, "%sML/DARKROOM", fos_port_card());
}

static int first_only(void *ctx, const char *name, int is_dir) { return 0; }

static int dir_exists(const char *path)
{
    return fos_port_list(path, first_only, 0) >= 0;
}

/* a folder of ours: it holds the roll's tag file */
static int tagged(const char *dir, int roll)
{
    char path[128];
    snprintf(path, sizeof(path), "%s/ROLL%03d.TXT", dir, roll);
    void *f = fos_port_open(path, 0);
    if (f) fos_port_close(f);
    return f != 0;
}

/* a file, or an empty folder; 1 if it's still there */
static int remove_logged(const char *path)
{
    if (!fos_port_remove(path)) return 0;
    char msg[200];
    snprintf(msg, sizeof(msg), "lab: can't remove %s", path);
    fos_port_log(msg);
    return 1;
}

static int make_tagged(const char *dir, int roll, int film)
{
    if (fos_port_mkdir(dir) < 0) return 0;
    char path[128], text[96];
    snprintf(path, sizeof(path), "%s/ROLL%03d.TXT", dir, roll);
    void *f = fos_port_open(path, 1);
    if (!f)
    {
        /* the folder was made, but nothing can be written into it (a long
         * name on a 550D's exFAT card, #65): it goes again, still empty */
        remove_logged(dir);
        return 0;
    }
    int n = snprintf(text, sizeof(text), "roll = %03d\nfilm = %s\n", roll, fos_films[film].key);
    int ok = fos_port_write(f, text, n) == n;
    fos_port_close(f);
    if (!ok && !remove_logged(path)) remove_logged(dir);
    return ok;
}

/* The day's names for the folder, in the order they are tried: k 0..8 are
 * "Sep0906 Portra400", "Sep0906 Portra400 2" .. " 9" (another roll that
 * day), k 9.. are SEP0906, SEP0906B .. SEP0906Z where the card takes no
 * long names */
#define DAY_LONG 9
#define DAY_NAMES (DAY_LONG + 26)
static void day_dir(char *buf, int size, const char *card, int k, int m, int d, const char *film_name)
{
    static const char months[12][4] = { "Jan", "Feb", "Mar", "Apr", "May", "Jun",
                                        "Jul", "Aug", "Sep", "Oct", "Nov", "Dec" };
    int short_name = k >= DAY_LONG;
    char mon[4], suffix[3] = { 0, 0, 0 };
    memcpy(mon, months[m - 1], 4);
    if (short_name)
    {
        mon[1] -= 32;
        mon[2] -= 32;
        if (k > DAY_LONG) suffix[0] = (char) ('A' + k - DAY_LONG);
    }
    else if (k)
    {
        suffix[0] = ' ';
        suffix[1] = (char) ('1' + k);
    }
    snprintf(buf, size, "%sDCIM/%s%02d%02d%s%s%s", card, mon, m, d, short_name ? "" : " ",
             short_name ? "" : film_name, suffix);
}

int fos_lab_dcim_dir(char *buf, int size, const struct fos_lab_roll *r, const char *when)
{
    int roll = r->number, film = r->film;
    const char *card = roll_card(r->key);
    if (r->jpeg_dir[0] && tagged(r->jpeg_dir, roll))
    {
        snprintf(buf, size, "%s", r->jpeg_dir);
        return 0;
    }
    int m = when && strlen(when) >= 10 ? atoi(when + 5) : 0, d = m ? atoi(when + 8) : 0;
    if (m < 1 || m > 12 || d < 1 || d > 31) return -1;
    film = fos_clamp(film, 0, fos_nfilms - 1);
    const char *film_name = fos_films[film].shortname ? fos_films[film].shortname : fos_films[film].key;
    /* developed before: its folder, long or short (so a card without long
     * names doesn't get the long one tried again each time), whichever of
     * the day's names it has: another roll deleted since leaves a gap */
    for (int k = 0; k < DAY_NAMES; k++)
    {
        day_dir(buf, size, card, k, m, d, film_name);
        if (dir_exists(buf) && tagged(buf, roll)) return 0;
    }
    /* Additional same-day batches have an 8.3 name unique to the roll. */
    char extra[64];
    snprintf(extra, sizeof(extra), "%sDCIM/PRINT%03d", card, roll);
    if (tagged(extra, roll))
    {
        snprintf(buf, size, "%s", extra);
        return 0;
    }
    /* else the first free name */
    for (int k = 0; k < DAY_NAMES; k++)
    {
        day_dir(buf, size, card, k, m, d, film_name);
        if (dir_exists(buf)) continue;
        if (k >= DAY_LONG) return make_tagged(buf, roll, film) ? 0 : -1;
        if (make_tagged(buf, roll, film) && dir_exists(buf)) return 0;
        k = DAY_LONG - 1;               /* no long names on this card */
    }
    snprintf(buf, size, "%s", extra);
    return !dir_exists(extra) && make_tagged(extra, roll, film) ? 0 : -1;
}

int fos_lab_prepare(int key)
{
    const char *card = roll_card(key);
    char path[64];
    snprintf(path, sizeof(path), "%sML/DARKROOM", card);
    if (fos_port_mkdir(path)) return -1;
    snprintf(path, sizeof(path), "%sML/DARKROOM/R%03d", card, key / 2);
    return fos_port_mkdir(path);
}

/* the film's place on the shelf; -1 if it isn't on it (a film that has left
 * the shelf since the roll was shot) */
static int film_index(const char *key)
{
    for (int i = 0; i < fos_nfilms; i++)
        if (!strcmp(fos_films[i].key, key)) return i;
    return -1;
}

/* ---------------------------------------------------------------- reading logs */

/* one log, a line at a time: header lines ("film = portra400") and
 * frames ("12  IMG_0012.CR2  2026-08-08 09:15:15  f/2.8") */
struct log_reader
{
    void (*header)(void *ctx, const char *key, const char *value);
    void (*frame)(void *ctx, int no, const char *file, const char *when, const char *fstop);
    void *ctx;
};

static int read_log(const char *path, const struct log_reader *r)
{
    char *buf = fos_port_alloc(LOG_MAX + 1);
    if (!buf) return 0;
    void *f = fos_port_open(path, 0);
    int n = f ? fos_port_read(f, buf, LOG_MAX) : 0;
    if (f) fos_port_close(f);
    if (n <= 0)
    {
        char msg[96];
        snprintf(msg, sizeof(msg), "lab: can't read %s (%s)", path, f ? "read failed" : "can't open");
        fos_port_log(msg);
    }
    buf[n > 0 ? n : 0] = 0;
    int digital = 0;
    for (char *line = buf; *line; )
    {
        char *next = strchr(line, '\n');
        int terminated = next != 0;
        if (next) *next++ = 0;
        else next = line + strlen(line);
        char *cr = strchr(line, '\r');
        if (cr) *cr = 0;
        while (*line == ' ') line++;
        char *eq = strchr(line, '=');
        if (*line == '#' || !*line) { line = next; continue; }
        if (eq && !(line[0] >= '0' && line[0] <= '9'))
        {
            char *k = line, *v = eq + 1, *e = eq;
            while (e > k && e[-1] == ' ') e--;
            *e = 0;
            while (*v == ' ') v++;
            if (!strcmp(k, "mode") && !strcmp(v, "Digital")) digital = 1;
            if (r->header) r->header(r->ctx, k, v);
        }
        else if (line[0] >= '0' && line[0] <= '9')
        {
            char *tok[5];
            int nt = 0;
            for (char *p = line; *p && nt < 5; )
            {
                while (*p == ' ' || *p == '\t') p++;
                if (!*p) break;
                tok[nt++] = p;
                while (*p && *p != ' ' && *p != '\t') p++;
                if (*p) *p++ = 0;
            }
            /* Digital may have an interrupted line followed by its retry.
             * Match the camera's recovery rule. Older logs allow fewer fields. */
            if (nt >= 2 && (!digital || (terminated && nt == 5)) && r->frame)
            {
                char when[20] = "";
                char hm[6];
                if (nt >= 4) snprintf(when, sizeof(when), "%s %s", tok[2], fos_copy(hm, sizeof(hm), tok[3], 5));
                r->frame(r->ctx, atoi(tok[0]), tok[1], when, nt >= 5 && !strncmp(tok[4], "f/", 2) ? tok[4] + 2 : "");
            }
        }
        line = next;
    }
    fos_port_free(buf);
    return n > 0 && n < LOG_MAX;
}

/* every ROLL_nnn.TXT on the card: fn(ctx, card, folder, file name, roll number) */
struct each_log { void (*fn)(void *ctx, const char *card, const char *folder, const char *name, int number); void *ctx; const char *card; const char *folder; };

static int digits(const char *p, int n)
{
    for (int i = 0; i < n; i++) if (p[i] < '0' || p[i] > '9') return 0;
    return 1;
}

static int log_entry(void *ctx, const char *name, int is_dir)
{
    struct each_log *e = ctx;
    if (!is_dir && !strncmp(name, "ROLL_", 5) && strlen(name) == 12 && digits(name + 5, 3) && atoi(name + 5) > 0
        && (!strcmp(name + 8, ".TXT") || !strcmp(name + 8, ".txt")))
        e->fn(e->ctx, e->card, e->folder, name, atoi(name + 5));
    return 1;
}

static int folder_entry(void *ctx, const char *name, int is_dir)
{
    struct each_log *e = ctx;
    /* DCIM folders: three digits and five characters, "100CANON" */
    if (!is_dir || strlen(name) != 8 || !digits(name, 3) || name[0] < '1' || name[0] > '9') return 1;
    char dir[64];
    snprintf(dir, sizeof(dir), "%sDCIM/%s", e->card, name);
    struct each_log sub = *e;
    sub.folder = name;
    fos_port_list(dir, log_entry, &sub);
    return 1;
}

static void each_log(void (*fn)(void *, const char *, const char *, const char *, int), void *ctx)
{
    const char *primary = fos_port_card();
    char dir[64];
    snprintf(dir, sizeof(dir), "%sDCIM", primary);
    struct each_log e = { fn, ctx, primary, 0 };
    fos_port_list(dir, folder_entry, &e);

    /* On dual-card cameras, scan the alternate card's DCIM as well */
    const char *alt = other_card(primary);
    if (alt)
    {
        snprintf(dir, sizeof(dir), "%sDCIM", alt);
        struct each_log e_alt = { fn, ctx, alt, 0 };
        fos_port_list(dir, folder_entry, &e_alt);
    }
}

/* ---------------------------------------------------------------- the catalogue */

struct scan { struct fos_lab_roll *rolls; int n, max, smallest, largest; struct fos_lab_roll *cur; };

static void scan_header(void *ctx, const char *k, const char *v)
{
    struct fos_lab_roll *r = ((struct scan *) ctx)->cur;
    if (!strcmp(k, "film"))
    {
        int i = film_index(v);
        r->film = i < 0 ? 0 : i;
        /* (snprintf, not fos_copy: the camera's build takes a call it won't inline as an error) */
        if (i < 0) snprintf(r->gone, sizeof(r->gone), "%s", v);
        else r->gone[0] = 0;
    }
    else if (!strcmp(k, "mode") && !strcmp(v, "Digital")) r->digital = 1;
    else if (!strcmp(k, "exposures")) r->exposures = atoi(v);
    else if (!strcmp(k, "loaded") && (!r->loaded[0] || strncmp(v, r->loaded, 16) < 0))
        fos_copy(r->loaded, sizeof(r->loaded), v, 16);
}

static void scan_frame(void *ctx, int no, const char *file, const char *when, const char *fstop)
{
    struct fos_lab_roll *r = ((struct scan *) ctx)->cur;
    if (no < 1 || no > FOS_MAX_FRAMES) { r->unsafe = 1; return; }
    if (no > r->shot) r->shot = no;
    if (strcmp(when, r->last) > 0) snprintf(r->last, sizeof(r->last), "%s", when);
}

static void scan_log(void *ctx, const char *card, const char *folder, const char *name, int number)
{
    struct scan *s = ctx;
    int key = roll_key(card, number);
    if (key < s->smallest || key > s->largest) return;
    struct fos_lab_roll *r = 0;
    for (int i = 0; i < s->n; i++)
        if (s->rolls[i].key == key) r = &s->rolls[i];
    if (!r)
    {
        if (s->n >= s->max) return;
        r = &s->rolls[s->n++];
        memset(r, 0, sizeof(*r));
        r->key = key;
        r->number = number;
        r->exposures = 36;
    }
    char path[64];
    snprintf(path, sizeof(path), "%sDCIM/%s/%s", card, folder, name);
    if (r->nlogs < 2)
    {
        memcpy(r->folders[r->nlogs], folder, 9);
        r->lower[r->nlogs] = name[9] == 't';
    }
    r->nlogs++;
    s->cur = r;
    struct log_reader rd = { scan_header, scan_frame, s };
    if (!read_log(path, &rd)) r->unsafe = 1;  /* preserve originals of unknown type */
}

/* The catalog and the queue share a frame bitmap. Initially a bit means
 * that the preview is complete. verify_pairs also requires its own JPEG. */
int fos_lab_ready(const struct fos_lab_roll *r, int frame)
{
    return frame >= 1 && frame <= FOS_MAX_FRAMES &&
        (r->ready[(frame - 1) / 8] & (1u << ((frame - 1) % 8)));
}

static int print_entry(void *ctx, const char *name, int is_dir)
{
    struct fos_lab_roll *r = ctx;
    if (is_dir) return 1;
    int no = 0;
    if (strcmp(name, "SHEET.BMP"))
    {
        if (name[0] != 'F' || strlen(name) != 7 || !digits(name + 1, 2) || strcmp(name + 3, ".BMP")) return 1;
        no = atoi(name + 1);
        if (no < 1 || no > r->shot) return 1;
    }
    char path[64];
    fos_lab_print_path(path, sizeof(path), r->key, no);
    if (!fos_print_valid(path, no)) return 1;
    if (!no) r->sheet = 1;
    else
    {
        r->ready[(no - 1) / 8] |= 1u << ((no - 1) % 8);
        r->developed++;
    }
    return 1;
}

/* paths found for a roll, to act on once their folders have been read */
struct found { int roll, n; char paths[8][64]; };

/* our folders in DCIM (not Canon's "100CANON"): which roll each holds, by
 * its tag file, and how many JPEGs; with found, the paths of those that
 * hold its roll */
struct jpeg_scan { struct fos_lab_roll *rolls; int n; int roll, count; struct found *found; const char *card; };

static int jpeg_file(void *ctx, const char *name, int is_dir)
{
    struct jpeg_scan *s = ctx;
    int len = (int) strlen(name);
    if (is_dir) return 1;
    if (len == 11 && !strncmp(name, "ROLL", 4) && digits(name + 4, 3) && !strcmp(name + 7, ".TXT"))
        s->roll = s->roll == -1 ? atoi(name + 4) : -2;  /* ambiguous tags */
    else if (len > 4 && !strcmp(name + len - 4, ".JPG")) s->count++;
    return 1;
}

static int jpeg_folder(void *ctx, const char *name, int is_dir)
{
    struct jpeg_scan *s = ctx;
    if (!is_dir || (strlen(name) == 8 && name[0] >= '1' && name[0] <= '9')) return 1;
    char dir[128];
    snprintf(dir, sizeof(dir), "%sDCIM/%s", s->card, name);
    s->roll = -1;
    s->count = 0;
    fos_port_list(dir, jpeg_file, s);
    for (int i = 0; i < s->n; i++)
    {
        struct fos_lab_roll *r = &s->rolls[i];
        if (s->roll != r->number || r->key != roll_key(s->card, s->roll)) continue;
        r->jpegs += s->count;
        if (strlen(dir) < sizeof(r->jpeg_dir)) strcpy(r->jpeg_dir, dir);
    }
    struct found *f = s->found;
    if (f && s->roll == f->roll && f->n < 8 && strlen(dir) < sizeof(f->paths[0])) strcpy(f->paths[f->n++], dir);
    return 1;
}

static void note_id(void *ctx, const char *card, const char *folder, const char *name, int number)
{
    fos_roll_mark(&((struct fos_roll_ids *) ctx)[roll_key(card, number) & 1], number);
}

static void verify_pairs(struct fos_lab_roll *r, struct fos_lab_frame *frames);

/* Page by roll ID so a long-running Digital stock never needs a larger
 * frame or queue allocation. Within a page keep the usual date order. */
int fos_lab_scan(struct fos_lab_roll *rolls, int max, int *page, int *pages, struct fos_lab_frame *scratch)
{
    struct scan s = { rolls, 0, max, 2, 1999, 0 };
    struct fos_roll_ids ids[2] = { 0 };
    each_log(note_id, ids);
    int count = 0;
    for (int n = 1999; n >= 2; n--) if (fos_roll_used(&ids[n & 1], n / 2)) count++;
    *pages = count ? (count + max - 1) / max : 1;
    *page = fos_clamp(*page, 0, *pages - 1);
    if (*pages > 1)
    {
        int rank = 0;
        for (int n = 1999; n >= 2; n--)
            if (fos_roll_used(&ids[n & 1], n / 2))
            {
                if (rank == *page * max) s.largest = n;
                if (++rank == (*page + 1) * max) { s.smallest = n; break; }
            }
    }
    each_log(scan_log, &s);
    struct fos_roll cam;
    fos_port_roll(&cam);
    for (int i = 0; i < s.n; i++)
    {
        struct fos_lab_roll *r = &rolls[i];
        const char *card = roll_card(r->key);
        char dir[64];
        snprintf(dir, sizeof(dir), "%sML/DARKROOM/R%03d", card, r->number);
        fos_port_list(dir, print_entry, r);

        r->in_camera = cam.loaded && fos_lab_key(cam.number) == r->key;
    }
    const char *primary = fos_port_card();
    char dcim[64];
    snprintf(dcim, sizeof(dcim), "%sDCIM", primary);
    struct jpeg_scan js = { rolls, s.n, -1, 0, 0, primary };
    fos_port_list(dcim, jpeg_folder, &js);

    /* Also scan DCIM JPEGs on alternate card */
    js.card = other_card(primary);
    if (js.card)
    {
        snprintf(dcim, sizeof(dcim), "%sDCIM", js.card);
        fos_port_list(dcim, jpeg_folder, &js);
    }

    for (int i = 0; i < s.n; i++) verify_pairs(&rolls[i], scratch);

    /* newest first */
    for (int i = 1; i < s.n; i++)
        for (int j = i; j > 0; j--)
        {
            struct fos_lab_roll *a = &rolls[j - 1], *b = &rolls[j];
            int c = strcmp(a->loaded, b->loaded);
            if (c > 0 || (c == 0 && a->key > b->key)) break;
            struct fos_lab_roll t = *a; *a = *b; *b = t;
        }
    return s.n;
}

/* ---------------------------------------------------------------- one roll's frames */

struct frames
{
    struct fos_lab_frame *frames;
    const struct fos_lab_roll *roll;
    int max, invalid, count;
    const char *card, *folder;
    struct found *logs;           /* deletion rechecks ownership from disk */
};

static void frames_header(void *ctx, const char *k, const char *v)
{
    struct frames *s = ctx;
    if (!s->logs) return;
    if ((!strcmp(k, "roll") && atoi(v) != s->roll->number) ||
        (!strcmp(k, "mode") && !strcmp(v, "Digital")) ||
        (!strcmp(k, "film") && film_index(v) != (s->roll->gone[0] ? -1 : s->roll->film)))
        s->invalid = 1;
}

static void frames_frame(void *ctx, int no, const char *file, const char *when, const char *fstop)
{
    struct frames *s = ctx;
    if (no < 1 || no > s->max || strlen(file) != 12 || !digits(file + 4, 4) ||
        strcmp(file + 8, ".CR2") || strchr(file, '/') || strchr(file, '\\') || strchr(file, ':'))
    {
        s->invalid = 1;
        return;
    }
    struct fos_lab_frame *f = &s->frames[no - 1];
    if (f->no && (s->logs || !s->roll->digital)) s->invalid = 1;
    f->no = no;
    snprintf(f->cr2, sizeof(f->cr2), "%sDCIM/%s/%s", s->card, s->folder, file);
    snprintf(f->when, sizeof(f->when), "%s", when);
    snprintf(f->fstop, sizeof(f->fstop), "%s", fstop);
}

static void frames_log(void *ctx, const char *card, const char *folder, const char *name, int number)
{
    struct frames *s = ctx;
    if (roll_key(card, number) != s->roll->key) return;
    s->count++;
    char path[64];
    snprintf(path, sizeof(path), "%sDCIM/%s/%s", card, folder, name);
    s->card = card;
    s->folder = folder;
    struct log_reader rd = { frames_header, frames_frame, s };
    if (!read_log(path, &rd)) s->invalid = 1;
    if (s->logs)
    {
        if (s->logs->n >= 8) s->invalid = 1;
        else strcpy(s->logs->paths[s->logs->n++], path);
    }
}

/* open a frame's file (path: ...DCIM/100CANON/IMG_0012.CR2), by Canon's
 * name for it if that isn't the log's. The log's name is Magic Lantern's file
 * prefix and the file number, and Canon's name can differ:
 *  - in Adobe RGB the prefix's first letter is '_' (IMG_0012 -> _MG_0012,
 *    and a user prefix ABCD0012 -> _BCD0012);
 *  - on the 5D Mark III the prefix is the user one (C59A) even while the
 *    camera names its files IMG_ or _MG_ (#31).
 * So, keeping the number: the first letter '_', then Canon's own two. The
 * name that opens stays in path; when none does, path is as it was. */
static void *try_frame_prefixes(char *path)
{
    void *f = fos_port_open(path, 0);
    if (f) return f;
    char *base = strrchr(path, '/');
    base = base ? base + 1 : path;
    if (strlen(base) != 12 || base[8] != '.') return 0;    /* PPPPnnnn.CR2 */
    char was[4];
    memcpy(was, base, 4);
    const char *try[3] = { was, "IMG_", "_MG_" };
    for (int k = 0; k < 3 && !f; k++)
    {
        memcpy(base, try[k], 4);
        if (!k) base[0] = '_';
        if (k && !memcmp(base, was, 4)) continue;       /* tried already */
        f = fos_port_open(path, 0);
    }
    if (!f) memcpy(base, was, 4);
    return f;
}

/* Canon writes into a DCIM folder that was on the card already when its
 * number is the one it is on, whatever its five letters (100DMCR6, left by
 * another device), while the log names Magic Lantern's 100CANON (#220). A
 * frame that isn't in the log's folder is looked for in the card's other
 * folders of the same number; path then names the one it is in. Only the
 * same number: in another one the same file number is another picture. */
#define SAME_NUMBER_MAX 8
struct same_number { const char *num; int n; char names[SAME_NUMBER_MAX][9]; };

static int same_number_entry(void *ctx, const char *name, int is_dir)
{
    struct same_number *s = ctx;
    if (is_dir && strlen(name) == 8 && !strncmp(name, s->num, 3) && s->n < SAME_NUMBER_MAX)
        memcpy(s->names[s->n++], name, 9);
    return 1;
}

static void *try_same_number_folders(char *path)
{
    char *dcim = strstr(path, "DCIM/");
    if (!dcim) return 0;
    char *folder = dcim + 5;                            /* NNNxxxxx/name */
    if (strlen(folder) < 10 || folder[8] != '/' || folder[0] < '1' || folder[0] > '9') return 0;
    char was[9], num[4], dir[64];
    memcpy(was, folder, 8); was[8] = 0;
    memcpy(num, folder, 3); num[3] = 0;
    int len = (int) (folder - path);                    /* the card and "DCIM/" */
    if (len >= (int) sizeof(dir)) return 0;
    memcpy(dir, path, len - 1); dir[len - 1] = 0;       /* ...DCIM, without the '/' */
    struct same_number s;
    memset(&s, 0, sizeof(s));
    s.num = num;
    fos_port_list(dir, same_number_entry, &s);
    for (int i = 0; i < s.n; i++)
    {
        if (!strcmp(s.names[i], was)) continue;
        memcpy(folder, s.names[i], 8);
        void *f = try_frame_prefixes(path);
        if (f) return f;
    }
    memcpy(folder, was, 8);
    return 0;
}

static void *open_frame_file(char *path)
{
    void *f = try_frame_prefixes(path);
    if (f) return f;
    f = try_same_number_folders(path);
    if (f) return f;

    /* If not found on original card, check alternate card ('A' <-> 'B') */
    if (path && (path[0] == 'A' || path[0] == 'B' || path[0] == 'a' || path[0] == 'b') && path[1] == ':')
    {
        char orig_drive = path[0];
        if (orig_drive == 'A') path[0] = 'B';
        else if (orig_drive == 'B') path[0] = 'A';
        else if (orig_drive == 'a') path[0] = 'b';
        else if (orig_drive == 'b') path[0] = 'a';

        f = try_frame_prefixes(path);
        if (!f) f = try_same_number_folders(path);
        if (f)
        {
            /* Found on alternate card! Keep path[0] updated to the working card */
            return f;
        }
        /* Restore original drive if not found on either */
        path[0] = orig_drive;
    }
    return 0;
}

/* For the usual one or two folders read the logs directly from the
 * current page. A destructive operation always relists the selected card. */
static int read_frames(const struct fos_lab_roll *r, struct fos_lab_frame *frames, int max, struct found *logs)
{
    memset(frames, 0, sizeof(*frames) * max);
    struct frames s = { .frames = frames, .roll = r, .max = max, .logs = logs };
    if (logs || r->nlogs > 2)
        each_log(frames_log, &s);
    else for (int i = 0; i < r->nlogs; i++)
    {
        char name[16];
        snprintf(name, sizeof(name), "ROLL_%03d.%s", r->number, r->lower[i] ? "txt" : "TXT");
        frames_log(&s, roll_card(r->key), r->folders[i], name, r->number);
    }
    if (s.invalid || s.count != r->nlogs) return -1;
    int n = 0;
    for (int i = 0; i < max; i++)
    {
        if (frames[i].no) n = i + 1;
        else frames[i].no = i + 1;
    }
    return n;
}

static int complete_jpeg(char *path)
{
    void *f = try_frame_prefixes(path);
    if (!f) return 0;
    int size = fos_port_size(path);
    uint8_t h[3], end[2];
    int ok = size > 32 && fos_port_read(f, h, 3) == 3 &&
             h[0] == 0xff && h[1] == 0xd8 && h[2] == 0xff &&
             fos_port_seek(f, size - 2) >= 0 && fos_port_read(f, end, 2) == 2 &&
             end[0] == 0xff && end[1] == 0xd9;
    fos_port_close(f);
    return ok;
}

static void verify_pairs(struct fos_lab_roll *r, struct fos_lab_frame *frames)
{
    r->pending = r->shot;
    if (!r->developed) return;
    int n = r->jpeg_dir[0] ? read_frames(r, frames, FOS_MAX_FRAMES, 0) : 0;
    for (int i = 0; i < r->shot; i++)
    {
        if (!fos_lab_ready(r, i + 1)) continue;
        const char *base = i < n ? strrchr(frames[i].cr2, '/') : 0;
        char path[96];
        if (base)
        {
            snprintf(path, sizeof(path), "%s%s", r->jpeg_dir, base);
            strcpy(path + strlen(path) - 3, "JPG");
            if (complete_jpeg(path)) { r->pending--; continue; }
        }
        r->ready[i / 8] &= ~(1u << (i % 8));
    }
}

/* Never treat a guessed folder, another card or a substituted camera
 * prefix as authority to remove an original. Adobe RGB only replaces the
 * first character of the logged prefix with an underscore. */
static void *open_owned(char *path)
{
    void *f = fos_port_open(path, 0);
    if (f) return f;
    char *name = strrchr(path, '/') + 1;
    char first = *name;
    *name = '_';
    f = fos_port_open(path, 0);
    if (!f) *name = first;
    return f;
}

static int resolve_frames(const struct fos_lab_roll *r, struct fos_lab_frame *frames, int max, struct found *logs)
{
    int n = read_frames(r, frames, max, logs);
    if (n < 0 || (logs && n != r->shot)) return -1;
    /* a frame whose file has gone (deleted on the camera, or never a RAW)
     * can't be developed */
    char seen[4] = "";                  /* the prefix of Canon's names on this roll */
    for (int i = 0; i < n; i++)
    {
        if (!frames[i].cr2[0])
        {
            if (logs) return -1;
            frames[i].missing = 1;
            continue;
        }
        void *f = logs ? open_owned(frames[i].cr2) : open_frame_file(frames[i].cr2);
        if (f)
        {
            fos_port_close(f);
            const char *base = strrchr(frames[i].cr2, '/');
            base = base ? base + 1 : frames[i].cr2;
            if (!seen[0] && strlen(base) == 12) memcpy(seen, base, 4);
            continue;
        }
        if (logs)
        {
            /* A fallback match can be viewed, but the log might be its
             * only record. Keep both until the owner can be established. */
            f = open_frame_file(frames[i].cr2);
            if (f) { fos_port_close(f); return -1; }
        }
        frames[i].missing = 1;
        /* shot with Image quality set to a JPEG one: Canon's .JPG of the
         * same name is there instead, and the darkroom can say so */
        char *ext = strrchr(frames[i].cr2, '.');
        if (!ext || strcmp(ext, ".CR2")) continue;
        memcpy(ext, ".JPG", 4);
        f = logs ? open_owned(frames[i].cr2) : open_frame_file(frames[i].cr2);
        if (f)
        {
            fos_port_close(f);
            frames[i].jpeg = 1;         /* cr2 names the JPEG now */
        }
        else memcpy(ext, ".CR2", 4);
    }
    /* a file that isn't there by any name is called by the roll's other
     * names, as the camera would have named it: _MG_0012.CR2 in Adobe RGB,
     * not the log's IMG_0012.CR2 (#17) */
    for (int i = 0; i < n && seen[0]; i++)
    {
        if (!frames[i].missing || frames[i].jpeg || !frames[i].cr2[0]) continue;
        char *base = strrchr(frames[i].cr2, '/');
        base = base ? base + 1 : frames[i].cr2;
        if (strlen(base) == 12 && base[8] == '.') memcpy(base, seen, 4);
    }
    return n;
}

int fos_lab_frames(const struct fos_lab_roll *r, struct fos_lab_frame *frames, int max)
{
    return resolve_frames(r, frames, max, 0);
}

/* ---------------------------------------------------------------- deleting a roll */

/* A folder of ours: the roll's prints (ML/DARKROOM/Rnnn: Fnn.BMP, Fnn.ZOM, SHEET.BMP),
 * or its folder in DCIM (IMG_0102.JPG and the roll's tag, ROLL012.TXT).
 * Those files go, the tag last and only once the rest has (a folder that
 * couldn't all go is still the roll's, to delete again), then the folder
 * once nothing else is in it: one with anything left is never removed. The
 * names are taken first and removed after, not while the folder is read.
 * How many files couldn't be removed; a folder that stays adds to *dirs. */
#define SWEEP_MAX (2 * FOS_MAX_FRAMES + 2)       /* each frame's print and its zoom file, the sheet */
struct sweep
{
    const struct fos_lab_frame *frames;
    int count, jpeg, n;
    char names[SWEEP_MAX][13];
};

static int own_print(const struct sweep *s, const char *name, int len)
{
    if (!s->jpeg)
        return !strcmp(name, "SHEET.BMP") ||
               (len == 7 && name[0] == 'F' && digits(name + 1, 2) &&
                atoi(name + 1) > 0 && atoi(name + 1) <= s->count &&
                (!strcmp(name + 3, ".BMP") || !strcmp(name + 3, ".ZOM")));
    if (len != 12 || strcmp(name + 8, ".JPG")) return 0;
    for (int i = 0; i < s->count; i++)
    {
        const char *base = strrchr(s->frames[i].cr2, '/');
        if (base && (name[0] == base[1] || name[0] == '_') &&
            !strncmp(name + 1, base + 2, 7)) return 1;
    }
    return 0;
}

static int sweep_entry(void *ctx, const char *name, int is_dir)
{
    struct sweep *s = ctx;
    int len = (int) strlen(name);
    if (!is_dir && s->n < SWEEP_MAX && own_print(s, name, len))
        memcpy(s->names[s->n++], name, len + 1);
    return 1;
}

static int sweep(const char *dir, int tag, const struct fos_lab_frame *frames, int count, int *dirs)
{
    struct sweep s = { .frames = frames, .count = count, .jpeg = tag != 0 };
    fos_port_list(dir, sweep_entry, &s);
    char path[160];
    int failed = 0;
    for (int i = 0; i <= s.n; i++)
    {
        if (i < s.n) snprintf(path, sizeof(path), "%s/%s", dir, s.names[i]);
        else if (failed || !tag) break;
        else snprintf(path, sizeof(path), "%s/ROLL%03d.TXT", dir, tag);
        failed += remove_logged(path);
    }
    int left = fos_port_list(dir, first_only, 0);       /* < 0: there was none */
    *dirs += left ? left > 0 : remove_logged(dir);
    return failed;
}

int fos_lab_delete(const struct fos_lab_roll *batch, int whole, struct fos_lab_frame *frames)
{
    int roll = batch->number;
    if (whole && (batch->unsafe || batch->digital || fos_port_get(FS_MODE) == FOS_DIGITAL)) return -1;
    struct fos_roll cam;
    fos_port_roll(&cam);
    if (cam.loaded && fos_lab_key(cam.number) == batch->key) return -1;
    const char *card = roll_card(batch->key);
    struct found logs = { .roll = roll };
    int n = whole ? resolve_frames(batch, frames, FOS_MAX_FRAMES, &logs)
                  : read_frames(batch, frames, FOS_MAX_FRAMES, 0);
    if (n < 0 || n != batch->shot) return -1;

    struct found f = { .roll = roll };
    snprintf(f.paths[f.n++], sizeof(f.paths[0]), "%sML/DARKROOM/R%03d", card, roll);
    struct jpeg_scan js = { 0, 0, -1, 0, &f, card };
    char dcim[64];
    snprintf(dcim, sizeof(dcim), "%sDCIM", card);
    if (fos_port_list(dcim, jpeg_folder, &js) < 0) return -1;
    int failed = 0, dirs = 0;
    for (int i = 0; i < f.n; i++) failed += sweep(f.paths[i], i ? roll : 0, frames, n, &dirs);
    if (whole)
    {
        for (int i = 0; i < n; i++)
            if (!frames[i].missing || frames[i].jpeg) failed += remove_logged(frames[i].cr2);
        if (!failed)
            for (int i = 0; i < logs.n; i++) failed += remove_logged(logs.paths[i]);
    }
    failed += dirs;
    char msg[64];
    snprintf(msg, sizeof(msg), "lab: roll %03d: deleted %s, %d left", roll, whole ? "all" : "prints", failed);
    fos_port_log(msg);
    return failed;
}
