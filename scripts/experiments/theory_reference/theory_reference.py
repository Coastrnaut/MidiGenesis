"""Reference theory checkers (MG-728, R6-178); reference version 2 (MG-875) adds definitions version 2; reference
version 3 (MG-887) applies amendment A2 of the version 2 definitions (TD 9 step 4 with the step-3 r).

A clean-room implementation of the nine rules and the key procedure of the frozen definitions
docs/lab/engineering/rounds/round6/contracts/theory-definitions.md (sections 2-15). It was written only from that
document and the fixture contract; the protocol (contracts/theory-reference-protocol.md) lists what was read and what
was not. Section numbers in the comments point into the definitions. Standard library only; run with `python -I`.
Version 2 (theory-definitions-v2.md, a delta on version 1) was added by MG-875 from that file alone; "V5" etc. in the
comments point into it. Version 1 stays the default and its output is unchanged byte for byte.

    python -I theory_reference.py check NOTES.json [--profile kk|temperley|as] [--definitions 1|2] [--performed]

prints one mg.theory.reference_result/1 object. Exit codes (R6-061 table): 0 ok, 1 internal error, 2 usage, 3 io,
5 validation (the field is named on stderr).
"""
import argparse
import json
import math
import sys

DEFINITIONS_SHA256 = "c89e75d8ad9bfc4b3fac3832c6d2a9055f0bce514c21495b20d8357051a6a9a8"
DEFINITIONS_V2_SHA256 = "202eeebd3eed9754cdf9ac4f4ea516669e3fd41d6cd655d8864bad4d50ab4760"
BAR, BEAT = 1920, 480
TIE_TOLERANCE = 1e-9

# Section 2, chord map: the roman vocabulary per mode and the dominant-function chords.
VOCABULARY = {
    "major": {"I", "ii", "iii", "IV", "V", "vi", "viio", "V7", "ii7", "viio7", "viih7"},
    "minor": {"i", "iio", "III", "iv", "V", "VI", "viio", "V7", "iih7", "viio7"},
}
DOMINANT = {"V", "V7", "viio", "viio7", "viih7"}
TONIC = {"I", "i"}

# Section 12.1, profiles (index 0 is the tonic).
PROFILES = {
    "kk": {"major": [6.35, 2.23, 3.48, 2.33, 4.38, 4.09, 2.52, 5.19, 2.39, 3.66, 2.29, 2.88],
           "minor": [6.33, 2.68, 3.52, 5.38, 2.60, 3.53, 2.54, 4.75, 3.98, 2.69, 3.34, 3.17]},
    "temperley": {"major": [5.0, 2.0, 3.5, 2.0, 4.5, 4.0, 2.0, 4.5, 2.0, 3.5, 1.5, 4.0],
                  "minor": [5.0, 2.0, 3.5, 4.5, 2.0, 4.0, 2.0, 4.5, 3.5, 2.0, 1.5, 4.0]},
    "as": {"major": [0.238, 0.006, 0.111, 0.006, 0.137, 0.094, 0.016, 0.214, 0.009, 0.080, 0.008, 0.081],
           "minor": [0.220, 0.006, 0.104, 0.123, 0.019, 0.103, 0.012, 0.214, 0.062, 0.022, 0.061, 0.052]},
}
MATCH = {"kk": "pearson", "temperley": "pearson", "as": "euclidean"}
PROFILE_STATUS = {"kk": "agreed_implementations", "temperley": "agreed_implementations", "as": "unverified"}


class InputError(Exception):
    """A note list that is not mg.theory.notes/1; the message names the field."""


# ---------------------------------------------------------------------------------------------------------------------
# Passage model

class Voice:
    def __init__(self, index, name, low, high, notes, base=None):
        self.index, self.name, self.low, self.high = index, name, low, high
        self.notes = notes  # sorted list of (onset, duration, pitch)
        self.pos = index  # place in role order (differs from index only after sep/1)
        self.base = base  # the source track's name when this is a sep/1 line (V7), else None

    def note_at(self, t):
        """The note sounding at t, or None when the voice rests (section 2, Notes)."""
        for note in self.notes:
            if note[0] <= t < note[0] + note[1]:
                return note
            if note[0] > t:
                break
        return None

    def pitch_at(self, t):
        note = self.note_at(t)
        return None if note is None else note[2]

    def rests_in(self, start, end):
        """True when the voice rests at any time in [start, end)."""
        t = start
        while t < end:
            note = self.note_at(t)
            if note is None:
                return True
            t = note[0] + note[1]
        return False

    def last_onset_in(self, start, end):
        """The last note with onset in [start, end), or None."""
        found = None
        for note in self.notes:
            if start <= note[0] < end:
                found = note
        return found


