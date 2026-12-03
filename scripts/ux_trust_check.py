#!/usr/bin/env python3
"""MG-313: error and trust language checker (no false saved, completed, listened or cost claims).

Usage:
  python -I scripts/ux_trust_check.py check  [--root DIR]  # exit 0 ok, 1 defects, 2 unreadable
  python -I scripts/ux_trust_check.py render [--root DIR]  # rewrite the generated section of trust-language.md
Reads docs/lab/engineering/rounds/round3/ux/messages.json (labels and messages, each message with a declared state) and refuses claims
that the declared state does not justify, missing message parts, blame, automatic-resend promises, provider
deletion and local-privacy promises, secret-shaped text and MG-310 glossary avoided words. Lexical and rule
based: authors must use the catalog fields. No network.
"""
import argparse
import json
import re
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import ux_glossary_check  # noqa: E402

ROOT = Path(__file__).resolve().parent.parent
REQUIRED_MESSAGES = [
    "save-failed-disk-full", "save-failed-permission", "save-failed-locked", "recovery-after-crash",
    "reopen-pending-tasks", "provider-unreachable", "provider-timeout", "auth-failed", "consent-declined",
    "budget-reached", "uncertain-dispatch", "invalid-response", "candidate-failed-checks", "stale-proposal",
    "lock-conflict", "cancel-requested", "late-result-after-cancel", "offline-mode", "local-endpoint-warning",
    "export-failed",
]
REQUIRED_LABELS = {
    "save": ["Saved", "Saving", "Not saved", "Save failed"],
    "network": ["Offline", "Connecting", "Provider unavailable", "Consent needed", "Budget reached"],
    "task": ["queued", "running", "waiting for review", "approved", "failed", "interrupted", "uncertain"],
    "cost": ["Estimated cost", "Cost unknown"],
}
STATE = {"save": {"committed", "pending", "failed", "none"},
         "task": {"none", "queued", "running", "validated", "failed", "interrupted", "uncertain", "cancelled"},
         "usage": {"none", "reported", "unknown"},
         "network": {"offline", "local", "remote"}}
SEVERITY = {"banner", "dialog", "inline"}
FIELDS = ["title", "happened", "safe", "notSaved"]
VERBS = {"retry", "discard", "open", "choose", "save", "keep", "resume", "restore", "export", "review", "allow",
         "deny", "cancel", "continue", "switch", "change", "copy", "close", "inspect", "compare", "reload", "unlock",
         "undo", "work", "set", "check", "show", "try", "raise", "read", "dismiss", "stop", "reject", "accept",
         "make", "pick", "start", "free", "edit", "name"}
NEG = {"not", "no", "never", "nothing", "isn't", "wasn't", "won't", "cannot", "can't", "without"}
SAVED = re.compile(r"\b(all changes saved|safe on disk|is saved|are saved|was saved|were saved|saved|on disk)\b", re.I)
DONE = re.compile(r"\b(completed|finished|done|succeeded|successful)\b", re.I)
LISTEN = re.compile(r"\b(listened|heard|sounds good|sounds great|listening test|by ear)\b", re.I)
MONEY = re.compile(r"(\$|€|£|\b(?:USD|EUR|GBP)\s?)\d", re.I)
FREE = re.compile(r"\b(for free|is free|are free|free of charge|no cost|costs nothing|without cost)\b", re.I)
DELETE = re.compile(r"\b(provider (?:has )?deleted|deleted by the provider|will delete your data|your data is deleted)\b", re.I)
LOCAL = re.compile(r"\b(never leaves? (?:this|your) computer|stays? on (?:this|your) computer|stays? local|is private)\b", re.I)
CONTACT = re.compile(r"\b(claude answered|provider answered|provider responded|(?:was|were) sent to|reached the provider|request was sent)\b", re.I)
BLAME = re.compile(r"\b(your fault|you failed|you made an error|invalid input by you|you broke|user error)\b", re.I)
RESEND = re.compile(r"\b(retry|resend|send again)\w* automatically\b|\bautomatically (retry|resend|send again)\b", re.I)
SECRET = [re.compile(r"sk-ant", re.I), re.compile(r"[\w.+-]+@[\w-]+\.[\w.]+"), re.compile(r"[A-Za-z]:[\\/][Uu]sers[\\/]")]
BEGIN, END = "<!-- messages:begin -->", "<!-- messages:end -->"


