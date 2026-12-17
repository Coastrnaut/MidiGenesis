"""Experiment target card (MG-3626, owner decision 113): the question, the named terms and the protections, fixed in
the plan before any comparison runs. The card adds labels beside each result. It never changes `eligible`, the strict
shortlist or the 0.90 gate.

Owner decision 128 (timing, length, register and lead re-pitch are allowed; timing-only gains count) makes every label
here report-only: R1 velocity_only, R2 timing_only, R3 card_missed and R4 gain_off_card describe a row, they never
refuse it. Velocities below the parent lane minimum still need an MG-3608 receipt (that is MG-3627, not this file).
Decision 136: the hook guard is report-only (a lead rewrite that loses the hook still counts). There is no riff guard.
"""
import hashlib
import json

FIELDS = {"schema", "question", "writer", "unit", "terms", "allowed_to_fall", "chart_minimum_points", "protections", "sound"}
OPTIONAL = {"allowed_to_fall", "chart_minimum_points"}
PROTECTIONS = {"lead", "locks", "frozen_fields", "keep_doublings", "kick_bass", "stops", "locked_lanes"}
WRITERS = ("claude", "codex", "tool", "hand")
EDIT_FIELDS = ("pitch", "start", "release", "velocity")
# Terms a card may name, per weight profile (research target-card-schema.md section 3). Others are reported only.
MENU = {"funk": {"melody.motif_recurrence", "melody.stepwise_ratio", "harmony.scale_alignment",
                 "arrangement.role_separation"},
        # MG-3636, research industrial-profile-proposal.md section 4 (reviewed 2026-12-16).
        "industrial": {"melody.motif_recurrence", "melody.stepwise_ratio", "harmony.scale_alignment",
                       "arrangement.role_separation", "arrangement.section_contrast"}}
# Industrial defaults: sound-slot lanes locked (I2); riff lanes keep their attack times (I4, start frozen off the lead).
INDUSTRIAL_LOCKED = ["METAL", "IMPACT"]
REPORT_ONLY = {"expression.velocity_range", "rhythm.syncopation", "rhythm.meter_coherence", "expression.microtiming",
               "harmony.chromaticism"}
GUARDS = {"G1": "hook identity (report-only, decision 136)", "G2": "motif_recurrence not lower when not named",
          "G3": "pitch_entropy and range_usage not lower when motif_recurrence is named"}


def require(ok, reason):
    if not ok:
        raise ValueError(reason)


def digest(card):
    return hashlib.sha256(json.dumps(card, sort_keys=True, separators=(",", ":"), allow_nan=False).encode()).hexdigest()


