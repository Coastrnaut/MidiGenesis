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
PROTECTIONS = {"lead", "locks", "frozen_fields", "keep_doublings", "kick_bass", "stops"}
WRITERS = ("claude", "codex", "tool", "hand")
EDIT_FIELDS = ("pitch", "start", "release", "velocity")
# Terms a card may name, per weight profile (research target-card-schema.md section 3). Others are reported only.
MENU = {"funk": {"melody.motif_recurrence", "melody.stepwise_ratio", "harmony.scale_alignment",
                 "arrangement.role_separation"}}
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


def check_terms(card, parent):
    """Rules 5 and 6: each named term is a known term of the parent, not at its clamp, and its minimum is reachable."""
    for t in card["terms"]:
        require(t["metric"] in parent, "card term %s is not a known term of the parent" % t["metric"])
        room = 1 - parent[t["metric"]] if t["direction"] == "up" else parent[t["metric"]]
        require(room > 0, "card term %s is already at its clamp" % t["metric"])
        require(t["minimum"] <= room, "card term %s cannot move by %g" % (t["metric"], t["minimum"]))


def frozen_breach(card, edit_fields):
    """Rule 9: the fields this choice changes that the card freezes (refused before scoring)."""
    return sorted(set(edit_fields) & set(card["protections"]["frozen_fields"]))


def outcome(card, plan, parent, child, edit_fields, points=None, chart_delta=None):
    """card_outcome for one scored row. parent and child map term -> value; points maps term -> chart points moved."""
    labels, rows = [], []
    for t in card["terms"]:
        d = child.get(t["metric"], float("nan")) - parent.get(t["metric"], float("nan"))
        signed = d if t["direction"] == "up" else -d
        rows.append(dict(metric=t["metric"], delta=d, minimum=t["minimum"], met=signed >= t["minimum"]))
    met = all(r["met"] for r in rows)
    fields = set(edit_fields)
    if fields and fields <= {"velocity"}:
        labels.append("velocity_only")
    if fields and fields <= {"start", "release"}:
        labels.append("timing_only")
    labels.append("card_met" if met else "card_missed")
    if not met and chart_delta is not None and chart_delta > 0:
        labels.append("gain_off_card")
    named = {t["metric"] for t in card["terms"]}
    guards = [dict(id="G1", status="open", blocking=False, why="hook guard is report-only (decision 136)")]
    if "melody.motif_recurrence" not in named and "melody.motif_recurrence" in parent:
        ok = child.get("melody.motif_recurrence", -1) >= parent["melody.motif_recurrence"]
        guards.append(dict(id="G2", status="pass" if ok else "fail", blocking=True))
    if "melody.motif_recurrence" in named:
        for m in ("melody.pitch_entropy", "melody.range_usage"):
            if m in parent:
                ok = child.get(m, -1) >= parent[m]
                guards.append(dict(id="G3", metric=m, status="pass" if ok else "fail", blocking=True))
    for g in guards:
        if g["status"] == "fail":
            labels.append("guard_failed:" + g["id"])
        elif g["status"] == "open":
            labels.append("guard_open:" + g["id"])
    floor = card.get("chart_minimum_points")
    floor_ok = floor is None or (chart_delta is not None and 100 * chart_delta >= floor)
    sound = "required" if card["sound"]["required"] else "not_required"
    vpoints = (points or {}).get("expression.velocity_range", 0.0)
    return dict(card_sha256=digest(card), guards_profile=(plan.get("guards") or {}).get("profile", "default"),
                guards_hidden=plan.get("guards") is not None, terms=rows, edit_fields=sorted(fields), labels=labels,
                guards=guards, sound=sound, velocity_points=vpoints, chart_points=points or {},
                better=met and floor_ok and not any(g["status"] == "fail" and g["blocking"] for g in guards)
                and sound == "not_required")


def editor_view(plan):
    """What the editor (model or agent) may see: the plan without the hidden guard binding."""
    return {k: v for k, v in plan.items() if k != "guards"}
