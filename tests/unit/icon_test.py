#!/usr/bin/env python3
"""The icon installation on any machine: python3 tests/unit/icon_test.py (needs g++ and the generated files of ./build.sh)."""
import os, re, subprocess, sys, tempfile
R = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))); T = tempfile.mkdtemp(prefix="icon-test-")
for d in ("data/Transmission/icon", "data/Transmission/logs", "user/app", "user/appmeta"): os.makedirs(f"{T}/{d}")
for f in ("icon.cc", "ui_internal.h"):
    s = open(f"{R}/src/manager/{f}", encoding="utf-8").read(); open(f"{T}/{f}", "w", encoding="utf-8").write(re.sub(r'"/(data|user)/', rf'"{T}/\1/', s))
open(f"{T}/test.cc", "w").write(open(f"{R}/tests/unit/icon_test.cc").read())
subprocess.check_call(["g++", "-std=gnu++17", "-w", "-DPS5TM_MANAGER", "-DPS5TM_HOST_TEST", "-ffunction-sections", "-Wl,--gc-sections", f"-I{T}", f"-I{R}/src/manager", f"-I{R}/src", f"-I{R}/src/common", f"-I{R}/.deps/build/generated", f"{T}/test.cc", f"{T}/icon.cc", "-lpthread", "-o", f"{T}/t"])
sys.exit(subprocess.call([f"{T}/t"]))