def validate(plan, weights, lead):
    """Check a plan's card and guards before anything runs. Plans without a card are unchanged."""
    card = plan.get("card")
    if card is None:
        require("guards" not in plan, "guards need a card")
        return None
    require(isinstance(card, dict) and FIELDS - OPTIONAL <= set(card) <= FIELDS, "card keys: " + ", ".join(sorted(FIELDS)))
    require(card["schema"] == "mg.card/1", "card.schema must be mg.card/1")
    q = card["question"]
    require(isinstance(q, str) and 0 < len(q) <= 512, "card.question must be 1..512 characters")
    require(plan.get("question", q) == q, "question must equal card.question")
    require(card["writer"] in WRITERS, "card.writer must be one of " + ", ".join(WRITERS))
    require(card["unit"] in ("single", "linked_group"), "card.unit must be single or linked_group")
    require(card["unit"] == "single" or plan.get("groups"), "card.unit linked_group needs declared groups")
    menu = MENU.get(weights)
    require(menu is not None, "no card menu for the %s profile yet" % weights)
    terms = card["terms"]
    require(isinstance(terms, list) and 1 <= len(terms) <= 2, "card.terms names one or two terms")
    names = []
    for t in terms:
        require(isinstance(t, dict) and set(t) == {"metric", "direction", "minimum"}, "card.terms[] needs metric, direction, minimum")
        require(t["metric"] in menu, "card.terms: %s is reported only, not a card term" % t["metric"])
        require(t["direction"] in ("up", "down"), "card.terms[].direction must be up or down")
        require(type(t["minimum"]) in (int, float) and t["minimum"] > 0, "card.terms[].minimum must be above 0")
        names.append(t["metric"])
    require(len(set(names)) == len(names), "card.terms must be distinct")
    fall = card.get("allowed_to_fall", [])
    require(isinstance(fall, list) and len(fall) <= 2 and not set(fall) & set(names), "allowed_to_fall: 0..2 terms not named")
    if "chart_minimum_points" in card:
        m = card["chart_minimum_points"]
        require(type(m) in (int, float) and m > 0, "chart_minimum_points must be above 0")
    p = card["protections"]
    require(isinstance(p, dict) and {"lead", "frozen_fields"} <= set(p) <= PROTECTIONS, "card.protections keys")
    require(isinstance(p["lead"], dict) and p["lead"].get("track") and set(p["lead"]) <= {"track", "hook_locks"},
            "card.protections.lead needs the track")
    require(lead is None or p["lead"]["track"] == lead, "card lead track differs from the reference lead")
    require(isinstance(p["frozen_fields"], list) and set(p["frozen_fields"]) <= set(EDIT_FIELDS), "frozen_fields")
    locked = p.get("locked_lanes", [])
    require(isinstance(locked, list) and all(isinstance(x, str) and x for x in locked), "locked_lanes lists lane codes")
    require(p.get("stops", "plan") == "plan", "protections.stops must be \"plan\"")
    s = card["sound"]
    require(isinstance(s, dict) and type(s.get("required")) is bool, "card.sound.required must be boolean")
    if s["required"]:
        require("objective" in plan and "title" in plan, "a required sound check needs the plan objective and title")
    else:
        require(isinstance(s.get("reason"), str) and s["reason"].strip(), "card.sound.reason must say why no sound check is needed")
    guards = plan.get("guards")
    if guards is not None:
        require(isinstance(guards, dict) and set(guards) == {"profile", "sha256"}, "guards: profile and sha256")
    return digest(card)


def check_terms(card, parent, weights=None, key_status=None):
    """Rules 5 and 6: each named term is a known term of the parent, not at its clamp, and its minimum is reachable.
    I1 (industrial): scale_alignment only when the parent's key is declared (key status declared, not estimated)."""
    for t in card["terms"]:
        if weights == "industrial" and t["metric"] == "harmony.scale_alignment":
            require(key_status == "declared", "I1: scale_alignment needs a declared built-in key (parent key %s)" % key_status)
        require(t["metric"] in parent, "card term %s is not a known term of the parent" % t["metric"])
        room = 1 - parent[t["metric"]] if t["direction"] == "up" else parent[t["metric"]]
        require(room > 0, "card term %s is already at its clamp" % t["metric"])
        require(t["minimum"] <= room, "card term %s cannot move by %g" % (t["metric"], t["minimum"]))


def frozen_breach(card, edit_fields):
    """Rule 9: the fields this choice changes that the card freezes (refused before scoring)."""
    return sorted(set(edit_fields) & set(card["protections"]["frozen_fields"]))


def lane_breach(card, weights, bundle, lead_lane):
    """I2 and I4 (industrial): a change to a locked lane, or to an attack time off the lead lane, is refused before
    scoring. Other profiles lock only the lanes the card names."""
    p = card["protections"]
    locked = set(p.get("locked_lanes", INDUSTRIAL_LOCKED if weights == "industrial" else []))
    found = []
    for e in bundle:
        lane = e.get("lane")
        if lane in locked:
            found.append("locked_lanes: %s" % lane)
        if weights == "industrial" and lane not in (None, lead_lane) and any(k.startswith("start") for k in e):
            found.append("riff lane %s keeps its attack times (start frozen)" % lane)
    return sorted(set(found))