def negated(text, start):
    words = re.findall(r"[\w']+", text[:start].lower())[-3:]
    return any(w in NEG for w in words)


def claims(rx, text):
    return [m for m in rx.finditer(text) if not negated(text, m.start())]


def sentences(text):
    return [s for s in re.split(r"(?<=[.!?])\s+", text) if s]


def check_message(m, avoid):
    errs, mid = [], m.get("id", "?")
    st = m.get("state", {})
    for k, allowed in STATE.items():
        if st.get(k) not in allowed:
            errs.append(f"ERROR schema {mid}: state.{k} '{st.get(k)}' not in {sorted(allowed)}")
    if m.get("severity") not in SEVERITY:
        errs.append(f"ERROR schema {mid}: severity '{m.get('severity')}' not in {sorted(SEVERITY)}")
    if not m.get("trigger"):
        errs.append(f"ERROR schema {mid}: trigger missing")
    if not m.get("sources"):
        errs.append(f"ERROR schema {mid}: sources missing")
    for f in FIELDS:
        if not str(m.get(f, "")).strip():
            errs.append(f"ERROR parts {mid}: '{f}' is empty (what happened, what is safe, what is not saved, what to do)")
    if "nothing is unsaved" in str(m.get("notSaved", "")).lower() and st.get("save") not in ("committed", "none"):
        errs.append(f"ERROR saved-claim {mid}: 'Nothing is unsaved' requires state.save committed or none")
    acts = m.get("actions", [])
    if not (1 <= len(acts) <= 3):
        errs.append(f"ERROR actions {mid}: {len(acts)} actions, 1 to 3 required")
    for a in acts:
        first = (a.get("label", "").split() or [""])[0].lower()
        if first not in VERBS:
            errs.append(f"ERROR actions {mid}: action '{a.get('label')}' must start with a verb")
        if not a.get("effect"):
            errs.append(f"ERROR actions {mid}: action '{a.get('label')}' has no effect description")
    texts = [str(m.get(f, "")) for f in FIELDS] + [a.get("label", "") for a in acts]
    last_rev = st.get("lastRevision")
    for t in texts:
        for s in sentences(t):
            if claims(SAVED, s) and st.get("save") != "committed" and not (last_rev and f"revision {last_rev}" in s.lower()):
                errs.append(f"ERROR saved-claim {mid}: '{s}' claims saved but state.save is '{st.get('save')}'")
        if claims(DONE, t) and st.get("task") != "validated":
            errs.append(f"ERROR done-claim {mid}: '{t}' claims completion but state.task is '{st.get('task')}'")
        if claims(LISTEN, t):
            errs.append(f"ERROR listen-claim {mid}: '{t}' claims listening; the software does not listen")
        if MONEY.search(t) and (st.get("usage") != "reported" or "estimat" not in t.lower()):
            errs.append(f"ERROR cost-claim {mid}: '{t}' states money without reported usage labelled as an estimate")
        if claims(FREE, t) and st.get("network") != "offline":
            errs.append(f"ERROR free-claim {mid}: '{t}' promises no cost while a provider may be used")
        if claims(DELETE, t):
            errs.append(f"ERROR deletion-claim {mid}: '{t}' promises provider deletion")
        if claims(LOCAL, t) and st.get("network") != "offline":
            errs.append(f"ERROR local-claim {mid}: '{t}' promises data stays local; a local server may forward it")
        if st.get("network") == "offline" and claims(CONTACT, t):
            errs.append(f"ERROR offline-claim {mid}: '{t}' describes a provider as contacted in offline state")
        if claims(BLAME, t):
            errs.append(f"ERROR blame {mid}: '{t}' blames the user")
        if claims(RESEND, t):
            errs.append(f"ERROR resend {mid}: '{t}' promises an automatic resend")
        for rx in SECRET:
            if rx.search(t):
                errs.append(f"ERROR secret {mid}: '{t}' contains key-shaped text, an e-mail address or a user-profile path")
        for w, owner in ux_glossary_check.find_avoided(t, avoid):
            errs.append(f"ERROR glossary {mid}: avoided word '{w}' in '{t}' (use '{owner}')")
    return errs


