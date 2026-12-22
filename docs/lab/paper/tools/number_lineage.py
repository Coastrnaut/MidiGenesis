"""Do the numbers in the MGChart paper still equal the result files they came from? (RP-289)

    python -I docs/lab/paper/tools/number_lineage.py [--paper FILE] [--table FILE] [--root C:/GIT]

The table (rp289-number-lineage.tsv) has one row per number. `anchor` is the paper text around the number, with the
number in «marks». `how` is a short Python expression that reads the number from `source`, using the names in
read_source() below. The check fails (exit 1) when the paper number is not the one in the table, when a source file
changed, or when a number no longer equals its source. Rows already marked "mismatch" are printed but do not fail.
A source written FILE@HASH is an append-only file: its first lines, up to the point where they had that sha256.
Exit 2: a source file is not on this machine, so the check is incomplete.
"""
import argparse, csv, hashlib, io, json, re, subprocess, sys
from decimal import Decimal
from pathlib import Path

LAB = Path(__file__).resolve().parents[2]
CLOSED = ("holdout", "steer", "codex-wave", "codex-exchange", "docs/lab/owner")  # never opened
WORDS = {"seven": 7, "eight": 8, "sixteen": 16, "seventeen": 17, "twenty-five": 25}
DIGITS = r"\d+(?:,\d{3})*"
NUMBER = r"[+-]?" + DIGITS + r"(?:\.\d+)?"
csv.field_size_limit(10**9)


def load(root, source):
    """Bytes of FILE, of FILE@HASH (leading lines) or of REPO!COMMIT:FILE (a file in a git commit)."""
    if any(word in source.lower() for word in CLOSED):
        raise PermissionError("closed path: " + source)
    if "!" in source:
        repo, blob = source.split("!")
        if not (root / repo).is_dir():
            raise FileNotFoundError(source)
        return subprocess.run(["git", "-C", str(root / repo), "show", blob], capture_output=True, check=True).stdout
    name, _, want = source.partition("@")
    if (root / name).is_dir():  # a folder counts as the list of the names in it
        return "\n".join(sorted(p.name for p in (root / name).iterdir())).encode()
    data = (root / name).read_bytes()
    if not want:
        return data
    digest, size = hashlib.sha256(), 0
    for line in data.split(b"\n"):
        line += b"\n"
        digest.update(line)
        size += len(line)
        if digest.hexdigest().startswith(want):
            return data[:size]
    raise ValueError(f"no leading part of {name} has sha256 {want}")


def table(data):
    return list(csv.DictReader(io.StringIO(data.decode("utf-8-sig"), newline=""), delimiter="\t"))


def read_source(root, source, data):
    """The names an expression in the `how` column may use."""
    text = data.decode("utf-8", "replace")
    names = {"text": text, "re": re, "Counter": __import__("collections").Counter}
    if source.partition("@")[0].endswith(".json"):
        names["data"] = json.loads(text)
    if source.partition("@")[0].endswith(".tsv"):
        rows = names["rows"] = table(data)
        names["pick"] = lambda **want: [r for r in rows if all(r[k] == v for k, v in want.items())]
    names["add"] = lambda column, rows: sum(float(r[column]) for r in rows)
    names["num"] = lambda cell: float(cell) if cell else float("nan")
    names["find"] = lambda pattern: re.search(pattern, text, re.S).group(1).replace(",", "")
    names["other"] = lambda name: table(load(root, name))
    names["step"] = lambda row: json.loads(load(root, source.rsplit("/", 1)[0] + "/" + row["store"] + "/step.json"))
    return names


def value(shown):
    return Decimal(WORDS.get(shown.lower(), shown.replace(",", "")))


def equal(shown, found):
    """Equal at the precision the paper prints (half a unit of the last digit)."""
    want = value(shown)
    return abs(want - Decimal(str(found))) <= Decimal(1).scaleb(want.as_tuple().exponent) / 2


def in_paper(paper, row):
    """(line, number) printed at the row's anchor, nearest to the recorded line. Other digits there may be anything."""
    before, shown, after = re.fullmatch(r"(.*)«(.+?)»(.*)", row["anchor"], re.S).groups()
    loose = lambda s: re.sub(r"(\\ )+", r"\\s+", re.sub(DIGITS, lambda m: DIGITS, re.escape(s)))
    target = NUMBER if shown[-1].isdigit() else r"[A-Za-z-]+"
    hits = [(paper.count("\n", 0, m.start(1)) + 1, m.group(1))
            for m in re.finditer(loose(before) + f"({target})" + loose(after), paper)]
    return min(hits, key=lambda h: abs(h[0] - int(row["line"])), default=None)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--paper", type=Path, default=LAB / "paper/mgchart-manuscript.md")
    ap.add_argument("--table", type=Path, default=LAB / "research-review-audit/rp289-number-lineage.tsv")
    ap.add_argument("--root", type=Path, default=Path("C:/GIT"))
    args = ap.parse_args()
    paper, sources, bad, missing, counts = args.paper.read_text(encoding="utf-8"), {}, 0, 0, {}
    for row in table(args.table.read_bytes()):
        problem, found, hit = "", None, in_paper(paper, row)
        status = row["status"]
        if hit is None:
            problem = "text around the number not found in the paper"
        elif value(hit[1]) != value(row["number"]):
            problem = f"paper now says {hit[1]}, the table has {row['number']}"
        if row["how"]:
            try:
                if row["source"] not in sources:
                    data = load(args.root, row["source"])
                    sources[row["source"]] = hashlib.sha256(data).hexdigest(), read_source(args.root, row["source"], data)
                sha, names = sources[row["source"]]
                found = eval(row["how"], names)
                if sha != row["sha256"]:
                    problem += "; source file changed"
                if hit and not equal(hit[1], found) and status != "mismatch":
                    problem += f"; source says {found}"
                if hit and equal(hit[1], found) and status == "mismatch":
                    problem += "; marked mismatch but now equal, update the table"
            except FileNotFoundError:
                missing += 1
            except (ValueError, KeyError, IndexError, AttributeError, StopIteration) as error:
                problem += f"; cannot read the number from its source ({error!r})"
        counts[status] = counts.get(status, 0) + 1
        where = f"line {hit[0] if hit else row['line']}: {row['measures']}"
        if problem:
            bad += 1
            print(f"FAIL {where}: {problem.lstrip('; ')} [{row['source']}]")
        elif status == "mismatch":
            print(f"known mismatch, {where}: paper {row['number']}, source {found} [{row['source']}]")
    print(", ".join(f"{k} {v}" for k, v in sorted(counts.items())), f"| failures {bad}, sources missing here {missing}")
    sys.exit(1 if bad else 2 if missing else 0)


if __name__ == "__main__":
    main()