def outcome(card, plan, parent, child, edit_fields, points=None, chart_delta=None, hook=None, weights=None,
            key_status=None, sections=None, midi_gate=None, register=None):
    """card_outcome for one scored row. parent and child map term -> value; points maps term -> chart points moved.
    hook: optional hookguard verdict {"verdict": "pass"|"fail"}; key_status and sections: [parent, child] pairs."""
    labels, rows = [], []
    for t in card["terms"]:
        if t["metric"] not in child or t["metric"] not in parent:
            rows.append(dict(metric=t["metric"], delta=None, minimum=t["minimum"], met=False))
            labels.append("term_missing:" + t["metric"])
            continue
        d = child[t["metric"]] - parent[t["metric"]]
        signed = d if t["direction"] == "up" else -d
        rows.append(dict(metric=t["metric"], delta=d, minimum=t["minimum"], met=signed >= t["minimum"]))
    met = all(r["met"] for r in rows)
    fields = set(edit_fields)
    if fields and fields <= {"velocity"}:
        labels.append("velocity_only")
    elif "velocity" in fields and any(abs(child.get(m, 0) - parent.get(m, 0)) > 1e-12
                                      for m in ("expression.velocity_range", "rhythm.accent_alignment")):
        labels.append("level_changed")
    if fields == {"start"}:
        labels.append("timing_only")
    elif fields == {"release"}:
        labels.append("length_only")
    elif fields == {"start", "release"}:
        labels.append("timing_and_length")
    if register is True:
        labels.append("register")
    labels.append("card_met" if met else "card_missed")
    if not met and chart_delta is not None and chart_delta > 0:
        labels.append("gain_off_card")
    named = {t["metric"] for t in card["terms"]}
    if hook and hook.get("verdict") in ("pass", "fail"):
        guards = [dict(id="G1", status=hook["verdict"], blocking=False, why="hookguard verdict (report-only, decision 136)")]
    else:
        guards = [dict(id="G1", status="open", blocking=False, why="no hookguard verdict supplied (report-only, decision 136)")]
    if "melody.motif_recurrence" not in named and "melody.motif_recurrence" in parent:
        ok = child.get("melody.motif_recurrence", -1) >= parent["melody.motif_recurrence"]
        guards.append(dict(id="G2", status="pass" if ok else "fail", blocking=True))
    if "melody.motif_recurrence" in named:
        for m in ("melody.pitch_entropy", "melody.range_usage"):
            if m in parent:
                ok = child.get(m, -1) >= parent[m]
                guards.append(dict(id="G3", metric=m, status="pass" if ok else "fail", blocking=True))
            else:
                guards.append(dict(id="G3", metric=m, status="not_measured", blocking=False))
    if weights == "industrial":
        if key_status:
            guards.append(dict(id="I1", status="pass" if key_status[0] == key_status[1] == "declared" else "fail", blocking=True))
        else:
            guards.append(dict(id="I1", status="open", blocking=True, why="key status not supplied"))
        for gid, why in (("I4", "riff onset pattern and metre map comparison not defined yet"),
                         ("I5", "repetition ceiling not defined yet"), ("I6", "style dissonance count not defined yet")):
            guards.append(dict(id=gid, status="open", blocking=False if gid == "I4" else True, why=why))
        guards.append(dict(id="I7", status="open", blocking=True, why="tuning is not parsed yet"))
        if sections:
            guards.append(dict(id="I9", status="pass" if sections[0] == sections[1] else "fail", blocking=False))
        else:
            guards.append(dict(id="I9", status="open", blocking=False, why="section maps not supplied"))
    for g in guards:
        if g["status"] == "fail":
            labels.append("guard_failed:" + g["id"])
        elif g["status"] == "open":
            labels.append("guard_open:" + g["id"])
    floor = card.get("chart_minimum_points")
    floor_ok = floor is None or (chart_delta is not None and 100 * chart_delta >= floor)
    sound = "required" if card["sound"]["required"] else "not_required"
    vpoints = (points or {}).get("expression.velocity_range", 0.0)
    better = met and floor_ok and not any(g["status"] == "fail" and g["blocking"] for g in guards)
    if better and sound == "required":
        better = "pending_sound"
    out = dict(card_sha256=digest(card), guards_profile=(plan.get("guards") or {}).get("profile", "default"),
               guards_hidden=plan.get("guards") is not None, terms=rows, edit_fields=sorted(fields), labels=labels,
               guards=guards, sound=sound, velocity_points=vpoints, chart_points=points or {}, better=better,
               register="not determinable from the edit data" if register is None else register)
    if weights == "industrial":
        out["midi_gate"] = midi_gate or dict(passed=None, reasons=["not supplied"], drop_tuning_only=None)
    return out


def editor_view(plan):
    """What the editor (model or agent) may see: the plan without the hidden guard binding."""
    return {k: v for k, v in plan.items() if k != "guards"}
