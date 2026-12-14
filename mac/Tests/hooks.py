import json
import os
from pathlib import Path
import subprocess
import tempfile

def exercise(existing):
    with tempfile.TemporaryDirectory() as path:
        home = Path(path)
        target = home / ".codex/hooks.json"
        if existing is not None:
            target.parent.mkdir()
            target.write_text(json.dumps(existing))
        def run(action):
            subprocess.run(["/usr/bin/python3", "hook-config.py", action], env=dict(os.environ, HOME=path), check=True)
        run("check")
        run("install")
        config = target.read_bytes()
        assert config.count(b"cael-codex-hook") == 3
        run("install")
        assert target.read_bytes() == config
        run("remove")
        if existing is not None:
            assert json.loads(target.read_bytes()) == existing
        else:
            assert not target.exists()

exercise(None)
exercise({})
exercise({"hooks": {"Stop": []}})
exercise({"hooks": {"Stop": [{"hooks": [{"type": "command", "command": "true"}]}], "PostToolUse": []}, "other": 11})
print("PASS Codex hook configuration install, update and uninstall in temporary HOME")

with tempfile.TemporaryDirectory() as sandbox:
    event = {"turn_id": "anon-turn", "session_id": "private-id", "prompt": "DO NOT PERSIST",
             "cwd": "PRIVATE PATH", "hook_event_name": "UserPromptSubmit"}
    result = subprocess.run([".build/test-hook"], env=dict(os.environ, HOME=sandbox, CFFIXED_USER_HOME=sandbox),
                            input=json.dumps(event).encode(), capture_output=True, check=True, timeout=3)
    assert not result.stderr and not result.stdout
    folder = Path(sandbox) / "Library/Application Support/Cael Station/Inbox"
    [receipt] = list(folder.glob("*.json"))
    raw = receipt.read_text()
    assert not any(s in raw for s in event.values())
    output = json.loads(raw)
    assert set(output) == {"timestamp", "id", "kind"} and output["kind"] == 4
    assert receipt.stat().st_mode & 0o077 == 0
print("PASS helper stdin → private anonymous event file, no output")
