#!/usr/bin/env python3
"""MG-513 independent tempo/meter oracle. Recomputes every expected value of the reference fixture with exact fractions
(segment sums over the stepwise tempo map and bar-segment walking over the meter map) without using any MidiGenesis
code, and fails on any mismatch. --self-test also proves that a mutated expectation is detected.

Usage: python -I tempo_map_oracle.py FIXTURE [--self-test]
Exit 0 and "tempo_map_oracle: OK cases=N probes=M inverse=K" when every value matches; 1 with one line per mismatch.
"""
import copy
import json
import sys
from fractions import Fraction


def micros(case, tick):
    ppq = case["ppq"]
    tempos = sorted((t["tick"], t["micros"]) for t in case["tempos"])
    total = Fraction(0)
    for i, (start, m) in enumerate(tempos):
        if start >= tick:
            break
        end = tempos[i + 1][0] if i + 1 < len(tempos) else tick
        total += Fraction((min(end, tick) - start) * m, ppq)
    return total


def tick_of(case, us):
    """Largest tick whose exact time is <= us (floor), by segment inversion."""
    ppq = case["ppq"]
    tempos = sorted((t["tick"], t["micros"]) for t in case["tempos"])
    us = Fraction(us)
    if us <= 0:
        return 0
    acc = Fraction(0)
    for i, (start, m) in enumerate(tempos):
        seg_end = tempos[i + 1][0] if i + 1 < len(tempos) else None
        seg_us = None if seg_end is None else Fraction((seg_end - start) * m, ppq)
        if seg_us is None or acc + seg_us > us:
            return start + int((us - acc) * ppq // m)
        acc += seg_us
    raise AssertionError("unreachable")


def position(case, tick):
    ppq = case["ppq"]
    meters = sorted((m["bar"], m["num"], m["den"]) for m in case["meters"])
    start_tick = 0
    for i, (bar, num, den) in enumerate(meters):
        beat = ppq * 4 // den
        bar_len = beat * num
        next_bar = meters[i + 1][0] if i + 1 < len(meters) else None
        seg = None if next_bar is None else (next_bar - bar) * bar_len
        if seg is None or tick < start_tick + seg:
            off = tick - start_tick
            b, rest = divmod(off, bar_len)
            return f"{bar + b + 1}.{rest // beat + 1}.{rest % beat}"
        start_tick += seg
    raise AssertionError("unreachable")


def check(data):
    errs, probes, inverse = [], 0, 0
    if data.get("schema") != "midigenesis.tempo_fixture" or data.get("version") != 1:
        errs.append("fixture: unexpected schema/version")
    for case in data["cases"]:
        for p in case["probes"]:
            probes += 1
            us = micros(case, p["tick"])
            if (us.numerator, us.denominator) != (p["us_num"], p["us_den"]):
                errs.append(f"{case['name']} tick {p['tick']}: us {us} != {p['us_num']}/{p['us_den']}")
            pos = position(case, p["tick"])
            if pos != p["pos"]:
                errs.append(f"{case['name']} tick {p['tick']}: pos {pos} != {p['pos']}")
            if tick_of(case, us) != p["tick"]:
                errs.append(f"{case['name']} tick {p['tick']}: exact round trip gives {tick_of(case, us)}")
        for q in case["inverse"]:
            inverse += 1
            t = tick_of(case, q["us"])
            if t != q["tick"]:
                errs.append(f"{case['name']} us {q['us']}: tick {t} != {q['tick']}")
    return errs, probes, inverse


def main(argv):
    data = json.loads(open(argv[1], encoding="utf-8").read())
    errs, probes, inverse = check(data)
    if "--self-test" in argv:
        bad = copy.deepcopy(data)
        bad["cases"][0]["probes"][-1]["us_num"] += 1
        bad["cases"][-1]["inverse"][0]["tick"] += 1
        bad_errs, _, _ = check(bad)
        if len(bad_errs) != 2:
            errs.append(f"self-test: expected 2 mismatches from the mutated fixture, got {len(bad_errs)}")
    for e in errs:
        print("ERROR", e)
    if errs:
        return 1
    print(f"tempo_map_oracle: OK cases={len(data['cases'])} probes={probes} inverse={inverse}")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
