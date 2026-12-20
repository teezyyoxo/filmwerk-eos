"""Run the camera capture loop against a simulated 60D card, then develop
a selected batch through the existing desktop simulator. Run from sim/.
The camera routines are compiled directly from the fork with host stand-ins
for Canon's file counter, RTC and file calls. No camera or SD card is used.
"""
import hashlib
import os
from pathlib import Path
import re
import shutil
import subprocess
import tempfile

os.chdir(Path(__file__).resolve().parent)
subprocess.run(["make", "-s", "out/sim-san", "out/mkcr2", "out/tables/TABLES.txt"], check=True)
camera = Path("../../fork/src/filmroll.c").read_text()


def section(start, end):
    return camera[camera.index(start):camera.index(end, camera.index(start))]


# Keep the capture state names and defaults identical to the module.
config = re.findall(r'CONFIG_INT\("filmroll\.\w+",\s*(\w+),\s*(-?\d+)\)', camera)
saved = Path("../../fork/src/filmos_mod.h").read_text()
assert all(f"MODULE_CONFIG({var})" in saved for var, _ in config)
prefix = r"""
#include <assert.h>
#include <stdlib.h>
#include <time.h>
#include <unistd.h>
#include "fos_roll_ids.h"
#define COERCE(x,a,b) ((x)<(a)?(a):(x)>(b)?(b):(x))
#define MIN(a,b) ((a)<(b)?(a):(b))
#define dbg(...) ((void)0)
#define NotifyBox(...) ((void)0)
static unsigned ms = 100;
static int writing, short_write;
#define get_ms_clock() ms
#define job_state_ready_to_take_pic() (!writing)
#define fos_port_alloc malloc
#define fos_port_free free
static int checkpoint_write(void *f, const void *p, int n) {
    return fos_port_write(f, p, short_write ? n/2 : n);
}
#define fos_port_write checkpoint_write
#define beep() ((void)0)
#define beep_times(n) ((void)0)
#define saves_raw() 1
#define get_file_prefix() "IMG_"
#define get_dcim_dir_suffix() "CANON"
#define current_fstop() 0
#define FIO_CreateFileOrAppend(p) fopen(p,"ab")
#define FIO_WriteFile(f,p,n) ((int)fwrite(p,1,n,f))
#define FIO_CloseFile fclose
#define fio_free free
static char *read_entire_file(const char *path, int *size) {
    FILE *f=fopen(path,"rb"); if (!f) return NULL;
    fseek(f,0,SEEK_END); *size=ftell(f); rewind(f);
    char *buf=calloc(*size+1,1); assert(buf);
    assert(fread(buf,1,*size,f)==(size_t)*size); fclose(f); return buf;
}
#define is_file(p) (access(p,F_OK)==0)
struct card { const char *drive_letter; int folder_number, file_number; };
static struct card card = {"B",100,9963};
#define get_shooting_card() (&card)
static void LoadCalendarFromRTC(struct tm *t) {
    *t=(struct tm){.tm_year=126,.tm_mon=11,.tm_mday=10};
}
static const struct fos_film stocks[] = {{.key="portra400"},{.key="ektar100"}};
const struct fos_film *fos_films=stocks;
int fos_nfilms=2;
void fos_format_fstop(char *s,int n,int i) { snprintf(s,n,"2.8"); }
"""
state = "\n".join(f"static int {var}={default};" for var, default in config)
pointers = ",".join(f"&{var}" for var, _ in config)
code = (prefix + state + "\n" +
        section("static char log_path", "/* ---------------------------------------------------------------- debug log")
        .replace("static struct semaphore *capture_lock;", "") +
        section("static void update_log_path", "/* ---------------------------------------------------------------- camera settings") +
        section("#if FOS_DIGITAL_CAMERA\n/* Roll IDs", "/* ---------------------------------------------------------------- the film OS host") +
        "\nstatic int *state[]={" + pointers + "};\n" + r"""
static void edge_case(const char *test) {
    film_mode=FOS_DIGITAL;
    card.file_number=100;
    assert(load_roll(0,36,100,100));
    if (!strcmp(test,"checkpoint") || !strcmp(test,"short") || !strcmp(test,"changed")) {
        card.file_number=136;
        assert(poll_frames() && frames_shot==36);
        card.file_number++;
        if (!strcmp(test,"checkpoint")) assert(!rename("B:/ML/SETTINGS","B:/ML/SAVED"));
        else short_write=1;
        for (int k=0;k<20;k++) {
            ms+=500;
            assert(!poll_frames() && log_error && last_file_number==136 && roll_number==1);
        }
        if (!strcmp(test,"checkpoint")) assert(!rename("B:/ML/SAVED","B:/ML/SETTINGS"));
        if (!strcmp(test,"changed")) {
            FILE *log=fopen("B:/DCIM/100CANON/ROLL_002.TXT","ab");
            assert(log); fputs("# touched by another writer\n",log); fclose(log);
        }
        short_write=0;
        ms+=3100;
        assert(poll_frames() && !log_error && frames_shot==1 && last_file_number==137);
        assert(roll_number==(!strcmp(test,"changed") ? 3 : 2));
        restore_batch();
        assert(frames_shot==1 && last_file_number==137 && roll_film==0);
        assert(!rename("B:/ML/SETTINGS","B:/ML/SAVED"));
        assert(!load_roll(1,36,100,137) && roll_film==0 && frames_shot==1);
        return;
    }
    int stale=!strcmp(test,"stale"), moved=!strcmp(test,"folder");
    card.file_number=stale || moved ? 107 : 601;
    if (moved) card.folder_number=101;
    if (stale) restore_batch();  /* Canon's real counter is ahead of the log */
    assert(!poll_frames() && frames_shot==0);
    ms+=1600; writing=1;
    assert(!poll_frames() && frames_shot==0);
    writing=0;
    assert(poll_frames() && last_file_number==card.file_number);
    assert(frames_shot==(!strcmp(test,"gap") ? 2 : (stale || moved) ? 1 : 0));
    assert(poll_frames() && roll_number==(moved ? 2 : 1));
}
int main(int argc, char **argv) {
    if (argc==2) { edge_case(argv[1]); return 0; }
    int total = atoi(argv[1]), n = atoi(argv[2]);
    FILE *f = fopen("state","rb");
    if (f) {
        for (unsigned i=0;i<sizeof(state)/sizeof(*state);i++)
            assert(fread(state[i],sizeof(int),1,f)==1);
        fclose(f);
        assert(colour_theme == FOS_THEME_FILMWERK && lv_theme == FOS_THEME_OCEAN &&
               plate_theme == FOS_THEME_SILVER);
        card.file_number=last_file_number; card.folder_number=roll_folder;
    }
    else {
        colour_theme = FOS_THEME_FILMWERK;
        lv_theme = FOS_THEME_OCEAN;
        plate_theme = FOS_THEME_SILVER;
    }
    restore_batch();
    if (roll_loaded) {
        card.file_number=last_file_number; card.folder_number=roll_folder;
    } else {
        film_mode=atoi(argv[3]);
        assert(load_roll(0,36,card.folder_number,card.file_number));
    }
    if (argc > 4) {
        int film = atoi(argv[4]);
        assert(load_roll(film,36,card.folder_number,last_file_number));
    }
    while (n) {
        int burst = n < 71 ? n : 71;
        card.file_number+=burst;
        if (card.file_number>9999) { card.file_number-=9999; card.folder_number++; }
        if (!poll_frames()) { ms+=1600; assert(poll_frames()); }
        assert(last_file_number==card.file_number);
        if (DIGITAL) assert(!end_due && !need_wind && frames_shot<=36);
        n-=burst;
    }
    if (!DIGITAL) assert(frames_shot==36 && end_due);
    printf("%d %d %d %d\n", total,roll_number,frames_shot,roll_film);
    f=fopen("state","wb"); assert(f);
    for (unsigned i=0;i<sizeof(state)/sizeof(*state);i++)
        assert(fwrite(state[i],sizeof(int),1,f)==1);
    return fclose(f);
}
""")


