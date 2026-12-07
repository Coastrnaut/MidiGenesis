"""Removal of test temporary folders (chore C11, 2026-12-06). %TEMP% had about 200,000 MidiGenesis test leftovers:
`shutil.rmtree(path, ignore_errors=True)` silently leaves a folder holding a read-only file (git objects of planted
repositories) or a file another process still holds for a moment. cleanup_temp() clears read-only attributes and
retries for up to 2 s; MG_KEEP_TEMP=1 keeps the folder for debugging a failure. Used by every Python test that makes
a folder with tempfile.mkdtemp (the mg_repo_check rule temp-cleanup checks this)."""
import os
import shutil
import stat
import sys
import time
from pathlib import Path


def _writable(func, path, _exc):
    try:
        os.chmod(path, stat.S_IWRITE)
        func(path)
    except OSError:
        pass  # retried below


def remove_tree(path):
    """Removes a folder tree; True when nothing is left."""
    p = Path(path)
    for _ in range(10):
        if not p.exists():
            return True
        if sys.version_info >= (3, 12):
            shutil.rmtree(p, onexc=_writable)
        else:
            shutil.rmtree(p, onerror=_writable)
        if not p.exists():
            return True
        time.sleep(0.2)
    return not p.exists()


def cleanup_temp(path):
    """End-of-test removal of a temporary folder, kept when MG_KEEP_TEMP=1."""
    if os.environ.get("MG_KEEP_TEMP") == "1":
        print(f"MG_KEEP_TEMP=1: kept {path}", file=sys.stderr)
        return
    if not remove_tree(path):
        print(f"warning: could not remove the temporary folder {path}", file=sys.stderr)