class Span:
    def __init__(self, tick, dur, roman, root, pcs, seventh, known):
        self.tick, self.dur, self.roman, self.root = tick, dur, roman, root
        self.pcs, self.seventh, self.known = pcs, seventh, known

    @property
    def end(self):
        return self.tick + self.dur


def need(obj, key, kind, where):
    """obj[key] with the given type (bool is never an int here), else an InputError naming the field."""
    if not isinstance(obj, dict) or key not in obj:
        raise InputError(f"{where}.{key}: missing")
    value = obj[key]
    if not isinstance(value, kind) or isinstance(value, bool):
        raise InputError(f"{where}.{key}: wrong type")
    return value


def refuse(condition, message):
    if condition:
        raise InputError(message)


def load_passage(data, version=1, performed=False):
    """Validate an mg.theory.notes/1 object (scope of definitions section 2) and build voices, chords and key.
    Version 2 accepts overlapping notes in one voice and separates them (sep/1, V7); `performed` applies pre/1 (V13)."""
    refuse(not isinstance(data, dict), "notes: not an object")
    refuse(need(data, "schema", str, "notes") != "mg.theory.notes/1", "notes.schema: not mg.theory.notes/1")
    refuse(need(data, "ppq", int, "notes") != 480, "notes.ppq: must be 480")
    refuse(need(data, "meter", list, "notes") != [4, 4], "notes.meter: must be [4, 4]")
    voices, names = [], set()
    raw_voices = need(data, "voices", list, "notes")
    refuse(not raw_voices, "notes.voices: at least one voice")
    for i, v in enumerate(raw_voices):
        where = f"notes.voices[{i}]"
        name = need(v, "name", str, where)
        refuse(name in names, f"{where}.name: duplicate voice name")
        names.add(name)
        bounds = need(v, "range", list, where)
        refuse(len(bounds) != 2 or not all(isinstance(b, int) and not isinstance(b, bool) for b in bounds)
               or bounds[0] > bounds[1], f"{where}.range: must be [low, high] with low <= high")
        notes, last_end = [], None
        for k, n in enumerate(need(v, "notes", list, where)):
            nwhere = f"{where}.notes[{k}]"
            tick, dur, pitch = need(n, "tick", int, nwhere), need(n, "dur", int, nwhere), need(n, "pitch", int, nwhere)
            refuse(tick < 0, f"{nwhere}.tick: negative")
            refuse(dur <= 0, f"{nwhere}.dur: must be positive")
            refuse(not 0 <= pitch <= 127, f"{nwhere}.pitch: outside 0..127")
            if version == 1:
                refuse(last_end is not None and tick < last_end, f"{nwhere}.tick: notes unsorted or overlapping")
            else:
                refuse(notes and tick < notes[-1][0], f"{nwhere}.tick: notes unsorted")
            last_end = tick + dur
            notes.append((tick, dur, pitch))
        voices.append(Voice(i, name, bounds[0], bounds[1], notes))
    off_grid = []
    if performed:
        for v in voices:
            v.notes, bad = pre1(v.notes)
            off_grid += [{"tick": t, "voices": [v.name], "reason": "off_grid"} for t in bad]
    if version == 2:
        voices = [line for v in voices for line in separate(v)]
        for pos, v in enumerate(voices):
            v.pos = pos
    refuse("key" not in data, "notes.key: missing")
    key = data["key"]
    if key is not None:
        mode = need(key, "mode", str, "notes.key")
        refuse(mode not in VOCABULARY, "notes.key.mode: must be major or minor")
        key = (need(key, "tonic_pc", int, "notes.key") % 12, mode)
    chords, last_end = need(data, "chords", list, "notes"), None
    for k, c in enumerate(chords):
        where = f"notes.chords[{k}]"
        tick, dur = need(c, "tick", int, where), need(c, "dur", int, where)
        need(c, "roman", str, where)
        need(c, "pcs", list, where)
        for field in ("root_pc", "seventh_pc"):
            refuse(field not in c, f"{where}.{field}: missing")
        refuse(tick < 0 or dur <= 0, f"{where}: tick negative or dur not positive")
        refuse(last_end is not None and tick < last_end, f"{where}.tick: chord spans unsorted or overlapping")
        last_end = tick + dur
    phrase_ends = need(data, "phrase_ends", list, "notes")
    onsets = {c["tick"] for c in chords}
    for k, t in enumerate(phrase_ends):
        refuse(not isinstance(t, int) or isinstance(t, bool), f"notes.phrase_ends[{k}]: not an integer tick")
        refuse(chords and t not in onsets, f"notes.phrase_ends[{k}]: not the onset of a chord span")
    return {"id": data.get("passage_id"), "voices": voices, "chords": chords, "phrase_ends": phrase_ends, "key": key,
            "off_grid": off_grid}