def render_section(data):
    out = [BEGIN, "", "Generated from messages.json by `python -I scripts/ux_trust_check.py render`; do not edit by hand.", ""]
    for m in data["messages"]:
        st = m["state"]
        out += [f"#### {m['id']}", "",
                f"- Title: \"{m['title']}\" ({m['severity']}; state save={st['save']}, task={st['task']}, "
                f"usage={st['usage']}, network={st['network']})",
                f"- What happened: {m['happened']}", f"- What is safe: {m['safe']}", f"- Not saved: {m['notSaved']}",
                "- Actions: " + "; ".join(f"\"{a['label']}\" ({a['effect']})" for a in m["actions"])]
        if m.get("today"):
            out.append(f"- Today: {m['today']}")
        out.append("")
    out.append(END)
    return "\n".join(out)


def paths(root):
    ux = Path(root) / "docs" / "lab" / "engineering" / "rounds" / "round3" / "ux"
    return ux / "messages.json", ux / "trust-language.md", ux / "glossary.md"


def run(root, write):
    mp, doc, gp = paths(root)
    data = json.loads(mp.read_text(encoding="utf-8"))
    terms, _, _ = ux_glossary_check.parse_glossary(gp.read_text(encoding="utf-8"))
    avoid = ux_glossary_check.avoided(terms)
    errs = []
    ids = [m.get("id") for m in data.get("messages", [])]
    for i in sorted({x for x in ids if ids.count(x) > 1}):
        errs.append(f"ERROR schema {i}: duplicate message id")
    for need in REQUIRED_MESSAGES:
        if need not in ids:
            errs.append(f"ERROR coverage {need}: required message missing")
    have = {(x.get("domain"), x.get("label")) for x in data.get("labels", [])}
    for dom, labels in REQUIRED_LABELS.items():
        for lb in labels:
            if (dom, lb) not in have:
                errs.append(f"ERROR coverage {lb}: required {dom} label missing")
    for x in data.get("labels", []):
        if not (x.get("meaning") and x.get("actions") is not None and x.get("forbidden")):
            errs.append(f"ERROR schema label {x.get('label')}: needs meaning, actions and forbidden claims")
    for m in data.get("messages", []):
        errs += check_message(m, avoid)
    text = doc.read_text(encoding="utf-8")
    if BEGIN not in text or END not in text:
        errs.append("ERROR stale trust-language.md: generated section markers missing")
    else:
        cur = text[text.index(BEGIN):text.index(END) + len(END)]
        gen = render_section(data)
        if write:
            doc.write_text(text.replace(cur, gen), encoding="utf-8", newline="\n")
        elif cur != gen:
            errs.append("ERROR stale trust-language.md: rendered messages differ from messages.json (run render)")
    return errs, len(data.get("labels", [])), len(ids)


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("cmd", choices=["check", "render"])
    ap.add_argument("--root", type=Path, default=ROOT)
    a = ap.parse_args(argv)
    try:
        errs, nl, nm = run(a.root, a.cmd == "render")
    except (OSError, ValueError, KeyError, TypeError) as e:
        print(f"ERROR cannot read trust-language inputs: {e}")
        return 2
    for e in errs:
        print(e)
    print(f"trust language: {nl} labels, {nm} messages, {len(errs)} defects")
    return 1 if errs else 0


if __name__ == "__main__":
    sys.exit(main())
