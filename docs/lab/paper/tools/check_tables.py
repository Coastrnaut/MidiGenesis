"""Do the tables in research's reports keep their shape and their grades apart? (RP-491)

    python -I docs/lab/paper/tools/check_tables.py [FILE ...]      without names: the living papers and their v2 files
    python -I docs/lab/paper/tools/check_tables.py --self-test

A row of a Markdown table must have as many cells as its header; a bar inside a cell is written \\| or it splits the
cell. A row of a .csv or .tsv file must have as many cells as the first line that is not a # note. In the regrade
worksheet a grade counts as reached only when the row names an outcome or says that the experiments do not move it: the
"grade if ..." columns are plans.
Read-only. Exit 0: no problem. Exit 1: a problem was printed.
"""
import csv
import sys
from pathlib import Path

PAPER = Path(__file__).resolve().parents[1]
FROZEN = ("decision-rules.md", "deviation-log.md")  # not edited, so not checked unless named


def cells(line):
    """The cells of one Markdown table row; an escaped bar stays inside its cell."""
    parts = line.strip().replace("\\|", "\0").split("|")
    if parts[0].strip() == "":
        parts = parts[1:]
    if parts and parts[-1].strip() == "":
        parts = parts[:-1]
    return [part.replace("\0", "|").strip() for part in parts]


def markdown_problems(text):
    problems, header, in_code = [], None, False
    for number, line in enumerate(text.splitlines(), 1):
        if line.lstrip().startswith("```"):
            in_code = not in_code
        if in_code or not line.lstrip().startswith("|"):
            header = None
        elif header is None:
            header = len(cells(line))
        elif len(cells(line)) != header:
            problems.append(f"line {number}: {len(cells(line))} cells, the header has {header}")
    return problems


def sheet_problems(text, separator):
    lines = [line for line in text.splitlines(keepends=True) if not line.startswith("#")]
    rows = [row for row in csv.reader(lines, delimiter=separator) if row]
    problems = [f"row {number}: {len(row)} cells, the header has {len(rows[0])}"
                for number, row in enumerate(rows, 1) if len(row) != len(rows[0])]
    if rows and "reason_grade_after" in rows[0]:
        for row in csv.DictReader(lines, delimiter=separator):
            if (row["reason_grade_after"] or row["claim_grade_after"]) and not (
                    row["family_outcomes"] or row["effect"].startswith("unmoved")):
                problems.append(f"{row['reason']}: a reached grade without an outcome")
    return problems


def file_problems(path):
    text = path.read_text(encoding="utf-8-sig")
    if path.suffix == ".md":
        return markdown_problems(text)
    return sheet_problems(text, "\t" if path.suffix == ".tsv" else ",")


def self_test():
    head = "| Item | Source | Field | Producer |\n|---|---|---|---|\n"
    assert markdown_problems(head + "| o | report | reproduced \\| differs \\| wrong_build | R6-243 |\n") == []
    assert markdown_problems(head + "| o | report | reproduced | differs | wrong_build | R6-243 |\n") == [
        "line 3: 6 cells, the header has 4"]
    sheet = "reason,effect,family_entries,family_outcomes,grade_if_support_robust,reason_grade_after,claim_grade_after\n"
    assert sheet_problems(sheet + "C04-R3,moves,E47,,A (claim A),,\n", ",") == []
    assert sheet_problems(sheet + "C02-R2,unmoved by it,,,,A,\n", ",") == []
    assert sheet_problems(sheet + "C04-R3,moves,E47,,A (claim A),A,\n", ",") == ["C04-R3: a reached grade without an outcome"]
    assert sheet_problems("# a note\na\tb\n1\n", "\t") == ["row 2: 1 cells, the header has 2"]
    print("ok")


def main():
    if "--self-test" in sys.argv:
        self_test()
        return
    files = [Path(name) for name in sys.argv[1:]]
    if not files:
        files = [p for folder in (PAPER, PAPER / "v2") for p in sorted(folder.iterdir())
                 if p.suffix in (".md", ".csv", ".tsv") and p.name not in FROZEN]
    found = 0
    for path in files:
        for problem in file_problems(path):
            found += 1
            print(f"{path.name} {problem}")
    print(f"table check: {found} problems in {len(files)} files")
    sys.exit(1 if found else 0)


if __name__ == "__main__":
    main()
