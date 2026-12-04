#!/usr/bin/env python3
"""Fast repository file enumeration for the governance/docs/policy checks (standard library only).

A root-level ``Path.rglob`` or ``os.walk`` descends into build trees, ``out/`` and the agent worktrees under
``.claude/worktrees`` (each a full checkout with its own build tree), which made single checks take minutes.
``repo_files(root)`` lists the repository files via ``git ls-files`` (tracked plus untracked files that are not
ignored) when ``root`` is the top level of a git work tree, and otherwise walks ``root`` while pruning
``.git``, top-level ``build``/``out``/``.claude`` and tool caches. Self-tests plant defects in temp
directories, which are not git work trees, so they always take the walk.

Import from a script run with ``python -I`` (the script directory is not on sys.path then)::

    sys.path.insert(0, str(Path(__file__).resolve().parent))
    import repo_files
"""
import os
import subprocess
from pathlib import Path

# Pruned at the top level only: generated trees and agent worktrees, never part of the repository's sources.
TOP_LEVEL_SKIP = frozenset({"build", "out", ".claude"})
# Pruned at any depth: VCS metadata, tool caches and virtual environments.
ANY_LEVEL_SKIP = frozenset({".git", "node_modules", "__pycache__", ".venv", "venv", ".vs", ".mypy_cache",
                            ".pytest_cache"})

_cache = {}


def _git_list(root: Path, untracked: bool):
    """Repository-relative posix paths from git, or None when root is not a git work tree top level."""
    try:
        top = subprocess.run(["git", "-C", str(root), "rev-parse", "--show-toplevel"], capture_output=True,
                             text=True, timeout=60)
        if top.returncode != 0 or not top.stdout.strip() or Path(top.stdout.strip()).resolve() != root:
            return None
        argv = ["git", "-C", str(root), "-c", "core.quotepath=off", "ls-files", "-z", "--cached"]
        if untracked:
            argv += ["--others", "--exclude-standard"]
        r = subprocess.run(argv, capture_output=True, timeout=120)
        if r.returncode != 0:
            return None
    except (OSError, subprocess.SubprocessError):
        return None
    # Tracked and non-ignored files are repository files by definition (build/, out/ and .claude/worktrees/ are
    # ignored); callers keep their own path filters.
    return {rel for rel in r.stdout.decode("utf-8", errors="surrogateescape").split("\0") if rel}


def _walk(root: Path, skip_any=ANY_LEVEL_SKIP, skip_top=TOP_LEVEL_SKIP):
    out = set()
    for dirpath, dirnames, filenames in os.walk(root):
        top = Path(dirpath) == root
        dirnames[:] = [d for d in dirnames if d not in skip_any and not (top and d in skip_top)]
        rel_dir = Path(dirpath).relative_to(root).as_posix()
        for name in filenames:
            out.add(name if rel_dir == "." else f"{rel_dir}/{name}")
    return out


def list_files(root, untracked: bool = True, use_git: bool = True, skip_any=ANY_LEVEL_SKIP,
               skip_top=TOP_LEVEL_SKIP):
    """(sorted repository-relative posix paths of existing files under root, True when git listed them).

    git work tree top level: ``git ls-files --cached`` (plus ``--others --exclude-standard`` when untracked),
    tracked files deleted from the work tree dropped. Anything else (or use_git=False): a walk that prunes
    directories named in skip_any at any depth and in skip_top directly below root.
    """
    root = Path(root).resolve()
    key = (str(root), untracked, use_git, frozenset(skip_any), frozenset(skip_top))
    if key not in _cache:
        listed = _git_list(root, untracked) if use_git else None
        if listed is None:
            _cache[key] = (sorted(_walk(root, skip_any, skip_top)), False)
        else:
            _cache[key] = (sorted(rel for rel in listed if (root / rel).is_file()), True)
    files, used_git = _cache[key]
    return list(files), used_git


def repo_files(root, untracked: bool = True, **kw) -> list:
    """Sorted repository-relative posix paths of existing files under root (see list_files)."""
    return list_files(root, untracked, **kw)[0]


def find(root, names=None, suffixes=None, under=None, untracked: bool = True) -> list:
    """Absolute Paths of repository files filtered by base name, suffix (lower-case, with dot) and prefix dirs.

    ``under`` is a repository-relative directory (or a tuple of them); only files below it are returned.
    """
    root = Path(root).resolve()
    names = {names} if isinstance(names, str) else (set(names) if names else None)
    suffixes = {suffixes} if isinstance(suffixes, str) else (set(suffixes) if suffixes else None)
    if isinstance(under, str):
        under = (under,)
    prefixes = tuple(u.strip("/") + "/" for u in under) if under else None
    out = []
    for rel in repo_files(root, untracked=untracked):
        if prefixes and not rel.startswith(prefixes):
            continue
        base = rel.rsplit("/", 1)[-1]
        if names is not None and base not in names:
            continue
        if suffixes is not None and os.path.splitext(base)[1].lower() not in suffixes:
            continue
        out.append(root / rel)
    return out