def checksum(path):
    return hashlib.sha256(path.read_bytes()).digest()


with tempfile.TemporaryDirectory(dir="out") as temp:
    root = Path(os.path.relpath(temp))
    source = root / "capture.c"
    source.write_text(code)
    driver = (root / "capture").resolve()
    subprocess.run(["cc", "-std=gnu99", "-DFOS_SIMULATOR", "-I..", "-fsanitize=address,undefined",
                    str(source), "port_files.c", "-o", str(driver)], check=True)
    for test in ("checkpoint", "short", "changed", "jump", "gap", "stale", "folder"):
        work = root / test
        folder = work / "B:/DCIM/100CANON"
        folder.mkdir(parents=True)
        (work / "B:/ML/SETTINGS").mkdir(parents=True)
        if test == "folder":
            (folder / "IMG_0105.CR2").touch()
            folder = folder.parent / "101CANON"
            folder.mkdir()
        files = {"gap": ["IMG_0102.CR2", "_MG_0601.CR2"], "stale": ["IMG_0107.CR2"],
                 "folder": ["IMG_0107.CR2"]}.get(test, [])
        for name in files:
            (folder / name).touch()
        subprocess.run([driver, test], check=True, cwd=work, env=dict(os.environ, FOS_CARD="B:/"))
        logs = sorted(folder.glob("ROLL_*.TXT"))
        if test in ("checkpoint", "short", "changed"):
            assert len(logs) == (3 if test == "changed" else 2)
            assert logs[-1].read_text().count("IMG_0137.CR2") == 1
            if test == "changed":
                assert logs[1].read_text().endswith("# touched by another writer\n")
        else:
            assert len(logs) == 1
            assert re.findall(r"IMG_(\d+).CR2", logs[0].read_text()) == [name[4:8] for name in files]
        print(f"Digital recovery passed: {test}", flush=True)

    raw = root / "source.CR2"
    subprocess.run(["out/mkcr2",raw,"--small"],check=True,stderr=subprocess.DEVNULL)
    digest = checksum(raw)
    for mode in range(3):
        work = root / str(mode)
        card = work / "B:"
        for folder in (100, 101):
            (card / "DCIM" / f"{folder}CANON").mkdir(parents=True)
        (card/"ML/SETTINGS").mkdir(parents=True)
        previous = 0
        for total in ([36, 37, 41, 101, 1001] if mode == 2 else [41]):
            if mode == 2 and total == 101:
                # Simulate power loss before the module settings were saved.
                (work/"state").unlink()
            for i in range(previous + 1, total + 1):
                folder = "100CANON" if i <= 36 else "101CANON"
                os.link(raw, card / "DCIM" / folder / f"IMG_{(9962+i)%9999+1:04d}.CR2")
            report = subprocess.check_output([driver, str(total), str(total-previous), str(mode)],
                                             text=True, cwd=work, env=dict(os.environ, FOS_CARD="B:/"))
            previous = total
            rows = []
            for log in sorted(card.glob("DCIM/*/ROLL_*.TXT")):
                data = log.read_text()
                batch = re.findall(r"^(\d+)  (IMG_\d+\.CR2)", data, re.M)
                if mode == 2:
                    assert "mode = Digital" in data and "film = portra400" in data
                    assert [int(i) for i, _ in batch] == list(range(1, len(batch)+1))
                    assert len(batch) <= 36
                rows.extend(log.parent / name for _, name in batch)
            expected = [card / "DCIM" / ("100CANON" if i <= 36 else "101CANON") /
                        f"IMG_{(9962+i)%9999+1:04d}.CR2" for i in range(1,total+1)]
            assert rows == expected[:total if mode == 2 else 36]
            print(f"mode {mode}, exposures {total}, capture state {report.strip()}", flush=True)

    # Select the current (partial) batch and confirm development via INFO and SET.
    lab = card / "ML/DARKROOM"
    lab.mkdir(parents=True)
    for table in Path("out/tables").glob("LOOK*.LUT"):
        shutil.copyfile(table,lab/table.name)
    number, shot = map(int, report.split()[1:3])
    scene = root/"scene.txt"
    scene.write_text(f"roll 0 {shot} 36 {number}\nopen darkroom\n1000 set\n1800 info\n2600 set\n130000 end\n")
    env = dict(os.environ, FOS_MODE="2", FOS_SIZE="0", FOS_CARD=str(card)+"/")
    result = subprocess.run(["out/sim-san",scene,"-"],env=env,stderr=subprocess.PIPE,text=True,check=True)
    if not (lab / f"R{number:03d}/SHEET.BMP").exists():
        raise AssertionError(result.stderr[-6000:])
    prints = list((lab / f"R{number:03d}").glob("F*.BMP"))
    assert len(prints) == shot and len(list(card.glob("DCIM/*/*.JPG"))) == shot
    assert checksum(raw) == digest and all(p.samefile(raw) for p in rows)
    print(f"Manual development: {shot} prints, JPEGs and a contact sheet; all {len(rows)} RAWs retained.")

    # Switch to Basic and use the existing whole-roll delete key sequence
    # on the developed Digital batch. Only derived prints may disappear.
    scene.write_text("noroll\nopen darkroom\n1000 up\n1600 left\n2500 info\n3400 set\n5500 end\n")
    subprocess.run(["out/sim-san",scene,"-"],env=dict(env,FOS_MODE="0"),
                   check=True,stderr=subprocess.DEVNULL)
    assert not prints[0].exists() and all(p.samefile(raw) for p in rows)
    assert (rows[-1].parent / f"ROLL_{number:03d}.TXT").is_file()

    # Extend the catalogue past 48 rows, navigate to its oldest page,
    # and develop all 36 frames of the first batch on that page.
    for extra in range(number+1,50):
        (rows[-1].parent/f"ROLL_{extra:03d}.TXT").write_text(
            f"roll = {extra:03d}\nfilm = portra400\nmode = Digital\nexposures = 36\nloaded = 2026-12-10 00:00\n")
    scene.write_text("noroll\nopen darkroom\n" +
                     "".join(f"{1000+i*200} wr\n" for i in range(49)) +
                     "12000 info\n13000 set\n180000 end\n")
    subprocess.run(["out/sim-san",scene,"-"],env=env,check=True,stderr=subprocess.DEVNULL)
    assert len(list((lab/"R001").glob("F*.BMP"))) == 36
    assert (lab/"R001/SHEET.BMP").is_file()
    assert checksum(raw) == digest and all(p.samefile(raw) for p in rows)
    print("Older catalogue page: full 36-frame sheet. Digital RAW protection survives mode changes.")

    # Saturate the day's conventional JPEG names. Develop every remaining
    # batch in the simulator, including the previously deleted prints.
    for k in range(9):
        suffix = f" {k+1}" if k else ""
        (card/"DCIM"/f"Dec1210 Portra400{suffix}").mkdir(exist_ok=True)
    for k in range(26):
        suffix = chr(ord("A")+k) if k else ""
        (card/"DCIM"/f"DEC1210{suffix}").mkdir(exist_ok=True)
    scene.write_text("noroll\nopen darkroom\n1200 info\n2100 set\n3500000 end\n")
    result = subprocess.run(["out/sim-san",scene,"-"],env=env,check=True,
                            stderr=subprocess.PIPE,text=True)
    assert len(list(lab.glob("R*/F*.BMP"))) == 1001, result.stderr[-4000:]
    assert len(list(lab.glob("R*/SHEET.BMP"))) == 28
    assert len(list(card.glob("DCIM/*/*.JPG"))) == 1001
    assert list(card.glob("DCIM/PRINT*/*.JPG"))
    assert checksum(raw) == digest and all(p.samefile(raw) for p in rows)
    print("1,001 frames developed, 1,001 JPEGs, 28 contact sheets; all RAWs verified.")

    # A manual stock change after development must skip occupied IDs,
    # preserve earlier logs and remain selected after another restart.
    before = {p: checksum(p) for p in card.glob("DCIM/*/ROLL_*.TXT")}
    for args in (["1002","1","2","1"], ["1003","1","2"]):
        report = subprocess.check_output([driver,*args],text=True,cwd=work,
                                         env=dict(os.environ,FOS_CARD="B:/"))
    assert report.split()[1:] == ["50","2","1"]
    assert all(checksum(p) == old for p,old in before.items())
    print("Stock change and restart: roll 050, two Ektar frames. Earlier logs unchanged.")