def snap(t):
    """pre/1 (V13): move t to the nearest PPQ/4 (120) or PPQ/6 (80) grid point within PPQ/16 (30); 120 wins a tie."""
    best = None
    for step in (120, 80):
        point = round(t / step) * step
        if abs(point - t) <= 30 and (best is None or abs(point - t) < abs(best - t)):
            best = point
    return t if best is None else best


def on_grid(t):
    return t % 120 == 0 or t % 80 == 0


def pre1(notes):
    """pre/1 (V13): snap onsets and ends, then bridge a rest shorter than PPQ/4 inside the line by extending the
    earlier note (RD-V2-7). Returns (notes, onsets still off the grid)."""
    out = []
    for onset, dur, pitch in notes:
        start, end = snap(onset), snap(onset + dur)
        out.append([start, max(end, start + (120 if start % 120 == 0 else 80)), pitch])
    for a, b in zip(out, out[1:]):
        if (a[1] < b[0] and b[0] - a[1] < 120) or 0 < a[1] - b[0] <= 30:  # short rest, or an overlap made by snapping
            a[1] = b[0]
    bad = sorted({s for s, e, _ in out if not on_grid(s) or not on_grid(e)})
    return [(s, e - s, p) for s, e, p in out], bad


def separate(voice):
    """sep/1 (V7, RD-V2-6): a track with overlapping notes becomes lines; a note's line is its pitch rank (highest
    first) among the track's notes sounding at its onset; within a line a note ends where the next one begins."""
    notes = voice.notes
    if all(a[0] + a[1] <= b[0] for a, b in zip(notes, notes[1:])):
        return [voice]
    lines = {}
    for n in notes:
        sounding = sorted((m for m in notes if m[0] <= n[0] < m[0] + m[1]), key=lambda m: -m[2])
        lines.setdefault(sounding.index(n) + 1, []).append(n)
    out = []
    for k in sorted(lines):
        line = sorted(lines[k])
        line = [(a[0], min(a[1], b[0] - a[0]), a[2]) for a, b in zip(line, line[1:])] + line[-1:]
        out.append(Voice(voice.index, f"{voice.name}.{k}", voice.low, voice.high, line, base=voice.name))
    return out


def chord_spans(chords, mode):
    """Section 2, chord map: merge equal neighbours, mark romans outside the vocabulary and gaps as unknown."""
    vocabulary = VOCABULARY.get(mode, set())
    merged = []
    for c in sorted(chords, key=lambda c: c["tick"]):
        pcs = frozenset(c["pcs"])
        last = merged[-1] if merged else None
        if last and last.roman == c["roman"] and last.pcs == pcs and last.end == c["tick"]:
            last.dur += c["dur"]
            continue
        if last and last.end < c["tick"]:
            merged.append(Span(last.end, c["tick"] - last.end, None, None, frozenset(), None, False))
        merged.append(Span(c["tick"], c["dur"], c["roman"], c["root_pc"], pcs, c["seventh_pc"],
                           c["roman"] in vocabulary))
    return merged


# ---------------------------------------------------------------------------------------------------------------------
# Findings

def finding(rule, subtype, voices, tick, severity, evidence):
    return {"schema": "mg.theory.finding/1", "rule_id": rule, "subtype": subtype,
            "definitions_sha256": DEFINITIONS_SHA256, "tracks": [v.index for v in voices],
            "voices": [v.name for v in voices], "bar": tick // BAR + 1, "beat": (tick % BAR) / BEAT + 1,
            "tick": tick, "severity": severity, "evidence": evidence, "label_source": "checker"}


def pair_onsets(upper, lower):
    """E(i, j): onsets of either voice at which both voices sound (section 2)."""
    onsets = sorted({n[0] for n in upper.notes} | {n[0] for n in lower.notes})
    return [t for t in onsets if upper.pitch_at(t) is not None and lower.pitch_at(t) is not None]


def transitions(upper, lower):
    """Pair transitions t1 -> t2 with no rest of either voice in [t1, t2) (decision D5)."""
    elements = pair_onsets(upper, lower)
    for t1, t2 in zip(elements, elements[1:]):
        if not upper.rests_in(t1, t2) and not lower.rests_in(t1, t2):
            yield t1, t2


def motion(du, dl, c1, c2):
    if du == 0 and dl == 0:
        return "static"
    if du == 0 or dl == 0:
        return "oblique"
    if (du > 0) != (dl > 0):
        return "contrary"
    return "parallel" if c1 == c2 else "similar"


def transition_facts(upper, lower, t1, t2):
    p1 = (upper.pitch_at(t1), lower.pitch_at(t1))
    p2 = (upper.pitch_at(t2), lower.pitch_at(t2))
    h1, h2 = abs(p1[0] - p1[1]), abs(p2[0] - p2[1])
    du, dl = p2[0] - p1[0], p2[1] - p1[1]
    return p1, p2, h1, h2, du, dl, motion(du, dl, h1 % 12, h2 % 12)


