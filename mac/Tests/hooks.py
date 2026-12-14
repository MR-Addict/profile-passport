import json
import os
from pathlib import Path
import subprocess
import tempfile


def run(home, action, valid=True):
    result = subprocess.run(["/usr/bin/python3", "hook-config.py", action],
                            env=dict(os.environ, HOME=str(home)), capture_output=True, check=valid)
    if not valid:
        assert result.returncode and b"Invalid hooks-owner.json" in result.stderr


def exercise(existing):
    with tempfile.TemporaryDirectory() as path:
        home = Path(path)
        target = home / ".codex/hooks.json"
        if existing is not None:
            target.parent.mkdir()
            target.write_text(json.dumps(existing))
        run(home, "check")
        run(home, "install")
        config = target.read_bytes()
        assert config.count(b"cael-codex-hook") == 3
        run(home, "install")
        assert target.read_bytes() == config
        run(home, "remove")
        if existing is not None:
            assert json.loads(target.read_bytes()) == existing
        else:
            assert not target.exists()

exercise(None)
exercise({})
exercise({"hooks": {}})
exercise({"hooks": {"Stop": []}})
exercise({"hooks": {"Stop": [{"hooks": [{"type": "command", "command": "true"}]}], "PostToolUse": []}, "other": 11})
print("PASS Codex hook configuration install, update and uninstall in temporary HOME")

with tempfile.TemporaryDirectory() as sandbox:
    home = Path(sandbox)
    run(home, "install")
    hooks = home / ".codex/hooks.json"
    state = home / "Library/Application Support/Cael Station/hooks-owner.json"
    config = hooks.read_bytes()
    owner = json.loads(state.read_text())
    assert owner == dict(created=True, had_hooks=False, empty=[])
    for invalid in ({"created": True}, dict(owner, created=1), dict(owner, extra=True),
                    dict(owner, had_hooks=True), dict(owner, empty=["Stop"]),
                    dict(created=False, had_hooks=True, empty=["Other"]),
                    dict(created=False, had_hooks=True, empty=["Stop", "Stop"])):
        state.write_text(json.dumps(invalid))
        for action in ("check", "install", "remove"):
            run(home, action, valid=False)
            assert hooks.read_bytes() == config and json.loads(state.read_text()) == invalid
print("PASS invalid ownership records leave hooks and metadata untouched")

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
