#!/usr/bin/env python3
import json
import os
import subprocess
import sys
import time

mode = sys.argv[1] if len(sys.argv) > 1 else "echo"

if mode == "claude_mock":
    prompt = sys.stdin.read().strip()
    print(json.dumps({"type": "system", "subtype": "init", "session_id": "mock-sess-42"}), flush=True)
    print(json.dumps({
        "type": "assistant",
        "session_id": "mock-sess-42",
        "message": {"content": [{"type": "text", "text": f"ECHO:{prompt}"}]}
    }), flush=True)
elif mode == "stderr_flood":
    # Emit >64KB to stderr to verify parent drains continuously without deadlock.
    sys.stderr.write("E" * 80000 + "\n")
    sys.stderr.flush()
    print("DONE_FLOOD", flush=True)
elif mode == "spawn_sleep":
    child = subprocess.Popen([sys.executable, "-c", "import time; time.sleep(60)"])
    print(f"GRANDCHILD_PID:{child.pid}", flush=True)
    time.sleep(60)
else:
    print(f"ARG_OK:{' '.join(sys.argv[1:])}", flush=True)