def check_parallels(voices):
    """Sections 3 and 4: parallel fifths and parallel octaves/unisons, every pair, octave shifts excepted."""
    out = []
    for i, upper in enumerate(voices):
        for lower in voices[i + 1:]:
            for t1, t2 in transitions(upper, lower):
                p1, p2, h1, h2, du, dl, kind = transition_facts(upper, lower, t1, t2)
                if kind != "parallel" or (du % 12 == 0 and dl % 12 == 0):
                    continue
                rule = {7: "vl.parallel_fifths", 0: "vl.parallel_octaves_unisons"}.get(h1 % 12)
                if rule:
                    out.append(finding(rule, None, [upper, lower], t2, "warning", {
                        "from": {"tick": t1, "pitches": list(p1)}, "to": {"tick": t2, "pitches": list(p2)},
                        "intervals_semitones": [h1, h2], "motion": "parallel"}))
    return out


def check_hidden_outer(voices):
    """Section 5: similar motion of the outer pair into class 0 or 7 from another class, neither voice stepping (D2)."""
    out = []
    if len(voices) < 2:
        return out
    upper, lower = voices[0], voices[-1]
    for t1, t2 in transitions(upper, lower):
        p1, p2, h1, h2, du, dl, kind = transition_facts(upper, lower, t1, t2)
        c1, c2 = h1 % 12, h2 % 12
        if kind != "similar" or c2 not in (0, 7) or c1 == c2 or abs(du) <= 2 or abs(dl) <= 2:
            continue
        subtype, severity = ("octave", "warning") if c2 == 0 else ("fifth", "info")
        out.append(finding("vl.hidden_outer", subtype, [upper, lower], t2, severity, {
            "from": {"tick": t1, "pitches": list(p1)}, "to": {"tick": t2, "pitches": list(p2)},
            "intervals_semitones": [h1, h2], "motion": "similar", "motions": [du, dl]}))
    return out


def runs(upper, lower, test):
    """Maximal runs of consecutive elements of E(i, j) whose signed interval passes test (sections 6 and 7)."""
    current = []
    for t in pair_onsets(upper, lower) + [None]:
        if t is not None and test(upper.pitch_at(t) - lower.pitch_at(t)):
            current.append(t)
            continue
        if current:
            yield current
        current = []


def run_evidence(upper, lower, run):
    return {"run": [run[0], run[-1]],
            "pitches_first": [upper.pitch_at(run[0]), lower.pitch_at(run[0])],
            "pitches_last": [upper.pitch_at(run[-1]), lower.pitch_at(run[-1])]}


def persistence(upper, lower, start):
    """V6 (RD-V2-5): ticks from start to the first later onset or note end at which the pair is not inverted or
    either voice is silent."""
    times = sorted({x for v in (upper, lower) for on, dur, _ in v.notes for x in (on, on + dur) if x > start})
    for x in times:
        pu, pl = upper.pitch_at(x), lower.pitch_at(x)
        if pu is None or pl is None or pu >= pl:
            return x - start
    return 0


def check_crossing(voices, version=1):
    """Section 6: adjacent pairs inverted (h < 0) for at least 2 consecutive pair onsets (D1); version 2 (V6) also
    when the inversion lasts at least one beat."""
    out = []
    for upper, lower in zip(voices, voices[1:]):
        for run in runs(upper, lower, lambda h: h < 0):
            lasting = persistence(upper, lower, run[0]) if version == 2 else 0
            if len(run) >= 2 or lasting >= BEAT:
                evidence = run_evidence(upper, lower, run)
                if version == 2:
                    evidence["persistence_ticks"] = lasting
                out.append(finding("vl.voice_crossing", None, [upper, lower], run[0], "warning", evidence))
    return out


def check_dim_to_perfect_fifth(voices):
    """V11: every pair, a transition in similar motion from interval class 6 to class 7; location t2."""
    out = []
    for i, upper in enumerate(voices):
        for lower in voices[i + 1:]:
            for t1, t2 in transitions(upper, lower):
                p1, p2, h1, h2, du, dl, kind = transition_facts(upper, lower, t1, t2)
                if kind == "similar" and h1 % 12 == 6 and h2 % 12 == 7:
                    out.append(finding("vl.dim_to_perfect_fifth", None, [upper, lower], t2, "warning", {
                        "from": {"tick": t1, "pitches": list(p1)}, "to": {"tick": t2, "pitches": list(p2)},
                        "intervals_semitones": [h1, h2], "motion": "similar"}))
    return out


