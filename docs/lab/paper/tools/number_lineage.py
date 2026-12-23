"""Do the numbers in the MGChart paper still equal the result files they came from? (RP-289)

    python -I docs/lab/paper/tools/number_lineage.py [--paper FILE] [--table FILE] [--root C:/GIT]

The table (rp289-number-lineage.tsv) has one row per number. `anchor` is the paper text around the number, with the
number in «marks». `how` is a short Python expression that reads the number from `source`. The check fails (exit 1) when
the paper number is not the one in the table, when a source file changed, or when a number no longer equals its source.
Rows already marked "mismatch" are printed but do not fail.
A source written FILE@HASH is an append-only file: its first lines, up to the point where they had that sha256.
Exit 2: a source file is not on this machine, so the check is incomplete.

An expression in `how` may use the names in read_source() below. Three of them read a page of text:
  number('refused ', ' of 1000')   the number between these two texts; it stops unless exactly one place fits
  lines('-failed')                 all lines that hold this text; it stops if there is none
  cells('step | silent_new')       the rows of the table whose heading row begins so, each a list of its cells
"""
import argparse, csv, hashlib, io, json, string, subprocess, sys
from collections import Counter
from decimal import Decimal
from pathlib import Path

LAB = Path(__file__).resolve().parents[2]
CLOSED = ("holdout", "steer", "codex-wave", "codex-exchange", "docs/lab/owner")  # never opened
WORDS = {"seven": 7, "eight": 8, "sixteen": 16, "seventeen": 17, "twenty-five": 25}
LETTERS = string.ascii_letters + "-"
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


def positions(text, part):
    """Every position in the text where the part begins."""
    place = text.find(part)
    while place >= 0:
        yield place
        place = text.find(part, place + 1)


def number_between(text, before, after=""):
    """The number between these two texts, without its commas. Stops unless exactly one place fits."""
    found = []
    for place in positions(text, before):
        start = end = place + len(before)
        while text[end:end + 1] and text[end] in "0123456789.,":
            end += 1
        shown = text[start:end].rstrip(".,")  # a point or comma at the end belongs to the sentence
        if shown and text.startswith(after, start + len(shown)):
            found.append(shown.replace(",", ""))
    if len(found) != 1:
        raise ValueError(f"{len(found)} numbers stand between {before!r} and {after!r}, not 1")
    return found[0]


def lines_with(text, part):
    """All lines that hold this part. Stops if there is none, so that a wrong part cannot pass as a count of 0."""
    found = [line for line in text.split("\n") if part in line]
    if not found:
        raise ValueError(f"no line holds {part!r}")
    return found


def page_table(text, heading):
    """The rows of the table whose heading row begins so, each a list of its cells. Stops unless one table fits."""
    lines = text.split("\n")
    starts = [i for i, line in enumerate(lines) if line.startswith("| " + heading)]
    if len(starts) != 1:
        raise ValueError(f"{len(starts)} tables begin with {heading!r}, not 1")
    rows = []
    for line in lines[starts[0] + 2:]:  # the line below the heading row is only a ruler
        if not line.startswith("|"):
            break
        rows.append([cell.strip() for cell in line.strip().strip("|").split("|")])
    return rows


def read_source(root, source, data):
    """The names an expression in the `how` column may use."""
    text = data.decode("utf-8", "replace")
    names = {"text": text, "Counter": Counter}
    names["number"] = lambda before, after="": number_between(text, before, after)
    names["lines"] = lambda part: lines_with(text, part)
    names["cells"] = lambda heading: page_table(text, heading)
    if source.partition("@")[0].endswith(".json"):
        names["data"] = json.loads(text)
    if source.partition("@")[0].endswith(".tsv"):
        rows = names["rows"] = table(data)
        names["pick"] = lambda **want: [r for r in rows if all(r[k] == v for k, v in want.items())]
    names["add"] = lambda column, rows: sum(float(r[column]) for r in rows)
    names["num"] = lambda cell: float(cell) if cell else float("nan")
    names["other"] = lambda name: table(load(root, name))
    names["step"] = lambda row: json.loads(load(root, source.rsplit("/", 1)[0] + "/" + row["store"] + "/step.json"))
    return names


