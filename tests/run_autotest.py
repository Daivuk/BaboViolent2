#!/usr/bin/env python3
"""Run the bv2 client on one autotest script (Phase T3) and check its exit code.

Usage: run_autotest.py <bv2> <scratch dir> <script> <expected exit code> <expected result text> [--art-pack] [--timeout <s>]
The client gets a fresh pref dir, a windowed config and the placeholder data; with --art-pack, the fixture art pack
(tests/art_pack_fixture.py, ROBO-264) stacked over it. On Linux without a display it runs
under its own Xvfb. 0 = pass, 1 = fail, 2 = timeout (ADR 0025); the result text names the path, so a test passes only by the path it is for.
"""
import os
import shutil
import sys

import art_pack_fixture
from autotest_client import run_client

exe, scratch, script, expected, result = sys.argv[1], sys.argv[2], os.path.abspath(sys.argv[3]), int(sys.argv[4]), sys.argv[5]
pref = os.path.join(scratch, os.path.splitext(os.path.basename(script))[0])
extra = sys.argv[6:]
if "--art-pack" in extra:  # the client finds the fixture through BV2_DATA_DIR (ADR 0069)
    extra.remove("--art-pack")
    pack = pref + "-pack"
    shutil.rmtree(pack, ignore_errors=True)
    art_pack_fixture.make(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "content", "base-pack.tsv"), pack)
    os.environ["BV2_DATA_DIR"] = pack
returncode, out = run_client(exe, pref, script, extra_args=extra)
print(out[-4000:])
if returncode != expected:
    print(f"FAIL: exit code {returncode}, expected {expected}")
    sys.exit(1)
if result not in out:
    print(f"FAIL: no '{result}' in the output")
    sys.exit(1)
print(f"ok: {os.path.basename(script)} exited {expected}")