def check_spacing(voices):
    """Section 7: adjacent pairs without the lowest voice wider than an octave, one finding per run."""
    out = []
    for upper, lower in zip(voices[:-2], voices[1:-1]):
        for run in runs(upper, lower, lambda h: abs(h) > 12):
            out.append(finding("vl.spacing_upper", None, [upper, lower], run[0], "warning",
                               run_evidence(upper, lower, run)))
    return out


def check_range(voices):
    """Section 8: every note outside its voice's profile (bounds inclusive)."""
    out = []
    for v in voices:
        for onset, _, pitch in v.notes:
            if pitch < v.low or pitch > v.high:
                out.append(finding("vl.range", "below" if pitch < v.low else "above", [v], onset, "warning",
                                   {"pitch": pitch, "low": v.low, "high": v.high}))
    return out


def bass_pc(voices, span):
    pitch = voices[-1].pitch_at(span.tick)
    return None if pitch is None else pitch % 12


def resolution(voice, note, tc):
    """Steps 2-3 of section 9: (line_ended, r) for the note n held or left at the boundary tc."""
    r = None
    for candidate in voice.notes:
        if tc <= candidate[0] <= tc + BEAT and candidate[2] != note[2]:
            r = candidate
            break
    end = r[0] if r else tc + BEAT + 1  # the window [tc, tc + 480] is closed
    return voice.rests_in(tc, end), r


def boundaries(spans):
    return zip(spans, spans[1:])


def tendency_note(voice, ending, tc, pc):
    """V5 and V8 item 2 (RD-V2-1, RD-V2-3): the note sounding at tc - 1 when it has the tendency pitch class, else the
    voice's last note of that class with onset in [ta, tc) (another note follows it before tc); none when the voice
    rests at tc - 1."""
    held = voice.note_at(tc - 1)
    if held is None or held[2] % 12 == pc:
        return held
    left = [n for n in voice.notes if ending.tick <= n[0] < tc and n[2] % 12 == pc]
    return left[-1] if left else None


def resolution_v2(voice, n, tc, targets, spans):
    """V8 item 1 (RD-V2-2): (resolved, resolution pitch or None). Resolved when the line ends (TD 9 step 2) or the
    voice reaches a target pitch by an onset in [tc, tc + 480] through at most one note, a non-chord tone."""
    ended, r = resolution(voice, n, tc)
    if ended:
        return True, None
    between = []
    for m in voice.notes:
        if m[0] <= n[0] or m[2] == n[2]:
            continue
        if m[0] > tc + BEAT or len(between) > 1:
            break
        if m[0] >= tc and m[2] in targets:
            return all(not chord_tone(spans, x) for x in between) and len(between) <= 1, m[2]
        between.append(m)
    return False, r[2] if r else None


def chord_tone(spans, note):
    """RD-V2-4: a note is a chord tone when its pitch class is in the span sounding at its onset."""
    return any(s.tick <= note[0] < s.end and note[2] % 12 in s.pcs for s in spans)


def check_tendency_tones_v2(passage, spans):
    """Sections 9 and 10 with V5 (the note sounding at tc - 1) and V8 (ornamented resolutions)."""
    voices, (tonic, mode) = passage["voices"], passage["key"]
    lt_pc = (tonic - 1) % 12
    third = (tonic + (4 if mode == "major" else 3)) % 12
    out, not_applicable = [], []
    for ending, starting in boundaries(spans):
        tc = starting.tick
        if not ending.known or not starting.known:
            for rule in ("vl.unresolved_leading_tone", "vl.unresolved_seventh"):
                not_applicable.append({"rule_id": rule, "tick": tc, "reason": "unknown_chord"})
            continue
        chords, key = [ending.roman, starting.roman], {"tonic_pc": tonic, "mode": mode}
        s = ending.seventh
        checks = []
        if ending.roman in DOMINANT and starting.roman not in DOMINANT:
            checks.append(("vl.unresolved_leading_tone", lt_pc))
        if s is not None and s not in starting.pcs:
            checks.append(("vl.unresolved_seventh", s))
        for v in voices:
            for rule, pc in checks:
                n = tendency_note(v, ending, tc, pc)
                if n is None:
                    continue
                if rule == "vl.unresolved_leading_tone":
                    targets = {n[2] + 1}
                    if 0 < v.pos < len(voices) - 1 and starting.roman in TONIC:
                        # Amendment A2 (MG-887): V8 item 3 keeps TD 9 step 4, which tests r of TD 9 step 3 (the first
                        # onset in [tc, tc + 480] with another pitch than n), so degree 5 struck there is no finding.
                        _, r3 = resolution(v, n, tc)
                        if r3 is not None and r3[2] == n[2] - 4:
                            continue
                        targets.add(n[2] - 4)
                else:
                    targets = {n[2] - 1, n[2] - 2}
                    if (ending.roman == "V7" and bass_pc(voices, ending) == (tonic + 2) % 12 and
                            starting.roman in TONIC and bass_pc(voices, starting) == third):
                        targets |= {p for p in (n[2] + 1, n[2] + 2) if p % 12 == (tonic + 7) % 12}
                ok, r = resolution_v2(v, n, tc, targets, spans)
                if not ok:
                    out.append(finding(rule, None, [v], n[0], "warning",
                                       {"key": key, "pitch": n[2], "resolution": r, "chords": chords}))
    return out, not_applicable


