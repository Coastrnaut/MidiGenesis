"""Result validation (contracts/result.md) and rendering of result.md.

Raw p only: the runner never computes Holm and rejects a primary block that carries a Holm-adjusted or otherwise
adjusted p (Holm runs once, in the evidence pack R6-090)."""
import math
import re

from . import OUTCOMES

FORBIDDEN_PRIMARY = re.compile(r"holm|adjust", re.I)
PAPER_KEY = {"support": "supported", "null": "null", "contrary": "contrary"}


def _num(x) -> bool:
    return isinstance(x, (int, float)) and not isinstance(x, bool) and math.isfinite(x)


def _keys(obj, prefix=""):
    if isinstance(obj, dict):
        for k, v in obj.items():
            yield prefix + str(k), k
            yield from _keys(v, prefix + str(k) + ".")
    elif isinstance(obj, list):
        for i, v in enumerate(obj):
            yield from _keys(v, f"{prefix}{i}.")


def validate(res, entry) -> list:
    """Problems of an analysis result (empty = valid)."""
    if not isinstance(res, dict):
        return ["result is not an object"]
    out = []
    outcome = res.get("outcome")
    if outcome not in OUTCOMES:
        return [f"outcome {outcome!r} not in {', '.join(OUTCOMES)}"]
    primary = res.get("primary")
    if isinstance(primary, dict):
        for path, k in _keys(primary):
            if FORBIDDEN_PRIMARY.search(str(k)):
                out.append(f"primary.{path}: adjusted p is not recorded by the runner (raw p only; Holm runs in R6-090)")
    if outcome in ("not_estimable", "not_run"):
        if not isinstance(res.get("reason"), str) or not res["reason"].strip():
            out.append(f"{outcome} needs a reason")
        if outcome == "not_estimable" and not (isinstance(res.get("coverage"), list) and res["coverage"]):
            out.append("not_estimable needs a non-empty coverage table")
        return out
    if not isinstance(primary, dict):
        return out + ["primary block missing"]
    if not _num(primary.get("estimate")):
        out.append("primary.estimate missing or not a number")
    mde = primary.get("mde")
    if entry.confirmatory:
        if not _num(mde):
            out.append("primary.mde missing or not a number")
        iv = primary.get("interval")
        if not (isinstance(iv, (list, tuple)) and len(iv) == 2 and all(_num(v) for v in iv)):
            out.append("primary.interval missing (two numbers required for a contrast entry)")
        p = primary.get("p_raw")
        if not (_num(p) and 0.0 <= p <= 1.0):
            out.append("primary.p_raw missing or outside [0, 1]")
    elif not (_num(mde) or (isinstance(mde, str) and mde.startswith("not_applicable"))):
        out.append("primary.mde missing (a number or a 'not_applicable ...' statement)")
    return out


def paper_consequence(entry, outcome):
    key = PAPER_KEY.get(outcome)
    return entry.paper.get(key) if key else None


def _fmt(x):
    if isinstance(x, float):
        return f"{x:.6g}"
    return str(x)


def render_md(result: dict) -> str:
    """result.md. not_estimable and not_run are never worded as a null result or as 'not distinguished'."""
    e = result["entry"]
    lines = [f"# Result {e} ({result['mode']} run)", "",
             f"- Entry sha256: `{result['entry_sha256']}`",
             f"- Evidence weight: {result.get('weight') or '-'}; claim family: {result.get('family') or '-'}; "
             f"moves: {', '.join(result.get('moves') or []) or '-'}",
             f"- Support predicate: {result.get('support_rule') or '-'}"]
    outcome = result["outcome"]
    if outcome == "not_run":
        lines += [f"- Outcome: not run ({result.get('reason')})", "",
                  "The runner refused the analysis; no estimate was computed. This is a blocker naming what is "
                  "missing, not a finding about the effect."]
    elif outcome == "not_estimable":
        lines += [f"- Outcome: not estimable", f"- Reason: {result.get('reason')}", "",
                  "The data the primary needs do not exist; no estimate was computed and no effect size is implied.",
                  "", "Coverage:", ""]
        cov = result.get("coverage") or []
        cols = sorted({k for row in cov if isinstance(row, dict) for k in row})
        if cols:
            lines += ["| " + " | ".join(cols) + " |", "|" + "---|" * len(cols)]
            for row in cov:
                lines.append("| " + " | ".join(_fmt(row.get(c, "")) for c in cols) + " |")
        else:
            lines += [f"- {_fmt(row)}" for row in cov]
    else:
        p = result.get("primary") or {}
        iv = p.get("interval")
        lines += [f"- Outcome: {outcome} (support predicate evaluated on the raw p; Holm is applied once in R6-090)",
                  f"- Primary metric: {p.get('metric', '-')}",
                  f"- Estimate: {_fmt(p.get('estimate'))}",
                  f"- Interval: {('[' + _fmt(iv[0]) + ', ' + _fmt(iv[1]) + ']') if iv else 'none (census or check)'}"
                  + (f" ({p.get('interval_method')})" if iv and p.get('interval_method') else ""),
                  f"- Raw p: {_fmt(p['p_raw']) if p.get('p_raw') is not None else '-'}"
                  + (f" ({p.get('test')}, {p.get('sided')})" if p.get("test") else ""),
                  f"- MDE at the achieved n: {_fmt(p.get('mde'))}" + (f" {p.get('mde_unit')}" if p.get("mde_unit") else "")
                  + (f" (n = {p.get('n')})" if p.get("n") is not None else "")]
        if result.get("paper_consequence"):
            lines += ["", f"Back to the paper: \"{result['paper_consequence']}\""]
    lines += ["", f"Exclusions: {result.get('exclusions', 0)} (attempts.jsonl). Deviations: deviations.md.", ""]
    return "\n".join(lines)
