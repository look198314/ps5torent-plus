#!/usr/bin/env python3
# Builds updater.cc for this machine (no root, any architecture) and checks the automatic update against a local "GitHub", PLDMGR and ELF loader.
#   python3 tests/unit/auto_update_test.py        needs g++, libcurl and OpenSSL headers, and an earlier ./build.sh
import hashlib, json, os, re, socket, subprocess, sys, tempfile, threading, time
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
R = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", ".."))
W = tempfile.mkdtemp(prefix="auto-update-")
src = open(R + "/src/manager/updater.cc", encoding="utf-8").read().replace('"/data/', f'"{W}/data/').replace('"/mnt/', f'"{W}/mnt/')
open(W + "/updater.cc", "w", encoding="utf-8").write(src)
subprocess.run(["g++", "-std=gnu++17", "-w", "-DPS5TM_MANAGER", "-DPS5TM_HOST_TEST", "-ffunction-sections", "-Wl,--gc-sections", "-I" + R + "/src/manager", "-I" + R + "/src", "-I" + R + "/src/common",
                R + "/tests/unit/auto_update_test.cc", W + "/updater.cc", R + "/src/manager/json_util.cc", "-lcurl", "-lcrypto", "-lpthread", "-o", W + "/t"], check=True)
OLD, NEW = b"\x7fELF old" + b"x" * 5000, b"\x7fELF new" + b"y" * 9000
sha = lambda b: hashlib.sha256(b).hexdigest()
S = {}
class H(BaseHTTPRequestHandler):
    def log_message(self, *a): pass
    def do_GET(self):
        p = self.path; S["hits"].append(p); o, n = S["old"], S["new"]
        b = {"/latest": json.dumps({"tag_name": n}).encode(), "/history": json.dumps({"history": S["history"]}).encode(),
             f"/dl/{o}/ps5torent-{o}.elf.sha256": sha(OLD).encode(), f"/dl/{n}/ps5torent-{n}.elf.sha256": sha(b"other" if S.get("bad") else NEW).encode(),
             f"/dl/{n}/ps5torent-{n}.elf": NEW}.get(p)
        if S.get("late") and n in p and S["hits"].count(p) == 1: b = None      # the files of the release are not there at the first look
        if b is None: self.send_error(404); return
        self.send_response(200); self.send_header("Content-Length", str(len(b))); self.end_headers()
        if S.get("slow") and p.endswith(f"-{n}.elf"):
            for i in range(0, len(b), 256): self.wfile.write(b[i:i + 256]); self.wfile.flush(); time.sleep(1)
        else: self.wfile.write(b)
web = ThreadingHTTPServer(("127.0.0.1", 0), H); threading.Thread(target=web.serve_forever, daemon=True).start()
ld = socket.create_server(("127.0.0.1", 0)); sent = []
def loader():
    while True:
        c, _ = ld.accept(); d = b""
        while (x := c.recv(65536)): d += x
        c.close(); sent.append(d)
threading.Thread(target=loader, daemon=True).start()
fails = 0
def check(name, ok, info=""):
    global fails; fails += not ok; print("ok  " if ok else "FAIL", name, "" if ok else info)
PL = W + "/data/pldmgr/payloads/ps5torent"; OWN = W + "/data/Transmission/update/ps5torent-update.elf"
def run(old="0.5.9", new="0.5.10", known=True, keep=False, **kw):
    sent.clear(); env = {k: v for k, v in kw.items() if k.startswith("T_")}
    if not keep: subprocess.run(["rm", "-rf", "--", W + "/data"], check=True)
    os.makedirs(PL, exist_ok=True); os.makedirs(W + "/data/Transmission", exist_ok=True); f = f"{PL}/ps5torent-{old}.elf"
    if known:
        open(f, "wb").write(OLD); json.dump({"filename": os.path.basename(f), "version": old}, open(f + ".json", "w")); open(W + "/data/pldmgr/autoload.txt", "w").write(os.path.basename(f) + "\n")
    S.clear(); S.update(old=old, new=new, hits=[], history=[f] if known else [], bad=kw.get("bad"), late=kw.get("late"), slow=kw.get("slow"))
    u = f"http://127.0.0.1:{web.server_port}"
    e = dict(os.environ, no_proxy="127.0.0.1", T_VERSION=old, T_SECONDS=env.pop("T_SECONDS", "6"), PS5TM_UPDATER_API=u + "/latest", PS5TM_UPDATER_RELEASES=u + "/dl", PS5TM_UPDATER_PLDMGR=u + "/history",
             PS5TM_UPDATER_ELFLDR=f"127.0.0.1:{ld.getsockname()[1]}", PS5TM_UPDATER_AUTO_PAUSE="1", **env)
    return subprocess.run([W + "/t"], env=e, capture_output=True, text=True, timeout=90).stdout
o = run()
check("newer release: downloaded, sent to the loader, the old program exits", sent == [NEW] and "EXIT" in o, o)
check("the file of PLDMGR is replaced, with its description and autoload", os.listdir(PL).count("ps5torent-0.5.10.elf") == 1 and not os.path.exists(PL + "/ps5torent-0.5.9.elf")
      and json.load(open(PL + "/ps5torent-0.5.10.elf.json"))["version"] == "0.5.10" and open(W + "/data/pldmgr/autoload.txt").read().strip() == "ps5torent-0.5.10.elf", os.listdir(PL))
check("the message is shown", "announce: me_update_installing 0.5.10" in o, o)
o = run(keep=True); check("the same version is not started again within 10 minutes", sent == [] and "not again" in o, o)
o = run(new="0.5.9"); check("the same version: nothing happens", sent == [] and len(S["hits"]) == 1, S["hits"])
o = run(old="0.5.10", new="0.5.9"); check("an older release: nothing happens", sent == [] and len(S["hits"]) == 1, S["hits"])
o = run(bad=True); check("a wrong SHA-256: not installed, the old file stays", sent == [] and open(PL + "/ps5torent-0.5.9.elf", "rb").read() == OLD and "EXIT" not in o, o)
check("... and the failure is told once", o.count("announce: me_update_failed 0.5.10") == 1, o)
o = run(late=True); check("files of the release appear later: installed at the next attempt", sent == [NEW], o)
o = run(known=False); check("the started file is unknown: the new version is kept in our folder and started", sent == [NEW] and open(OWN, "rb").read() == NEW, o)
os.remove(W + "/data/Transmission/update_auto.txt"); o = run(known=False, keep=True)
check("... and is not downloaded again at the next start", sent == [NEW] and not any(h.endswith("0.5.10.elf") for h in S["hits"]), S["hits"])
o = run(T_NO_AUTO="1"); check("automatic installing is off: only offered", sent == [] and '"state":"available"' in o, o)
o = run(T_NO_CHECK="1"); check("checking is off: GitHub is not asked", sent == [] and S["hits"] == [], S["hits"])
o = run(T_BUSY="1", T_SECONDS="12"); check("waits while an archive is being unpacked", sent == [NEW], o)
o = run(slow=True, T_SECONDS="50"); check("a slow line (longer than 30 s): installed", sent == [NEW], o)
print("FAILED" if fails else "all passed"); sys.exit(bool(fails))