def check_tendency_tones(passage, spans):
    """Sections 9 and 10: unresolved leading tones and chordal sevenths at changes of function."""
    voices, (tonic, mode) = passage["voices"], passage["key"]
    lt_pc = (tonic - 1) % 12
    third = (tonic + (4 if mode == "major" else 3)) % 12
    out, not_applicable = [], []
    for ending, starting in boundaries(spans):
        tc = starting.tick
        if not ending.known or not starting.known:
            for rule in ("vl.unresolved_leading_tone", "vl.unresolved_seventh"):
                not_applicable.append({"rule_id": rule, "tick": tc, "reason": "unknown_chord"})
            continue
        chords = [ending.roman, starting.roman]
        key = {"tonic_pc": tonic, "mode": mode}
        lt_change = ending.roman in DOMINANT and starting.roman not in DOMINANT
        s = ending.seventh
        seventh_change = s is not None and s not in starting.pcs
        for v in voices:
            n = v.last_onset_in(ending.tick, tc)
            if n is None:
                continue
            inner = 0 < v.index < len(voices) - 1
            if lt_change and n[2] % 12 == lt_pc:
                ended, r = resolution(v, n, tc)
                ok = ended or (r is not None and (r[2] == n[2] + 1 or
                                                  (inner and starting.roman in TONIC and r[2] == n[2] - 4)))
                if not ok:
                    out.append(finding("vl.unresolved_leading_tone", None, [v], n[0], "warning", {
                        "key": key, "pitch": n[2], "resolution": r[2] if r else None, "chords": chords}))
            if seventh_change and n[2] % 12 == s:
                ended, r = resolution(v, n, tc)
                rising = (ending.roman == "V7" and bass_pc(voices, ending) == (tonic + 2) % 12 and
                          starting.roman in TONIC and bass_pc(voices, starting) == third and r is not None and
                          r[2] - n[2] in (1, 2) and r[2] % 12 == (tonic + 7) % 12)
                ok = ended or rising or (r is not None and n[2] - r[2] in (1, 2))
                if not ok:
                    out.append(finding("vl.unresolved_seventh", None, [v], n[0], "warning", {
                        "key": key, "pitch": n[2], "resolution": r[2] if r else None, "chords": chords}))
    return out, not_applicable


def top_pitch(voice, penultimate, final):
    """Section 11, top: last onset of the highest voice in the final span, else its note held from the penultimate."""
    note = voice.last_onset_in(final.tick, final.end)
    if note is not None:
        return note[2]
    held = voice.note_at(final.tick - 1)
    if held is not None and penultimate.tick <= held[0] < penultimate.end:
        return held[2]
    return None


def classify_cadence(pen, fin, pen_bass, fin_bass, top, tonic):
    """The table of section 11: (subtype, iac_reason, none_reason)."""
    pen_chord_tone = pen_bass is not None and pen_bass in pen.pcs
    pen_root, fin_root = pen_bass == pen.root, fin_bass == fin.root
    top_tonic = top is not None and top % 12 == tonic
    if fin.roman in TONIC and pen.roman in ("V", "V7", "viio", "viio7") and pen_chord_tone:
        reasons = []
        if not (pen_root and fin_root):
            reasons.append("inversion")
        if top is None:
            reasons.append("no_top")
        elif not top_tonic:
            reasons.append("soprano_not_tonic")
        if pen.roman in ("viio", "viio7"):
            reasons.append("leading_tone_chord")
        return ("IAC", sorted(reasons), None) if reasons else ("PAC", [], None)
    if pen.roman in ("V", "V7") and fin.roman in ("vi", "VI"):
        return "DC", [], None
    if pen.roman in ("IV", "iv") and fin.roman in TONIC:
        return "PC", [], None
    if fin.roman == "V" and fin_root:
        return "HC", [], None
    if fin.roman == "V7":
        reason = "v7_final"
    elif fin.roman == "V":
        reason = "inverted_v_final"
    elif pen.roman in ("V", "V7") and fin.roman in ("IV", "iv"):
        reason = "v_to_iv"
    else:
        reason = "other"
    return "none", [], reason


