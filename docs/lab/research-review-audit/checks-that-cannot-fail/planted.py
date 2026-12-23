"""Two planted statements that test the method. Run from the repository root: python -I planted.py"""
import json

SET = "tests/r6/critique/validation_set/"
songs = {s["song"]: s for s in json.load(open(SET + "facts.json", encoding="utf-8"))["songs"]}
rows = [json.loads(line) for line in open(SET + "statements.jsonl", encoding="utf-8")]


def source(row):
    return next((f for f in songs[row["song"]]["facts"] if f["id"] == row["source_fact"]), {})


# 1. Planted TRUE: "no wrong-bar sentence of the E48 set names the right section".
wrong_bar = [r for r in rows if r["class"] == "wrong_bar"]
same_section = [r for r in wrong_bar if r["stated_section"] == source(r).get("section")]
print(f"wrong-bar sentences {len(wrong_bar)}, naming the right section {len(same_section)}")
print("statement 1 is", "true" if not same_section else "false")

# 2. Planted FALSE: "the E48 set holds no sentence with a wrong number".
wrong_number = [r for r in rows if r["stated"] and "value" in source(r)
                and abs(r["stated"]["number"] - source(r)["value"]) > r["stated"]["precision"] * 1.01]
print(f"sentences with a number that is not the recorded value: {len(wrong_number)}")
print("statement 2 is", "true" if not wrong_number else "false")
