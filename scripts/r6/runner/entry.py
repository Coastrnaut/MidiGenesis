"""Frozen experiment entries: text, sha256 (experiments-r6.md freeze rule) and recorded fields."""
import hashlib
import re
from pathlib import Path

from . import CONFIGURATIONS

INDEX_ROW = re.compile(r"^\| \[(E\d+)\]\(#e\d+\) \|.*\| `([0-9a-f]{64})` \|\s*$", re.M)
FIELD = re.compile(r"^- \*\*(.+?)\*\*: (.*)$")
ENTRY_ID = re.compile(r"^E\d+$")


def normalised_text(path: Path) -> str:
    """UTF-8 text with CRLF normalised to LF (the committed files are LF; autocrlf checkouts hash the same)."""
    return path.read_bytes().decode("utf-8").replace("\r\n", "\n")


def sha256_text(text: str) -> str:
    return hashlib.sha256(text.encode("utf-8")).hexdigest()


def entry_texts(text: str) -> dict:
    """{Exx: entry text}: from the `## Exx` line up to, not including, the next line starting with `## `, trailing
    newlines removed."""
    lines = text.split("\n")
    out = {}
    for i, line in enumerate(lines):
        m = re.match(r"^## (E\d+)\s*$", line)
        if not m:
            continue
        j = i + 1
        while j < len(lines) and not lines[j].startswith("## "):
            j += 1
        out[m.group(1)] = "\n".join(lines[i:j]).rstrip("\n")
    return out


def index_hashes(text: str) -> dict:
    return {m.group(1): m.group(2) for m in INDEX_ROW.finditer(text)}


def fields(entry_text: str) -> dict:
    out = {}
    for line in entry_text.split("\n"):
        m = FIELD.match(line)
        if m:
            out[m.group(1).strip()] = m.group(2).strip()
    return out


def _list(value: str) -> list:
    v = (value or "").strip()
    if not v or v.lower().startswith("none"):
        return []
    return [t.strip() for t in v.split(",") if t.strip()]


def _family(value: str):
    v = (value or "").strip()
    if not v or v.lower().startswith("none") or v == "-":
        return None
    return v.split()[0]


class Entry:
    def __init__(self, eid: str, text: str, index_sha: str | None):
        self.id = eid
        self.text = text
        self.sha256 = sha256_text(text)
        self.index_sha256 = index_sha
        f = fields(text)
        self.fields = f
        self.weight = (f.get("Evidence weight") or "").strip()
        self.family = _family(f.get("Claim family (Holm)"))
        self.moves = _list(f.get("Claim reasons it may move"))
        self.methods = _list(f.get("Methods (R6-127 ids)"))
        self.fallback = (f.get("Fallback method") or "").strip() or None
        self.support_rule = (f.get("Support predicate") or "").strip() or None
        build = f.get("Build configuration per arm") or ""
        found = [c for c in CONFIGURATIONS if re.search(r"(?<![\w-])" + re.escape(c) + r"(?![\w-])", build)]
        self.configurations = found or ["release"]
        self.paper = {k: f.get(f"Back to the paper if {k}") for k in ("supported", "null", "contrary")}

    @property
    def confirmatory(self) -> bool:
        """An entry whose primary is an inferential test (weight contrast); censuses and checks skip the gate."""
        return self.weight == "contrast"

    @property
    def number(self) -> str:
        return self.id[1:]

    def record(self) -> dict:
        return {"weight": self.weight, "family": self.family, "moves": self.moves, "methods": self.methods,
                "fallback": self.fallback, "support_rule": self.support_rule,
                "configurations": self.configurations}


def load(root: Path, experiments_rel: str):
    """(entries by id, index hashes) of the experiments file under root."""
    text = normalised_text(root / experiments_rel)
    idx = index_hashes(text)
    return {eid: Entry(eid, t, idx.get(eid)) for eid, t in entry_texts(text).items()}, idx