def check_cadences(passage, spans):
    """Section 11: one cad.type finding for every phrase end whose two spans are known."""
    voices, (tonic, mode) = passage["voices"], passage["key"]
    out, not_applicable = [], []
    for tf in sorted(passage["phrase_ends"]):
        fin = next((s for s in spans if s.tick == tf), None)
        pen = next((s for s in spans if s.end == tf), None)
        if fin is None or pen is None or not fin.known or not pen.known:
            not_applicable.append({"rule_id": "cad.type", "tick": tf, "reason": "unknown_chord"})
            continue
        pen_bass, fin_bass = bass_pc(voices, pen), bass_pc(voices, fin)
        top = top_pitch(voices[0], pen, fin)
        subtype, iac_reason, none_reason = classify_cadence(pen, fin, pen_bass, fin_bass, top, tonic)
        out.append(finding("cad.type", subtype, [voices[0], voices[-1]], tf, "info", {
            "key": {"tonic_pc": tonic, "mode": mode}, "penultimate": pen.roman, "final": fin.roman,
            "bass": [pen_bass, fin_bass], "top": top, "iac_reason": iac_reason, "none_reason": none_reason}))
    return out, not_applicable


# ---------------------------------------------------------------------------------------------------------------------
# Section 12: key estimate

def pitch_class_vector(voices):
    """Total duration per pitch class in integer ticks (beats = ticks / 480; both matchings are scale-free)."""
    x = [0] * 12
    for v in voices:
        for _, dur, pitch in v.notes:
            x[pitch % 12] += dur
    return x


def pearson(a, b):
    ma, mb = sum(a) / 12, sum(b) / 12
    cov = sum((p - ma) * (q - mb) for p, q in zip(a, b))
    va, vb = sum((p - ma) ** 2 for p in a), sum((q - mb) ** 2 for q in b)
    return cov / math.sqrt(va * vb)


def euclidean(a, b):
    sa, sb = sum(a), sum(b)
    return math.sqrt(sum((p / sa - q / sb) ** 2 for p, q in zip(a, b)))


def key_scores(x, profile):
    """Score of each of the 24 keys, in the order tonic 0..11, major before minor."""
    match = pearson if MATCH[profile] == "pearson" else euclidean
    scores = []
    for tonic in range(12):
        for mode in ("major", "minor"):
            rotated = [PROFILES[profile][mode][(pc - tonic) % 12] for pc in range(12)]
            scores.append(((tonic, mode), match(x, rotated)))
    return scores


def rank(scores, match):
    """D7: keys ordered best first; keys within 1e-9 (absolute) of the best come first, lowest tonic then major.
    Returns (ranking, keys tied for best). The runner-up is the second key of the ranking."""
    sign = 1 if match == "pearson" else -1  # best = largest r or smallest distance
    best = max(sign * s for _, s in scores)
    tied = lambda s: abs(sign * s - best) <= TIE_TOLERANCE
    order = lambda ks: (0 if tied(ks[1]) else 1, 0 if tied(ks[1]) else -sign * ks[1], ks[0][0], ks[0][1] != "major")
    ranking = sorted(scores, key=order)
    return ranking, [k for k, s in ranking if tied(s)]


def estimate_key(voices, profile="kk"):
    """The evidence object of a key.estimate result (sections 12, 12.2, 12.3; decision D7)."""
    evidence = {"profile": profile, "match": MATCH[profile], "input": "duration", "key": None, "reason": None,
                "score": None, "runner_up": None, "margin": None, "tied": False, "tied_keys": [],
                "bass_weight": 1.0, "final_root_boost": None, "profile_status": PROFILE_STATUS[profile]}
    x = pitch_class_vector(voices)
    if sum(x) == 0:
        evidence["reason"] = "empty"
        return evidence
    if max(x) == min(x):
        evidence["reason"] = "flat_distribution"
        return evidence
    scores = key_scores(x, profile)
    ranked, tied = rank(scores, MATCH[profile])
    as_key = lambda k: {"tonic_pc": k[0], "mode": k[1]}
    (top, top_score), (second, second_score) = ranked[0], ranked[1]
    sign = 1 if MATCH[profile] == "pearson" else -1
    evidence.update({"key": as_key(top), "score": round(top_score, 12),
                     "runner_up": {"key": as_key(second), "score": round(second_score, 12)},
                     "margin": round(sign * (top_score - second_score), 12), "tied": len(tied) > 1,
                     "tied_keys": [as_key(k) for k in tied] if len(tied) > 1 else []})
    return evidence


# ---------------------------------------------------------------------------------------------------------------------
# Whole passage

