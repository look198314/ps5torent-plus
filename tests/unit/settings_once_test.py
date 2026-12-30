#!/usr/bin/env python3
"""The one-time encryption reset (src/daemon/settings.c) on any machine: python3 tests/unit/settings_once_test.py (needs gcc)."""
import json, os, re, subprocess, sys, tempfile
R = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))); T = tempfile.mkdtemp(prefix="settings-test-"); C = f"{T}/data/Transmission/transmission/config"; os.makedirs(C)
for d, f in (("common", "ps5tm_common.h"), ("daemon", "settings.c")):
    s = open(f"{R}/src/{d}/{f}", encoding="utf-8").read(); open(f"{T}/{f}", "w", encoding="utf-8").write(s.replace('"/data/', f'"{T}/data/'))
open(f"{T}/t.c", "w").write(r'''#include "ps5tm_common.h"
#include <stdarg.h>
void shim_log(const char *f, ...) { va_list a; va_start(a, f); vprintf(f, a); va_end(a); puts(""); }
int ensure_dir(const char *p) { return mkdir(p, 0755) && errno != EEXIST ? -1 : 0; }
int write_file_atomic(const char *p, const void *d, size_t n) { FILE *f = fopen(p, "wb"); if (!f) return -1; fwrite(d, 1, n, f); return fclose(f); }
int guard_load(char (*l)[GUARD_PATH], int m) { return 0; }
int guard_normalize(const char *i, char *o, size_t n) { return -1; }
int guard_find(char (*l)[GUARD_PATH], int n, const char *p) { return -1; }
void ps5tm_guard_remember_default(const char *p, int o) {}
int main(void) { guard_enforce_settings(); return 0; }
''')
subprocess.check_call(["gcc", "-w", "-D_GNU_SOURCE", "-DPS5TM_DAEMON", "-DPS5TM_HOST_TEST", '-DSHIM_VERSION="t"', f"-I{T}", f"-I{R}/src/common", f"-I{R}/src", f"{T}/t.c", f"{T}/settings.c", "-o", f"{T}/t"])
P = C + "/settings.json"; bad = 0
def put(v): json.dump({"encryption": v, "peer-limit-global": 77, "download-dir": "/dev/null/ps5tm-no-download-folder"}, open(P, "w"), indent=4)
def run(name, want):
    global bad; r = subprocess.run([f"{T}/t"], capture_output=True, text=True); j = json.load(open(P)); ok = r.returncode == 0 and j["encryption"] == want and j["peer-limit-global"] == 77; bad |= not ok
    print("ok  " if ok else "FAIL", name, "" if ok else (r, j))
for m in ("utp_off_once", "connections_once", "speed_profile_056_once"): open(f"{C}/{m}", "w").write("1\n")
put(2); run("stuck at 'required': allowed after the update, the rest stays", 0)
put(2); run("chosen again by the user later: stays", 2)
os.remove(C + "/encryption_allowed_0510_once"); put("required"); run("a text value", 0)
print("FAILED" if bad else "all passed"); sys.exit(bad)
