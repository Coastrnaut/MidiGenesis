"""Format check for docs/lab/round6/inventory.md (RP-158 contract). Run with python -I."""
import re
import sys

TYPES = ("software-missing", "experiment-missing", "both", "none", "literature-only")
PILLAR = {
    "P1": ["C01", "C02", "C03", "C17"], "P2": ["C15", "C16", "C18"], "P3": ["C04", "C05", "C06"],
    "P4": ["C07", "C08", "C09", "C20"], "P5": ["C10", "C11", "C12", "C13", "C14", "C19"],
}
HEADER = "| Reason | (a) Paper says | (b) Code does (file:line) | (c) Gap | (d) Unmeasured / untested (source) | (e) Type | (f) Round 5 |"


def main(path):
    text = open(path, encoding="utf-8").read()
    errors = []
    sections = re.split(r"^### (C\d\d) ", text, flags=re.M)
    claims = {}
    for i in range(1, len(sections), 2):
        cid, body = sections[i], sections[i + 1]
        body = body.split("\n## ")[0]
        if HEADER not in body:
            errors.append(f"{cid}: table header missing or different")
        rows = [ln for ln in body.splitlines() if re.match(r"^\| R[1-4] \|", ln)]
        claims[cid] = rows
    empty = 0
    recount = {p: dict.fromkeys(TYPES, 0) for p in PILLAR}
    for p, cids in PILLAR.items():
        for cid in cids:
            rows = claims.get(cid)
            if rows is None:
                errors.append(f"{cid}: section missing")
                continue
            if [r.split("|")[1].strip() for r in rows] != ["R1", "R2", "R3", "R4"]:
                errors.append(f"{cid}: rows are not exactly R1..R4")
            for r in rows:
                cells = [c.strip() for c in re.split(r"(?<!\\)\|", r.strip().strip("|"))]
                if len(cells) != 7:
                    errors.append(f"{cid} {cells[0]}: {len(cells)} cells")
                    continue
                empty += sum(1 for c in cells if not c)
                t = next((t for t in TYPES if cells[5].startswith(t)), None)
                if t is None:
                    errors.append(f"{cid} {cells[0]}: bad type '{cells[5][:30]}'")
                else:
                    recount[p][t] += 1
    rollup_ok = True
    m = re.search(r"^## Roll-up\n(.*?)(?=^## )", text, flags=re.M | re.S)
    if not m:
        errors.append("Roll-up section missing")
        rollup_ok = False
    else:
        for p in PILLAR:
            rm = re.search(rf"^\| {p} \|([^\n]*)", m.group(1), flags=re.M)
            if not rm:
                errors.append(f"Roll-up row {p} missing")
                rollup_ok = False
                continue
            nums = [int(x) for x in re.findall(r"\d+", rm.group(1))[:5]]
            want = [recount[p][t] for t in TYPES]
            if nums != want:
                errors.append(f"Roll-up {p}: {nums} != recount {want}")
                rollup_ok = False
    for sec in ("## Cross-cutting gaps", "## Candidate Round 6 work", "## Citation spot-check"):
        if sec not in text:
            errors.append(f"section missing: {sec}")
    nrows = sum(len(v) for v in claims.values())
    print(f"claims={len(claims)} rows={nrows} empty_cells={empty} rollup_match={rollup_ok}")
    for p in PILLAR:
        print(p, recount[p])
    for e in errors:
        print("ERROR", e)
    return 1 if errors or empty else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1]))
