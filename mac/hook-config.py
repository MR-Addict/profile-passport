"""Install or remove only Cael Station command hooks. Never modify Codex trust."""
import json
import os
from pathlib import Path
import shlex
import sys
import tempfile

EVENTS = ("UserPromptSubmit", "Stop", "Interrupt")


def replace(path, content):
    path.parent.mkdir(parents=True, exist_ok=True, mode=0o700)
    fd, tmp = tempfile.mkstemp(prefix=".cael-", dir=path.parent)
    try:
        with os.fdopen(fd, "w") as stream:
            json.dump(content, stream, ensure_ascii=False, indent=2)
            stream.write("\n")
        os.replace(tmp, path)
    finally:
        Path(tmp).unlink(missing_ok=True)


def read_owner(state):
    owner = json.loads(state.read_text())
    if (not isinstance(owner, dict) or set(owner) != {"created", "had_hooks", "empty"}
            or type(owner["created"]) is not bool or type(owner["had_hooks"]) is not bool
            or not isinstance(owner["empty"], list)
            or any(event not in EVENTS for event in owner["empty"])
            or len(set(owner["empty"])) != len(owner["empty"])
            or (owner["created"] and owner["had_hooks"])
            or (not owner["had_hooks"] and owner["empty"])):
        raise ValueError("Invalid hooks-owner.json")
    return owner


def configure(home, action):
    path = home / ".codex/hooks.json"
    state = home / "Library/Application Support/Cael Station/hooks-owner.json"
    executable = home / "Applications/Cael Station.app/Contents/Helpers/cael-codex-hook"
    command = shlex.quote(str(executable))
    if path.is_symlink():
        raise ValueError("Refusing to replace a symlink at ~/.codex/hooks.json")
    if action == "remove" and not path.exists():
        return
    original = path.read_bytes() if path.exists() else None
    root = json.loads(original) if original is not None else {}
    had_hooks = "hooks" in root
    hooks = root.setdefault("hooks", {})
    if not isinstance(hooks, dict):
        raise ValueError("Expected an object under hooks")
    owner = read_owner(state) if state.exists() else dict(
        created=original is None, had_hooks=had_hooks, empty=[key for key in EVENTS if hooks.get(key) == []])
    for event in EVENTS:
        settings = hooks.get(event, [])
        if not isinstance(settings, list):
            raise ValueError("Invalid existing hook group " + event)
        found = False
        output = []
        for group in settings:
            entries = group.get("hooks") if isinstance(group, dict) else None
            if not isinstance(entries, list):
                output.append(group)
                continue
            remaining = []
            for handler in entries:
                ours = isinstance(handler, dict) and handler.get("type") == "command" and handler.get("command") == command
                if ours:
                    found = True
                    if action == "remove":
                        continue
                remaining.append(handler)
            if remaining or not entries:
                output.append({**group, "hooks": remaining})
        if not found and action in ("install", "check"):
            output.append({"hooks": [{"type": "command", "command": command, "async": True, "timeout": 1}]})
        if output or (event in hooks and not found) or event in owner["empty"]:
            hooks[event] = output
        else:
            hooks.pop(event, None)
    if action == "check":
        return
    if (path.read_bytes() if path.exists() else None) != original:
        raise ValueError("hooks.json was modified during installation. Retry.")
    if action == "install":
        if not state.exists():
            replace(state, owner)
    elif action == "remove" and owner["created"] and root == {"hooks": {}}:
        path.unlink(missing_ok=True)
        return
    if action == "remove" and not hooks and not owner["had_hooks"]:
        root.pop("hooks", None)
    if original is None or json.loads(original) != root:
        replace(path, root)


if __name__ == "__main__":
    if len(sys.argv) != 2 or sys.argv[1] not in ("check", "install", "remove"):
        raise SystemExit("Usage: hook-config.py check|install|remove")
    os.umask(0o077)
    configure(Path.home(), sys.argv[1])
