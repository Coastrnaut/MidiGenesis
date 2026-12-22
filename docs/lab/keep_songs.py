"""Keep every song a research script makes, as a .mid a person can import into a DAW (RP-185, owner rule 2026-12-05).

Same layout and index columns as engineering's runner (scripts/experiments/run_experiment.py, keep_song):

    out/experiments/<experiment>/<run-utc>/songs/<arm>/<unit>_s<seed>.mid   (+ .mgl / .mgproj sources beside it)
    out/experiments/<experiment>/<run-utc>/songs/index.csv   (file,kind,experiment,arm,unit,seed,model,sha256,command)

Each run gets its own <run-utc> folder (a second run in the same second gets <run-utc>-2), a taken file name gets
_2, _3, and nothing here ever overwrites or deletes a file. out/ is gitignored: commit paths and hashes, never MIDI.

    songs = Songs("paper-x3")                    # claims a new run folder
    songs.keep("out/x/a_s1.mid", arm="density", unit="a", seed=1, sources=["out/x/a_s1.mgproj"])
"""
import csv
import datetime
import hashlib
import os
import shutil
import string
import threading
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
SONGS = ROOT / "out" / "experiments"
INDEX = ("file", "kind", "experiment", "arm", "unit", "seed", "model", "sha256", "command")
SONG_EXTS = (".mid", ".midi")
NAME_CHARACTERS = set(string.ascii_letters + string.digits + "._-")


def safe_name(text: str) -> str:
    """The text as a file name: each run of other characters (spaces, slashes, accents) becomes one dash."""
    name, in_run = "", False
    for character in text:
        if character in NAME_CHARACTERS:
            name, in_run = name + character, False
        elif not in_run:
            name, in_run = name + "-", True
    return name


def utc_stamp():
    return datetime.datetime.now(datetime.timezone.utc).strftime("%Y%m%dT%H%M%SZ")


def sha256_path(path: Path) -> str:
    """sha256 of a file, or of `<sha256>  <name>` lines of the files of a folder (a project directory)."""
    if path.is_dir():
        lines = [f"{hashlib.sha256(f.read_bytes()).hexdigest()}  {f.relative_to(path).as_posix()}"
                 for f in sorted(path.rglob("*")) if f.is_file()]
        return hashlib.sha256("\n".join(lines).encode("utf-8")).hexdigest()
    return hashlib.sha256(path.read_bytes()).hexdigest()


def free_name(dest: Path) -> Path:
    base, n = dest, 2
    while dest.exists():
        dest, n = base.with_name(f"{base.stem}_{n}{base.suffix}"), n + 1
    return dest


def copy_any(src: Path, dest: Path):
    if src.is_dir():
        shutil.copytree(src, dest)
    else:
        shutil.copyfile(src, dest)


class Songs:
    """The songs folder of one run of one research experiment. Safe to share between threads."""

    def __init__(self, experiment, root=SONGS):
        self.experiment = safe_name(experiment)
        stamp, n = utc_stamp(), 2
        run = Path(root) / self.experiment / stamp
        while True:  # claim the folder atomically: never reuse (or clear) an earlier run's folder
            try:
                run.mkdir(parents=True)
                break
            except FileExistsError:
                run, n = run.with_name(f"{stamp}-{n}"), n + 1
        self.dir = run / "songs"
        self.dir.mkdir()
        self.count = 0
        self._lock = threading.Lock()

    def keep(self, path, arm, unit, seed, model="", command="", sources=()):
        """Copy a song (.mid, or a .mgl/.mgproj when there is no MIDI) to songs/<arm>/<unit>_s<seed><ext>, put its
        sources beside it with the same name, list every copied file in songs/index.csv; returns the kept path.
        A missing song is skipped (returns None): a failed generation has nothing to keep."""
        path = Path(path)
        if not path.exists():
            return None
        arm, unit, seed = (safe_name(str(x)) for x in (arm, unit, seed))
        with self._lock:
            folder = self.dir / arm
            folder.mkdir(exist_ok=True)
            dest = free_name(folder / f"{unit}_s{seed}{path.suffix.lower()}")
            copy_any(path, dest)
            kept = [(dest, "midi" if dest.suffix in SONG_EXTS else "source")]
            for src in map(Path, sources):
                if src.exists() and src.resolve() != path.resolve():
                    to = free_name(dest.with_name(dest.stem + (".project" if src.is_dir() else src.suffix.lower())))
                    copy_any(src, to)
                    kept.append((to, "source"))
            index = self.dir / "index.csv"
            new = not index.exists()
            with index.open("a", newline="", encoding="utf-8") as f:
                w = csv.writer(f)
                if new:
                    w.writerow(INDEX)
                for p, kind in kept:
                    self.count += kind == "midi"
                    w.writerow([p.relative_to(self.dir).as_posix(), kind, self.experiment, arm, unit, seed, model or "",
                                sha256_path(p), command])
        return dest


def command_of(argv):
    """A short, path-free command for the index: the program's base name and every argument except file paths."""
    argv = [str(a) for a in argv]
    rest = [a for a in argv[1:] if not (os.path.splitext(a)[1].lower() in (".mid", ".midi", ".mgl", ".mgproj", ".wav")
                                         or "/" in a or "\\" in a)]
    return " ".join([os.path.basename(argv[0])] + rest) if argv else ""


def set_aside(path):
    """Keep an earlier run's log instead of clearing it: rename `x.jsonl` to `x.<utc>.jsonl` (never overwrites)."""
    path = Path(path)
    if path.exists():
        path.rename(free_name(path.with_name(f"{path.stem}.{utc_stamp()}{path.suffix}")))