def value(shown):
    return Decimal(WORDS.get(shown.lower(), shown.replace(",", "")))


def equal(shown, found):
    """Equal at the precision the paper prints (half a unit of the last digit)."""
    want = value(shown)
    return abs(want - Decimal(str(found))) <= Decimal(1).scaleb(want.as_tuple().exponent) / 2


def number_end(text, start):
    """Where the whole number that begins at start ends. The comma of 1,000 belongs to it, that of 0.5,120 not."""
    end = start
    while text[end:end + 1].isdecimal():
        end += 1
    if start > 0 and text[start - 1] == ".":  # digits after a decimal point have no groups
        return end
    while text[end:end + 1] == "," and len(text[end + 1:end + 4]) == 3 and text[end + 1:end + 4].isdecimal():
        end += 4
    return end


def simplify(text):
    """The text with 0 for every whole number and one blank for every run of blanks and line ends, to compare two texts
    without regard to these. Also a list with the place in the text that each character came from."""
    plain, origin, place = [], [], 0
    while place < len(text):
        origin.append(place)
        if text[place].isdecimal():
            plain.append("0")
            place = number_end(text, place)
        elif text[place].isspace():
            plain.append(" ")
            while text[place:place + 1].isspace():
                place += 1
        else:
            plain.append(text[place])
            place += 1
    return "".join(plain), origin + [len(text)]


def shown_number_ends(plain, start):
    """Where a number that begins at start in a simplified text may end, longest first: both +0.0 and +0 are numbers."""
    digits = start + 1 if plain[start:start + 1] in ("+", "-") else start
    if plain[digits:digits + 1] != "0" or (start > 0 and plain[start - 1] == "0"):  # never the rest of a longer number
        return []
    return [digits + 3, digits + 1] if plain[digits + 1:digits + 3] == ".0" else [digits + 1]


def shown_word_ends(plain, start):
    """Where a number written as a word may end, the longest first: in "seven-day" after "seven-day", "seven-da", ..."""
    end = start
    while plain[end:end + 1] and plain[end] in LETTERS:
        end += 1
    return range(end, start, -1)


def in_paper(paper, simple, row):
    """(line, number) printed at the row's anchor, nearest to the recorded line. Other digits there may be anything.
    simple is simplify(paper)."""
    plain, origin = simple
    before, rest = row["anchor"].split("«")
    shown, after = rest.split("»")
    before, after = simplify(before)[0], simplify(after)[0]
    ends = shown_number_ends if shown[-1].isdigit() else shown_word_ends
    hits, free = [], 0
    for place in positions(plain, before):
        start = place + len(before)
        end = next((e for e in ends(plain, start) if plain.startswith(after, e)), None)
        if place >= free and end is not None:
            printed = paper[origin[start]:origin[end]]
            hits.append((paper.count("\n", 0, origin[start]) + 1, printed))
            free = end + len(after)  # the next hit begins after this one
    return min(hits, key=lambda h: abs(h[0] - int(row["line"])), default=None)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--paper", type=Path, default=LAB / "paper/mgchart-manuscript.md")
    ap.add_argument("--table", type=Path, default=LAB / "research-review-audit/rp289-number-lineage.tsv")
    ap.add_argument("--root", type=Path, default=Path("C:/GIT"))
    args = ap.parse_args()
    paper, sources, bad, missing, counts = args.paper.read_text(encoding="utf-8"), {}, 0, 0, {}
    simple = simplify(paper)
    for row in table(args.table.read_bytes()):
        problem, found, hit = "", None, in_paper(paper, simple, row)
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
