"""A small model of the product's critique checker for statements that name bars (RP-314). It runs no product code.

It copies three steps of src/orchestration (same lines on main and on the recorded build 3190b5597):
  facts   critique_check_guard.cpp:122-134   a finding becomes a fact with a section name; its bars are dropped
  order   critique_check_guard.cpp:31-38     facts of the metric in the section that holds the stated bars go first
  match   critique_check_match.cpp:69-96     the first fact of the metric is compared: place, then number
The findings below are made up. Every sentence of the "own" list repeats one finding, as E48 did, so each is true.

Run:  python -I docs/lab/research-review-audit/rp314-critique-support/checker_model.py
"""
SECTIONS = {"A": (1, 8), "B": (9, 16)}


def facts_from(findings):
    facts = []
    for metric, first, last, value in findings:
        section = next(name for name, (start, end) in SECTIONS.items() if start <= first <= end)
        facts.append((metric, section, value))
    return facts


def check(statement, facts):
    metric, first, last, value = statement

    def holds(section):
        return SECTIONS[section][0] <= first and last <= SECTIONS[section][1]

    same = [f for f in facts if f[0] == metric]
    if not same:
        return "unsupported"
    _, section, measured = ([f for f in same if holds(f[1])] or same)[0]
    if not holds(section):
        return "contradicted: place"
    if abs(value - measured) > 0.0005 + 1e-9:
        return "contradicted: number"
    return "supported"


def show(title, findings, statements):
    print(title)
    for s in statements:
        print(f"  {s[0]} is {s[3]:.3f} in bars {s[1]}-{s[2]}: {check(s, facts_from(findings))}")


one_each = [("harmony", 2, 2, 0.300), ("harmony", 12, 12, 0.600)]
two_in_a = [("harmony", 2, 2, 0.300), ("harmony", 7, 7, 0.500)]
track = [("harmony", 1, 16, 0.400)]

show("Control: one finding per section, own sentences (all true)", one_each, one_each)
show("Two findings of one metric in section A, own sentences (all true)", two_in_a, two_in_a)
show("A finding about a whole track, own sentence (true)", track, track)
show("A false sentence: bar 7 measures 0.500, not 0.300", two_in_a, [("harmony", 7, 7, 0.300)])
