"""Proposed old/new pairs of group R89. Run: python -I -X utf8 pairs.py <repo root> <scratch folder>
Checks each old text (once per file, one line), applies all to scratch copies, prints the section for the page."""
import pathlib, sys

M, T, X = "manuscript.md", "technical-report.md", "experiments.md"
PAIRS = [
 ("E02", M,
  "it still passed in 23 of 23 songs after the notes of two sections had been exchanged.",
  "it still passed in 23 of 23 songs after the notes of two sections had been exchanged. Removing the section blocks also changed something they are not meant to control: the note density became more even (0.116, registered margin 0.05). "
  "Removing the themes changed four such measures beyond the margin (density balance, instrument coverage, polyphony, rhythm diversity). The registration lists side effects beyond the margin as a contrary result that puts the role of the element in question. "
  "So E02 does not show that the section blocks act on form alone."),
 ("E02", T,
  "against the margin of 0.05, a flat plan changed 4 of 26 other measures and a plan without themes 8 of 25 (named in `secondary.offtarget_effects`);",
  "against the margin of 0.05, 4 of 26 other measures could not be shown unchanged in a flat plan and 8 of 25 in a plan without themes (named in `secondary.offtarget_effects`). With the whole 90% interval beyond the margin (full plan minus shortened plan): "
  "without sections `rhythm.density_consistency` -0.116; without themes `arrangement.density_balance` 0.287, `arrangement.instrumentation_coverage` 0.250, `rhythm.diversity` 0.099 and `arrangement.polyphony` 0.080. "
  "The registration lists side effects beyond the margin as contrary: the role of the element is in question. Without themes, form adherence fell in 7 of 24 briefs and rose in 1 (raw p 0.023, one-sided), although the theme measure itself moved as expected in only 3 of 24 "
  "(check for `REGISTER`: 20 of 24; every flat plan declares one section). Only one of three repetition measures told a looped section from the planned form (separation 0.68; the others 0.57 and 0.50);"),
 ("E02", X,
  "It reads only the number of notes per channel and bar, not pitch or rhythm (2026-12-23). Strata",
  "It reads only the number of notes per channel and bar, not pitch or rhythm (2026-12-23). Its registration lists side effects beyond the margin of 0.05 as contrary: one measure lies beyond it without sections and four without themes, so the role of the removed element is in question (2026-12-23). Strata"),
 ("E02", M,
  "(k) E47 meets its criterion, but it also keeps",
  "(k) E02 meets its criterion, but removing the section blocks also changed the evenness of the note density beyond the registered margin, which its registration lists under \"contrary\". So the role of the section blocks is in question: E02 backs only that full plans score above flat ones on form. E47 meets its criterion, but it also keeps"),
 ("E50 and E39", M,
  "E50 0.667 (72, labelled mixed);",
  "E50 0.667 (72, labelled mixed: in 24 of the variants that keep the codes without a difference, the estimate is exactly 0, and none of the 72 variants has a two-sided p below 0.05; the registered one-sided t test is not among them);"),
 ("E50 and E39", T,
  "same-sign share: E02 1.0, E47 1.0, E50 0.667;",
  "same-sign share: E02 1.0, E47 1.0, E50 0.667 (mixed: in 24 of the 36 variants that keep zero differences the estimate is exactly 0; no variant is negative); variants with a two-sided p below 0.05: E02 216 of 216, E47 72 of 72, E50 0 of 72 (the registered one-sided t test is not among them);"),
 ("E50", M,
  "that no error remains, not that the rest of the plan stayed unchanged.",
  "that no error remains, not that the rest of the plan stayed unchanged. A count in the recorded calls (2026-12-23) shows that this does not affect the comparison: the hint changed the reply in 61 items, each time to exactly the text with the proposed fix, and in the other 1,247 items both arms returned the same text."),
 ("E50", T,
  "The measure is \"no error remains\", narrower than the",
  "In the 61 items where the hint changed the reply, the result is exactly the text with the proposed fix, and in the other 1,247 both arms returned the same text, so the hint added no other change (counted on 2026-12-23). The measure is \"no error remains\", narrower than the"),
 ("E47", T,
  "| E47 | C04-R3 | robust (share 1.0) | not available (E26 not run) | O-1, then M-3: holds | none |",
  "| E47 | C04-R3 | robust (share 1.0) | not available (E26 not run) | O-1, then M-3: holds | none in the grade; the registered narrowing is applied (rulings §258) |"),
 ("E47", T,
  "of the 213, 161 were still named with the fault removed,",
  "of the 213, 161 (0.756 [0.694, 0.809]) were still named with the fault removed,"),
 ("E47", X,
  "so C04-R3 is narrowed (2026-12-23). The random baseline",
  "so C04-R3 is narrowed (2026-12-23). Places named per kind of fault, with 95% Wilson intervals: notes off the key 48 of 48 [0.926, 1.0], bass notes outside the chord 47 of 48 [0.891, 0.996], inserted leaps 42 of 45 [0.821, 0.977], flattened velocity 32 of 48 [0.525, 0.783], "
  "density spikes 23 of 48 [0.345, 0.617], register collisions 21 of 46 [0.322, 0.598]. The random baseline"),
 ("E64 and X6", M,
  "Five of five testable pitch metrics passed, but leap recovery and phrase development failed the same test in the earlier study.",
  "Five of five testable pitch metrics passed. RC1 later marked four of these five (all but the chord-tone ratio), and interval entropy and gap fill, as invalid until fixed, because they moved when a plan was first exported to MIDI (E64, Section 6.2); X6 compared MIDI files with each other, where the later control below found no such move. Leap recovery"),
 ("E64 and X6", T,
  "In summary: **5 of 5 testable pitch metrics passed** the known-groups test.",
  "In summary: **5 of 5 testable pitch metrics passed** the known-groups test. RC1 later marked four of them (all but `harmony.chord_tone_ratio`), and `melody.interval_entropy` and `interval.gap_fill`, as invalid until fixed (E64, Section 7.1)."),
 ("E17", M,
  "so the choice under test hardly had an effect",
  "so the choice under test hardly had an effect; a benefit at the section ends stays unmeasured, as the registration says for this outcome"),
 ("E17", T,
  "in 12 of 24 songs no section end had a cadence that could be judged, and these count as 0 in both arms |",
  "in 12 of 24 songs no section end had a cadence that could be judged, and these count as 0 in both arms; a benefit at the section ends stays unmeasured |"),
 ("E07", M,
  "The first export was not compared with the composition itself.",
  "The first export was not compared with the composition itself. The run met no difference at all (0 reported, 0 unreported), so it did not test whether a difference would be listed."),
]

def main(root, scratch):
    base = pathlib.Path(root) / "docs/lab/paper"
    text = {f: (base / f).read_bytes().decode("utf-8") for f in (M, T, X)}
    new = dict(text)
    bad = 0
    for n, (entry, f, old, rep) in enumerate(PAIRS, 1):
        count = text[f].count(old)
        ok = count == 1 and new[f].count(old) == 1 and "\n" not in old + rep
        bad += not ok
        if not ok:
            print(f"PAIR {n} {f}: found {count} times", file=sys.stderr)
        new[f] = new[f].replace(old, rep, 1)
        print(f"**{n}. {entry}, `{f}`**\n\n```text\nOLD: {old}\nNEW: {rep}\n```\n")
    for f in new:
        same = text[f].count("\n") == new[f].count("\n")
        bad += not same
        p = pathlib.Path(scratch) / "docs/lab/paper" / f
        p.parent.mkdir(parents=True, exist_ok=True)
        p.write_bytes(new[f].encode("utf-8"))
        print(f"{f}: lines equal {same}", file=sys.stderr)
    print(f"{len(PAIRS)} pairs, {bad} problems", file=sys.stderr)

main(sys.argv[1], sys.argv[2])