def check(data, profile="kk", version=1, performed=False):
    """Every rule and the key estimate on one note list; returns the mg.theory.reference_result/1 object.
    version 1: theory-definitions.md (reference version 1, unchanged); version 2: theory-definitions-v2.md."""
    passage = load_passage(data, version, performed)
    voices = passage["voices"]
    findings = (check_parallels(voices) + check_hidden_outer(voices) + check_crossing(voices, version) +
                check_spacing(voices) + check_range(voices))
    if version == 2:
        findings += check_dim_to_perfect_fifth(voices)
    not_applicable = []
    if len(voices) < 3:  # section 7 checks no pair in a two-voice passage (reason name of the fixture contract)
        not_applicable.append({"rule_id": "vl.spacing_upper", "tick": None, "reason": "no_upper_pair"})
    tonal_rules = ("vl.unresolved_leading_tone", "vl.unresolved_seventh", "cad.type")
    if not passage["chords"] or passage["key"] is None:
        reason = "no_chord_map" if not passage["chords"] else "no_key"
        not_applicable += [{"rule_id": r, "tick": None, "reason": reason} for r in tonal_rules]
    else:
        spans = chord_spans(passage["chords"], passage["key"][1])
        more, na = (check_tendency_tones_v2 if version == 2 else check_tendency_tones)(passage, spans)
        findings += more
        not_applicable += na
        if not passage["phrase_ends"]:
            not_applicable.append({"rule_id": "cad.type", "tick": None, "reason": "no_phrase_end"})
        else:
            more, na = check_cadences(passage, spans)
            findings += more
            not_applicable += na
    key = finding("key.estimate", None, voices, 0, "warning", estimate_key(voices, profile))
    findings.append(key)
    findings.sort(key=lambda f: (f["tick"], f["rule_id"], f["tracks"], f["subtype"] or ""))
    not_applicable.sort(key=lambda n: (n["rule_id"], -1 if n["tick"] is None else n["tick"]))
    result = {"schema": "mg.theory.reference_result/1", "passage_id": passage["id"],
              "definitions_sha256": DEFINITIONS_SHA256, "profile": profile, "findings": findings,
              "not_applicable": not_applicable}
    return result if version == 1 else version_2_result(result, data, voices, passage["off_grid"], performed)


def version_2_result(result, data, voices, off_grid, performed):
    """Version 2 bookkeeping: sha256, sep/1 marks and pop severities (V7, RD-V2-6), pre/1 record and diagnostics
    (V13, RD-V2-7)."""
    lines = {v.name: v for v in voices}
    pop = data["voices"][0]["name"] == "M"
    findings, diagnostics = [], list(off_grid)
    bad = {(d["tick"], d["voices"][0]) for d in off_grid}
    for f in result["findings"]:
        f["definitions_sha256"] = DEFINITIONS_V2_SHA256
        base = [lines[name].base or name for name in f["voices"]]
        if f["rule_id"] != "key.estimate" and any(lines[name].base for name in f["voices"]):
            f["evidence"]["separation"] = "sep/1"
        if pop and ((f["rule_id"] in ("vl.spacing_upper", "vl.voice_crossing") and base == ["M", "C1"]) or
                    (f["rule_id"] == "vl.unresolved_leading_tone" and base == ["M"])):
            f["severity"] = "info"
        if f["rule_id"] != "key.estimate" and any((f["tick"], b) in bad for b in base):
            diagnostics.append(f)
        else:
            findings.append(f)
    result.update({"definitions_sha256": DEFINITIONS_V2_SHA256, "definitions_version": 2, "findings": findings})
    if performed:
        result["preprocessing"] = "pre/1"
    if diagnostics:
        result["diagnostics"] = diagnostics
    return result


def dumps(obj):
    return json.dumps(obj, sort_keys=True, separators=(",", ":")) + "\n"


def main(argv):
    parser = argparse.ArgumentParser(description="MG-728 reference theory checkers")
    sub = parser.add_subparsers(dest="command", required=True)
    run = sub.add_parser("check", help="check one mg.theory.notes/1 file")
    run.add_argument("notes")
    run.add_argument("--profile", choices=sorted(PROFILES), default="kk")
    run.add_argument("--definitions", type=int, choices=[1, 2], default=1)
    run.add_argument("--performed", action="store_true", help="apply pre/1 first (version 2 only)")
    try:
        args = parser.parse_args(argv)
    except SystemExit as exc:
        return 0 if exc.code == 0 else 2
    if args.performed and args.definitions == 1:
        print("usage error: --performed needs --definitions 2", file=sys.stderr)
        return 2
    try:
        with open(args.notes, encoding="utf-8") as f:
            data = json.load(f)
    except OSError as exc:
        print(f"io error: {exc}", file=sys.stderr)
        return 3
    except ValueError as exc:
        print(f"validation error: notes: not JSON ({exc})", file=sys.stderr)
        return 5
    try:
        result = check(data, args.profile, args.definitions, args.performed)
    except InputError as exc:
        print(f"validation error: {exc}", file=sys.stderr)
        return 5
    except Exception as exc:  # a bug in this file, never a verdict
        print(f"internal error: {exc!r}", file=sys.stderr)
        return 1
    sys.stdout.write(dumps(result))
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
