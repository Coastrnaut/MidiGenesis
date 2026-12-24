"""Put the evidence of the papers together. Only the research lead runs this.

A claim (C01 to C20) has reasons (C01-R1, ...). A reason has links: a link is one published work given as evidence for it.
The links are in evidence/literature/C01.json to C20.json, the independent reviews in evidence/literature/review-*.json.
A link counts only if its reviewer confirmed the work, checked the place in it, found the finding accurate and gave the
verdict "supports". A link without a review never counts.

usage, from docs/lab/paper:
  python -I tools/integrate.py                          build all pages below
  python -I tools/integrate.py --accept-lost            build them even if a link that counted before does not count now;
                                                        without this option such a build stops and writes nothing
  python -I tools/integrate.py --check-papers [LEDGER]  write nothing; say where a paper calls an item open that a ledger
                                                        records as done, or the other way round; also list screening rows
                                                        of the opposing case that call an evidence work irrelevant (exit 1
                                                        if there is any)

pages built, all in docs/lab/paper:
  evidence-register.json, claim-evidence-matrix.csv     every link, and whether it counts
  bibliography.bib                                      the works of the counted links, and bibliography-extra.bib
  search-log.jsonl, screening.csv                       the searches and the screening decisions of all claims
  counterarguments.md, assertionoutline.md              the case against each claim, and the case for it
  redteam-register.md, redteam-register.json            the answers to the opposing case; a report, it never changes what counts
  validation-report.md                                  counts, and every fault found in the records
"""
import csv
import glob
import itertools
import json
import os
import string
import sys
from collections import Counter, defaultdict

CLAIMS = [f"C{i:02d}" for i in range(1, 21)]
STATUS_CODES = ("reviewed", "accepted-as-contrary", "awaiting-re-review", "unreviewed")
DIRECTNESS = ("direct", "indirect")
PAPERS = ("manuscript.md", "technical-report.md", "mgchart-manuscript.md")
LITERATURE = "evidence/literature/"
ENGINEERING_LEDGER = "../../../.autonomy/ledger.json"
SAYS_OPEN_WORDS = ("pending", "in progress", "blocked")  # whole words only, so not "spending"
SAYS_OPEN = ("not yet gated", "not yet merged", "not yet built")
SAYS_DONE = ("recorded pass", "recorded as pass", "passed its gate", "passed the gate")


# --- Small helpers ----------------------------------------------------------------------------------------------------

def digits_end(text, start):
    """Where the run of digits that begins at `start` ends; `start` itself if there is no digit."""
    while start < len(text) and text[start].isdecimal():
        start += 1
    return start


def is_word_edge(text, place):
    """True if no word goes across this place, so that "pending" is not found inside "spending"."""
    def in_word(i):
        return 0 <= i < len(text) and (text[i].isalnum() or text[i] == "_")
    return not (in_word(place - 1) and in_word(place))


def claim_at(text, i):
    """True if a claim name stands at place i: C and two digits, as C03."""
    return text[i:i + 1] == "C" and len(text) >= i + 3 and digits_end(text[:i + 3], i + 1) == i + 3


def claims_in(text):
    """All claim names in a text, in order: C03."""
    return [text[i:i + 3] for i in range(len(text)) if claim_at(text, i)]


def reasons_in(text):
    """All reasons with their claim in a text, in order: C03-R2."""
    found = []
    for i in range(len(text)):
        if claim_at(text, i) and text.startswith("-R", i + 3) and digits_end(text, i + 5) > i + 5:
            found.append(text[i:digits_end(text, i + 5)])
    return found


def screened_reasons_in(text):
    """All reasons in a screening cell, with the claim where it is written: C03-R2 or R2. A reason has one digit there."""
    found = []
    for i in range(len(text)):
        if text[i] == "R" and text[i + 1:i + 2].isdecimal():
            has_claim = i >= 4 and text[i - 1] == "-" and claim_at(text, i - 4)
            found.append(text[i - 4 if has_claim else i:i + 2])
    return found


def is_only_a_reason(text):
    """True if the whole text is one reason, with or without its claim: C03-R2 or R2."""
    if claim_at(text, 0) and text[3:4] == "-":
        text = text[4:]
    return text.startswith("R") and text[1:].isdecimal()


def holds_answers(field):
    """True for a field that holds answers: redteam_response, review_response, round2_review_response."""
    if field.startswith("round") and field.endswith("_review_response"):
        return field[len("round"):-len("_review_response")].isdecimal()
    return field in ("redteam_response", "review_response")


def bibliography_keys(text):
    """The keys of all entries; an entry starts with a line like "@misc{Lee2024a,"."""
    keys = []
    for line in text.split("\n"):
        kind, _, rest = line.partition("{")
        key, comma, _ = rest.partition(",")
        kind_is_word = kind[:1] == "@" and kind[1:].replace("_", "a").isalnum()
        if kind_is_word and comma and key and not any(c.isspace() for c in key):
            keys.append(key)
    return keys


def sentences_of(line):
    """The sentences of a line. One ends at the blank after a full stop or semicolon."""
    parts, start = [], 0
    for i in range(1, len(line)):
        if line[i].isspace() and line[i - 1] in ".;":
            parts.append(line[start:i])
            start = i + 1
    return parts + [line[start:]]


def ledger_items_in(text):
    """All ledger items in a text, in order: MG-12 or RP-12."""
    found = []
    for i in range(len(text)):
        if text.startswith(("MG-", "RP-"), i) and is_word_edge(text, i):
            end = digits_end(text, i + 3)
            if end > i + 3 and is_word_edge(text, end):
                found.append(text[i:end])
    return found


def first_phrase(text, phrases, whole_words=()):
    """The phrase that comes first in the text, or "" if there is none. Those in `whole_words` count only as whole words."""
    for i in range(len(text)):
        for phrase in phrases + tuple(whole_words):
            if text.startswith(phrase, i):
                if phrase in phrases or is_word_edge(text, i) and is_word_edge(text, i + len(phrase)):
                    return phrase
    return ""


def read_text(path):
    with open(path, encoding="utf-8") as f:
        return f.read()


def write_text(path, text):
    with open(path, "w", encoding="utf-8") as f:
        f.write(text)


def read_json(path):
    return json.loads(read_text(path))


def write_json(path, data):
    write_text(path, json.dumps(data, indent=1, ensure_ascii=False))


def literature_files(name):
    """The files in the literature folder whose name fits; * stands for any text, ? for one character."""
    return sorted(glob.glob(LITERATURE + name))


def start_of(text, allowed):
    """The first characters of a text, up to the first one that is not allowed."""
    return "".join(itertools.takewhile(allowed, text))


def type_name(value):
    return type(value).__name__


def norm_key(k):
    """A work key as it is compared: without outer blanks, in lower case."""
    return (k or "").strip().lower()


def same_work(key):
    """A work key in one form: an arXiv DOI and the plain arXiv id are the same work."""
    return norm_key(key).replace("doi:10.48550/arxiv.", "arxiv:")


def begins(record, field, word):
    """Does this field of a record begin with this word?"""
    return str(record.get(field, "")).lower().startswith(word)


# --- Reviews ----------------------------------------------------------------------------------------------------------

def review_order(path):
    """Sort key for review files. A later review replaces an earlier one, so round10 must come after round9: every number
    after "round" is filled up to four digits."""
    first, *others = path.replace("\\", "/").split("round")
    for part in others:
        digits = start_of(part, str.isdecimal)
        number = "%04d" % int(digits) if digits else ""
        first += "round" + number + part[len(digits):]
    return first


def review_files():
    return sorted(glob.glob(LITERATURE + "review-*.json"), key=review_order)


def load_reviews():
    """The reviews by (reason, work key), the comments by claim, and by claim the contrary works that only a reviewer found."""
    reviews, comments, missed = {}, {}, defaultdict(list)
    for path in review_files():
        page = read_json(path)
        reviewer = page.get("reviewer", os.path.basename(path))
        for link in page.get("links", []):
            reviews[(link.get("reason"), norm_key(link.get("work_key")))] = {**link, "reviewer": reviewer}
        for claim in page.get("claims", []):
            comments[claim.get("id")] = claim.get("comment", "")
        for work in page.get("missed_contrary", []):
            place = (work.get("claim") or work.get("reason") or work.get("claim_reason") or "") if isinstance(work, dict) else ""
            missed[place[:3]].append(work)
    return reviews, comments, missed


def countable(r):
    """The counting rule, as far as the review decides it."""
    if not r:
        return False
    return (begins(r, "identity", "ok") and begins(r, "locator_checked", "yes") and begins(r, "finding_accurate", "yes")
            and str(r.get("verdict", "")).lower() == "supports")


def reviewed_places(entry, file_claims):
    """The places a review of a contrary work speaks about: one reason ("C03-R2") or whole claims ("C03:claim"). When the entry
    names no place, it is the claim in the file's name, if there is only one."""
    reasons = reasons_in(str(entry.get("reason") or ""))
    if reasons:
        return reasons[:1]
    claims = claims_in(str(entry.get("claim") or ""))
    if not claims and len(file_claims) == 1:
        claims = file_claims
    return [f"{claim}:claim" for claim in claims]


def load_contrary_reviews():
    """By (place, work key), the names of the review files that judge this contrary work; see reviewed_places."""
    found = defaultdict(set)
    for path in review_files():
        try:
            page = read_json(path)
        except (OSError, ValueError):
            continue
        name = os.path.basename(path)
        for field in ("contrary_reviews", "contrary_review"):
            entries = page.get(field)
            for entry in entries if isinstance(entries, list) else []:
                if isinstance(entry, dict):
                    for place in reviewed_places(entry, claims_in(name)):
                        found[(place, norm_key(entry.get("work_key")))].add(name)
    return {place_and_work: sorted(names) for place_and_work, names in found.items()}


# --- Answers to the opposing case (the "red team"): a report only, it never changes what counts -----------------------
# An answer has a letter: a rebuttal with evidence, b narrower wording, c stated concession, d dropped or replaced.
# The records were written by many hands, so answers sit at different depths. What is not recognised is listed, not guessed.

ANSWER_LETTERS = ("a", "b", "c", "d")
FIELDS_WITHOUT_ANSWERS = {"answer_codes", "unread_leads", "evidence", "per_reason"}  # not searched
KNOWN_TEXT_FIELDS = {  # text in these fields is a note, not an answer
    "source", "rp", "verdict", "claim_verdict", "applied_by", "date", "merged", "response", "answer", "previous_response",
    "must_answer", "revised_in", "round", "action", "id", "evidence", "superseded_response", "round4", "round4_completion", "round5",
    "round6", "round7", "round8", "finding", "answer_type", "question", "review", "proposed_claim_wording_note"}


def letters_in(value):
    """The answer letters of a text such as "b" or "a + c", sorted; an empty list when it is anything else."""
    letters = [part.strip() for part in value.split("+")] if isinstance(value, str) else []
    return sorted(set(letters)) if all(letter in ANSWER_LETTERS for letter in letters) else []


def letter_before_dash(text):
    """The letter of a text such as "c - conceded (...)", or None."""
    before, _, after = text.partition("-")
    letter = before.strip()
    return letter if letter in ANSWER_LETTERS and before[-1].isspace() and after[:1].isspace() else None


def read_answer(record, place, path, unknown):
    """One answer record in the form of the register."""
    raw, letters = record.get("answer_type"), None
    for field in ("answer_type", "answer"):
        if letters_in(record.get(field)):
            raw, letters = record[field].strip(), letters_in(record[field])
            break
    if letters is None and raw is not None:
        unknown.append(f"{path}: answer_type value {str(raw)[:40]!r}")
    return {**place, "id": str(record.get("id") or path.rsplit(".", 1)[-1]),
            "finding": str(record.get("finding") or record.get("question") or record.get("response") or ""),
            "letters": letters, "raw": raw}


def collect_from_text(field, text, place, answers, unknown, path):
    """A text field of a record: it may be an answer such as "c - conceded"."""
    letter = letter_before_dash(text)
    if letter:
        answers.append({**place, "id": field, "finding": text, "letters": [letter], "raw": letter})
    else:
        unknown.append(f"{path}: string {text[:50]!r}")


def collect_from_record(record, place, answers, unknown, path):
    """The record itself, if it is an answer, and then every answer inside it."""
    if any(field in record for field in ("finding", "answer_type", "question")) or letters_in(record.get("answer")):
        answers.append(read_answer(record, place, path, unknown))
    for field, value in record.items():
        inner = f"{path}.{field}"
        if field in FIELDS_WITHOUT_ANSWERS or is_only_a_reason(field):
            continue
        if isinstance(value, (list, dict)):
            collect_answers(value, place, answers, unknown, inner)
        elif isinstance(value, str) and field not in KNOWN_TEXT_FIELDS:
            collect_from_text(field, value, place, answers, unknown, inner)


def collect_answers(value, place, answers, unknown, path):
    """Add every answer in a record or list to `answers`, and what is not recognised to `unknown`. `path` says where we are."""
    if isinstance(value, dict):
        collect_from_record(value, place, answers, unknown, path)
    elif isinstance(value, list):
        for i, entry in enumerate(value):
            if isinstance(entry, (dict, list)):
                collect_answers(entry, place, answers, unknown, f"{path}[{i}]")
            else:
                unknown.append(f"{path}[{i}]: {type_name(entry)} {str(entry)[:50]!r}")
    elif value is not None:
        unknown.append(f"{path}: {type_name(value)} {str(value)[:50]!r}")


def tally(answers):
    """How many answers have each letter, more than one letter, or none."""
    counts = {"a": 0, "b": 0, "c": 0, "d": 0, "combined": 0, "none": 0, "items": len(answers)}
    for answer in answers:
        letters = answer["letters"] or []
        counts["none"] += not letters
        counts["combined"] += len(letters) > 1
        for letter in letters:
            counts[letter] += 1
    return counts


def list_or_note(value, name, unknown):
    """The value if it is a list. Anything else gives an empty list and, unless it is missing, a note in `unknown`."""
    if isinstance(value, list):
        return value
    if value is not None:
        unknown.append(f"{name}: {type_name(value)}")
    return []


def redteam_side(cid, d, crev):
    """The opposing case of one claim: its contrary works, the tallies of the answers, and what has no answer.
    cid: the claim's name; d: its file; crev: the result of load_contrary_reviews."""
    contrary, answers, unknown = [], [], []

    def add_contrary(level, scope, entries, review_place):
        for entry in entries:
            if not isinstance(entry, dict):
                unknown.append(f"{scope} contrary entry: {type_name(entry)}")
                continue
            key = norm_key(entry.get("work_key"))
            contrary.append({"level": level, "scope": scope, "work_key": key,
                             "title": str(entry.get("title") or entry.get("work_key") or ""),
                             "stance": entry.get("stance"), "review_status": entry.get("review_status"),
                             "reviewed_by": crev.get((review_place, key), [])})

    def add_answers(level, scope, record):
        for field, value in record.items():
            if holds_answers(field):
                kind = "redteam" if field == "redteam_response" else "review"
                place = {"level": level, "scope": scope, "kind": kind, "source": field}
                collect_answers(value, place, answers, unknown, f"{scope}.{field}")

    add_contrary("claim", cid, list_or_note(d.get("claim_contrary"), "claim_contrary", unknown), f"{cid}:claim")
    if isinstance(d.get("contrary"), list):
        add_contrary("claim", cid, d["contrary"], f"{cid}:claim")

    removed = wording = 0
    for group, level in (("reasons", "reason"), ("displaced_reasons", "displaced")):
        for i, reason in enumerate(d.get(group) or []):
            if not isinstance(reason, dict):
                unknown.append(f"{group}[{i}]: {type_name(reason)}")
                continue
            name = str(reason.get("id") or f"{cid}-{group}[{i}]")
            full_names = reasons_in(name)
            entries = list_or_note(reason.get("contrary") or [], f"{name} contrary", unknown)
            add_contrary(level, name, entries, full_names[0] if full_names else name)
            removed += len(list_or_note(reason.get("removed_contrary"), "", []))
            if group == "reasons":
                wording += len(list_or_note(reason.get("wording_log"), "", []))
            add_answers(level, name, reason)
    add_answers("claim", cid, d)
    wording += len(list_or_note(d.get("wording_log"), "wording_log", unknown))

    return {"claim": cid, "contrary": contrary, "removed_contrary": removed,
            "redteam": tally([a for a in answers if a["kind"] == "redteam"]),
            "review": tally([a for a in answers if a["kind"] == "review"]),
            "claim_level_CL": tally([a for a in answers if a["id"].startswith("CL-")]),
            "unanswered": [a for a in answers if not a["letters"]],
            "wording_log": wording, "unknown_shapes": unknown}


def counts_in_words(counts):
    combined = f" (combined {counts['combined']})" if counts["combined"] else ""
    return f"a {counts['a']}, b {counts['b']}, c {counts['c']}, d {counts['d']}{combined}; no answer_type {counts['none']}"


def counts_with_slashes(counts):
    return "/".join(str(counts[name]) for name in ("a", "b", "c", "d", "none"))


def table_cell(text):
    """The whole text on one line, without the character that ends a table cell."""
    return " ".join(str(text).replace("|", "/").split())


def redteam_table(sides):
    """The short table for counterarguments.md, one row for each claim."""
    lines = ["", "## Red-team side (per claim; generated, report only, see redteam-register.md)", "",
             "| Claim | Contrary (claim/reason/displaced) | Reviewed by a review file | Red-team a/b/c/d/none "
             "| Review a/b/c/d/none | CL- a/b/c/d/none | Wording log |",
             "|---|---|---|---|---|---|---|"]
    for side in sides:
        levels = Counter(work["level"] for work in side["contrary"])
        reviewed = sum(1 for work in side["contrary"] if work["reviewed_by"])
        lines.append(f"| {side['claim']} | {len(side['contrary'])} ({levels['claim']}/{levels['reason']}/{levels['displaced']}) "
                     f"| {reviewed} | {counts_with_slashes(side['redteam'])} | {counts_with_slashes(side['review'])} "
                     f"| {counts_with_slashes(side['claim_level_CL'])} | {side['wording_log']} |")
    return lines


def redteam_section(side):
    """The section of one claim in redteam-register.md."""
    contrary = side["contrary"]
    levels = Counter(work["level"] for work in contrary)
    reviewed = sum(1 for work in contrary if work["reviewed_by"])
    lines = [f"## {side['claim']}", "",
             f"- Contrary entries: {len(contrary)} (claim {levels['claim']}, reason {levels['reason']}, displaced "
             f"{levels['displaced']}); named in a review file: {reviewed}; removed_contrary: {side['removed_contrary']}",
             f"- Red-team answers ({side['redteam']['items']} items): {counts_in_words(side['redteam'])}",
             f"- Review-response answers ({side['review']['items']} items): {counts_in_words(side['review'])}",
             f"- Claim-level CL- items ({side['claim_level_CL']['items']}): {counts_in_words(side['claim_level_CL'])}",
             f"- wording_log entries: {side['wording_log']}", ""]
    if contrary:
        lines += ["| Level | Scope | Work | Stance | review_status | Reviewed by |", "|---|---|---|---|---|---|"]
        lines += [f"| {work['level']} | {work['scope']} | {table_cell(work['title'])} ({work['work_key']}) "
                  f"| {work['stance'] or '-'} | {table_cell(work['review_status'] or '-')} "
                  f"| {', '.join(work['reviewed_by']) or 'none'} |" for work in contrary] + [""]
    if side["unanswered"]:
        lines += ["Findings without an answer type:"]
        lines += [f"- {a['source']} {a['scope']} {a['id']}: {' '.join(a['finding'].split())}" for a in side["unanswered"]] + [""]
    if side["unknown_shapes"]:
        lines += ["Unrecognised shapes (listed, not counted):"] + [f"- {shape}" for shape in side["unknown_shapes"]] + [""]
    return lines


def write_redteam_register(sides):
    lines = ["# Red-team register (generated by tools/integrate.py; report only, never counted)", "",
             "Per claim: contrary entries (claim_contrary, reasons[].contrary, displaced_reasons[].contrary) with stance, "
             "review_status and the review files whose contrary_reviews name the entry; answer-type tallies "
             "(a rebuttal with verified evidence, b narrower wording, c stated concession, d drop or replace) over "
             "redteam_response and review-response structures, claim-level CL- items separately; findings without an "
             "answer type; wording_log entries; and any response shape the tool does not recognise.", ""]
    for side in sides:
        lines += redteam_section(side)
    write_text("redteam-register.md", "\n".join(lines))
    write_json("redteam-register.json", {"schema": "midigenesis.paper.redteam.v1",
                                         "note": "report only; not part of the counting rule", "claims": sides})


# --- Checks of the records: each returns the problems it finds as text ------------------------------------------------

def link_problems(link):
    """Fields of one link that a reader must be able to rely on (RP-735)."""
    problems = []
    if not isinstance(link.get("music_domain"), bool):
        problems.append("music_domain is not true or false")
    version = norm_key(str(link.get("version") or ""))
    source = str(link.get("cache_source_url") or link.get("source_url") or "").lower()
    if not version:
        problems.append("no version stated")
    elif "arxiv" in source and "arxiv" not in version and not version.startswith("preprint"):
        problems.append("read in an arXiv copy, but the version does not say so")
    return problems


def proposed_verdict(label):
    """The verdict that a worker's own label asks for, read from its first word; "other" when it asks for none."""
    first_word = start_of(str(label).strip().lower(), lambda character: character in string.ascii_lowercase)
    return {"supports": "supports", "include": "supports", "partial": "partial"}.get(first_word, "other")


def review_problems(link, review):
    """Where a link and its review disagree (RP-627, RP-388)."""
    problems = []
    label, verdict = link.get("verdict_proposed"), review.get("verdict")
    if label and proposed_verdict(label) != verdict:
        problems.append(f'proposed as "{label}", the review says {verdict or "nothing"}')
    if not (link.get("source_url") or link.get("cache_source_url")):
        problems.append("no source_url")
    if link.get("directness") not in DIRECTNESS:
        problems.append(f"directness is {link.get('directness')!r}")
    elif review.get("directness") not in (link["directness"], None):
        problems.append(f"directness is {link['directness']}, the review says {review['directness']}")
    return problems


def why_not_counted(link, review):
    """The parts of the counting rule that a link does not meet, in words (RP-388)."""
    parts = [(begins(review, "identity", "ok"), "identity not confirmed"),
             (begins(review, "locator_checked", "yes"), "place not checked in an archived copy"),
             (begins(review, "finding_accurate", "yes"), "finding not judged fully accurate"),
             (link.get("access") == "full_text", "full text not read")]
    return "; ".join(text for met, text in parts if not met) or "listed twice, or no recorded source and file hash"


def contrary_problems(entries):
    """Faults of one contrary list: a work listed twice, a status or directness outside its codes, an own experiment."""
    times = Counter(same_work(entry.get("work_key")) for entry in entries)
    problems = [f"{key}: listed {n} times" for key, n in times.items() if n > 1]
    for entry in entries:
        key = norm_key(entry.get("work_key"))
        if entry.get("review_status") not in STATUS_CODES:
            problems.append(f"{key}: review_status is {entry.get('review_status')!r}")
        if entry.get("directness") not in (*DIRECTNESS, None):
            problems.append(f"{key}: directness is {entry['directness']!r}")
        if key.startswith(("midigenesis:", "paper x")):
            problems.append(f"{key}: an experiment of this project is not literature")
    return problems


def reversal_problems(rows):
    """Screening rows that change the last decision on a work for one reason without naming that row in "supersedes",
    and rows that name another row than that one (RP-388)."""
    problems, last = [], {}
    for row in rows:
        work_and_reason = (same_work(row["work_key"]), row["claim_reason"])
        old, given, expected = last.get(work_and_reason), row.get("supersedes") or "", ""
        if old and old["decision"] != row["decision"]:
            expected = f"{old['work_key']} {old['stage']} {old['decision']}"
        if given != expected:
            problems.append(f"{row['claim_reason']} {row['work_key']} {row['stage']} {row['decision']}: supersedes is "
                            f"\"{given}\", expected \"{expected}\"")
        last[work_and_reason] = row
    return problems


def screening_contradictions(tables, links):
    """Rows of the opposing case's screening tables that call a work irrelevant to a reason that has it as evidence. The
    tables are (claim, rows); a row may name its reason as "R1" or "C01-R1" (RP-649)."""
    evidence = {(link["reason"], same_work(link["work_key"])) for link in links}
    problems = []
    for claim, rows in tables:
        for number, row in enumerate(rows, 2):  # row 1 of the file is its heading
            for reason in screened_reasons_in(row["reason"]):
                full = reason if reason.startswith("C") else f"{claim}-{reason}"
                if row["stance"] == "irrelevant" and (full, same_work(row["work_key"])) in evidence:
                    problems.append(f"screening-redteam-{claim}.csv row {number}: {row['work_key']} is evidence for {full}")
    return problems


def loose_key(k):
    """A work key in the loosest form: no doi.org address, no "doi:", an arXiv DOI as "arxiv:", no arXiv version."""
    k = norm_key(k).removeprefix("https://doi.org/").removeprefix("doi:").replace("10.48550/arxiv.", "arxiv:")
    if k.startswith("arxiv:") and "v" in k:
        number, _, version = k.rpartition("v")
        k = number if version.isdigit() else k
    return k


def title_letters(title):
    """A title in the form it is compared: only its lower-case letters and digits."""
    return "".join(c for c in (title or "").lower() if c in string.ascii_lowercase + string.digits)


def irrelevant_evidence(tables, register):
    """The wider form of screening_contradictions (RP-649, from R187): all screening tables of the opposing case (also
    -R2, -R3 and -R3R4), a work matched by its key with or without "doi:" or by its title. The tables are (file name,
    claim, rows); the register is evidence-register.json. Returns one line per row found."""
    titles = {loose_key(w["work_key"]): title_letters(w.get("title")) for w in register["works"]}
    for w in register["works"]:
        for field, prefix in (("doi", ""), ("arxiv", "arxiv:")):
            if w.get(field):
                titles.setdefault(loose_key(prefix + w[field]), title_letters(w.get("title")))
    by_key, by_title = {}, {}
    for link in register["links"]:
        k = loose_key(link["work_key"])
        by_key[(link["reason"], k)] = link["work_key"]
        t = titles.get(k)
        if t and len(t) > 15:  # a short title could match another work
            by_title[(link["reason"], t)] = link["work_key"]
    found = []
    for name, claim, rows in tables:
        for number, row in enumerate(rows, 2):  # row 1 of the file is its heading
            if row["stance"] != "irrelevant":
                continue
            for reason in screened_reasons_in(row["reason"]):
                full = reason if reason.startswith("C") else f"{claim}-{reason}"
                hit = by_key.get((full, loose_key(row["work_key"]))) or by_title.get((full, title_letters(row["title"])))
                if hit:
                    found.append(f"{name} row {number}: {row['work_key']} | {row['title'][:60]} | evidence for {full} as "
                                 f"{hit} | {row['decision']} | {row['exclusion_reason']}")
    return found


def all_opposing_screening():
    """Every screening table of the opposing case, -R2, -R3 and -R3R4 included, as (file name, claim, rows)."""
    tables = []
    for path in literature_files("screening-redteam-C*.csv"):
        name = os.path.basename(path)
        with open(path, encoding="utf-8", newline="") as f:
            tables.append((name, name.removeprefix("screening-redteam-")[:3], list(csv.DictReader(f))))
    return tables


def check_irrelevant_evidence():
    """Print the rows found by irrelevant_evidence on the current tables and register; returns their count."""
    found = irrelevant_evidence(all_opposing_screening(), read_json("evidence-register.json"))
    print("\n".join(found + [f"found {len(found)}"]))
    return len(found)


def no_longer_counted(old_links, links):
    """Links that counted in the last build and do not count now, as (reason, work)."""
    def counted(some):
        return {(link["reason"], link["work_key"]) for link in some if link["counted"]}
    return sorted(counted(old_links) - counted(links))


def lost_references(old, new):
    """Keys of the bibliography entries that are in the text `old` and not in `new` (RP-780: 11 were typed into the page)."""
    return sorted(set(bibliography_keys(old)) - set(bibliography_keys(new)))


def author_names(text):
    """Author names for comparison: lower case, without "et al." """
    names = {name.strip().lower() for name in (text or "").replace(" and ", ";").split(";")}
    return names - {"", "et al.", "et al"}


def shared_authors(counted, works):
    """Pairs of different counted works of one reason that share an author's exact name: (reason, work, work, names)."""
    pairs = []
    for a, b in itertools.combinations(sorted(counted, key=lambda link: (link["reason"], link["work_key"])), 2):
        if a["reason"] == b["reason"] and a["work_key"] != b["work_key"]:
            both = author_names(works[a["work_key"]].get("authors")) & author_names(works[b["work_key"]].get("authors"))
            if both:
                pairs.append((a["reason"], a["work_key"], b["work_key"], sorted(both)))
    return pairs


# --- Do the papers say the same as the ledgers? -----------------------------------------------------------------------

def without_quoted_lines(text):
    """Drop the lines that start with ">"."""
    return "\n".join(line for line in text.split("\n") if not line.startswith(">"))


def joined_lines(text):
    """The text as a list of lines, where a line that only continues the one before is joined to it. An empty line, a table row,
    a heading and a list item start a new line."""
    joined = []
    for line in text.split("\n"):
        if joined and line and line[0] not in "|#*-":
            joined[-1] += " " + line
        else:
            joined.append(line)
    return joined


def status_problems(text, states):
    """Sentences of a paper that call an item open although its ledger says done, or the other way round (RP-627). Quoted
    lines and everything after a "Merged from" heading are dated records and are left out."""
    text = without_quoted_lines(text.split("\n## Merged from ")[0])
    problems = []
    for sentence in [part for line in joined_lines(text) for part in sentences_of(line)]:
        says_open, says_done = first_phrase(sentence, SAYS_OPEN, SAYS_OPEN_WORDS), first_phrase(sentence, SAYS_DONE)
        for item in sorted(set(ledger_items_in(sentence))):
            state = states.get(item)
            if (says_open and state in ("pass", "done")) or (says_done and state in ("pending", "blocked", "in_progress")):
                problems.append(f'{item} is {state} in its ledger, the text says "{says_open or says_done}": '
                                f"{sentence.strip()[:160]}")
    return problems


def check_papers(engineering_ledger):
    """Print the status problems of all papers. Reads the two ledgers and the papers, writes nothing; returns the count."""
    states = {}
    for path in (engineering_ledger, "ledger.json"):
        for item in read_json(path)["features"]:
            states[item["id"]] = item.get("state") or item.get("status")
    problems = [f"{name}: {problem}" for name in PAPERS for problem in status_problems(read_text(name), states)]
    print("\n".join(problems + [f"paper status check: {len(problems)} problems, {len(states)} ledger items"]))
    return len(problems)


# --- Claims, reasons and links ----------------------------------------------------------------------------------------

def build_link(claim, reason, link, review, already_counted):
    """One link with its review, in the form of the register, and whether it counts."""
    key = norm_key(link.get("work_key"))
    source = link.get("source_url") or link.get("cache_source_url")
    # A link that was added or changed later (revision 3 or higher) must also say where its copy came from and give its file hash.
    origin_known = (link.get("revision") or 0) < 3 or bool(source and link.get("cache_sha256"))
    counted = countable(review) and link.get("access") == "full_text" and same_work(key) not in already_counted and origin_known
    return {"claim": claim, "reason": reason, "work_key": key, "locator": link.get("locator"),
            "finding": link.get("finding"), "entailment": link.get("entailment"), "context": link.get("context"),
            "limitations": link.get("limitations"), "directness_worker": link.get("directness"),
            "counterevidence": link.get("counterevidence"), "access": link.get("access"),
            "cache_sha256": link.get("cache_sha256"), "source_url": source,
            "revision": link.get("revision"), "provenance_ok": origin_known,
            "review": {field: review.get(field) for field in ("reviewer", "identity", "locator_checked", "finding_accurate",
                                                              "verdict", "directness", "notes")},
            "counted": counted}


def build_reason(claim, reason, reviews):
    """One reason with its links. It needs two counted links, or it is blocked."""
    links, already_counted = [], set()
    for source_link in reason.get("links", []):
        review = reviews.get((reason["id"], norm_key(source_link.get("work_key")))) or {}
        link = build_link(claim, reason["id"], source_link, review, already_counted)
        links.append(link)
        if link["counted"]:
            already_counted.add(same_work(link["work_key"]))
    return {"id": reason["id"], "text": reason.get("text"), "revised_text": reason.get("revised_text"),
            "status": reason.get("status"), "argument_note": reason.get("argument_note", ""),
            "no_direct_search": reason.get("no_direct_search", ""), "contrary": reason.get("contrary", []), "links": links,
            "countable": len(already_counted), "gate": "ok" if len(already_counted) >= 2 else "blocked"}


def build_claim(claim, page, reviews):
    return {"id": claim, "claim_text": page.get("claim_text"), "revised_claim": page.get("revised_claim"),
            "counterargument": page.get("counterargument"),
            "reasons": [build_reason(claim, reason, reviews) for reason in page.get("reasons", [])]}


def contrary_faults(claim, page):
    """The faults of all contrary lists of a claim: its own, those of its reasons and those of replaced reasons."""
    lists = [(claim, page.get("claim_contrary"))]
    for reason in page.get("reasons", []) + (page.get("displaced_reasons") or []):
        lists.append((reason.get("id") or f"{claim} replaced reason", reason.get("contrary")))
    return [f"{place} {problem}" for place, entries in lists for problem in contrary_problems(entries or [])]


def all_source_links(pages):
    """Every link of the claim files as (reason, work key, link)."""
    return [(reason["id"], norm_key(link.get("work_key")), link)
            for page in pages.values() for reason in page.get("reasons", []) for link in reason.get("links", [])]


def collect_works(source_links):
    """The works by key, as the first link to each describes them."""
    works = {}
    for _, key, link in source_links:
        works.setdefault(key, {field: link.get(field) for field in ("work_key", "title", "authors", "year", "venue", "doi",
                                                                    "arxiv", "openalex", "url", "version")})
    return works


def directness_of(link):
    """What the reviewer says, or else what the worker says."""
    return link["review"].get("directness") or link["directness_worker"]


# --- Bibliography -----------------------------------------------------------------------------------------------------

def plain_letters(text):
    """Only the letters A to Z of a text, large or small."""
    return "".join(character for character in text if character in string.ascii_letters)


def bibkey(work):
    """A reference key such as Lee2024music: the first author's last name, the year and the first word of the title."""
    first_author = (work.get("authors") or "Anon").split(";")[0].split(",")[0]
    name = plain_letters(first_author.split(" ")[-1]) or "Anon"
    word = plain_letters((work.get("title") or "x").split(" ")[0]).lower()
    return f"{name}{work.get('year', '')}{word}"


def reference_keys(works, used):
    """A different reference key for each used work: an x is added until the key is new."""
    keys = {}
    for work in sorted(used):
        key = bibkey(works[work])
        while key in keys.values():
            key += "x"
        keys[work] = key
    return keys


def entry_type(work):
    """The type of a bibliography entry, and the field that names where the work appeared."""
    venue = (work.get("venue") or "").lower()
    if work.get("version") == "preprint" or "arxiv" in venue:
        return "misc", "howpublished"
    words = "".join(letter if letter.isalpha() else " " for letter in venue).split()  # whole words: "chi" is not in "machine"
    if any(word in words for word in ("proc", "proceedings", "conference", "ismir", "acl", "neurips", "icml", "iclr", "symposium",
                                      "workshop", "chi", "emnlp", "naacl")):
        return "inproceedings", "booktitle"
    return "article", "journal"


def bibtex(work, key):
    """One bibliography entry; empty fields are left out."""
    kind, venue_field = entry_type(work)
    authors = " and ".join(name.strip() for name in (work.get("authors") or "").split(";") if name.strip())
    venue = work.get("venue") or ("preprint" if kind == "misc" else "")
    fields = [("title", work.get("title")), ("author", authors), ("year", work.get("year")), (venue_field, venue),
              ("doi", work.get("doi")), ("eprint", work.get("arxiv")), ("archivePrefix", "arXiv" if work.get("arxiv") else ""),
              ("url", work.get("url"))]
    body = ",\n".join(f"  {name} = {{{value}}}" for name, value in fields if value)
    return f"@{kind}{{{key},\n{body}\n}}\n"


def bibliography_text(works, keys):
    """The entries of the used works, then the ones written by hand. Stops when an entry of the present page would be lost."""
    text = "".join(bibtex(works[work], keys[work]) + "\n" for work in sorted(keys, key=keys.get))
    text += read_text("bibliography-extra.bib")
    lost = lost_references(read_text("bibliography.bib"), text)
    if lost:
        sys.exit("nothing written: bibliography.bib holds references that the rebuild would drop; copy them to "
                 "bibliography-extra.bib or remove them by hand: " + ", ".join(lost))
    return text


# --- Registers and tables ---------------------------------------------------------------------------------------------

def write_register(works, links, keys):
    write_json("evidence-register.json", {
        "schema": "midigenesis.paper.evidence.v1", "status": "integrated",
        "works": [{**works[work], "bibkey": keys.get(work), "cited_by_counted_link": work in keys} for work in sorted(works)],
        "links": links,
        "verifiedLinks": sum(1 for link in links if link["counted"]),
        "target": {"claims": 20, "reasonsPerClaim": [3, 5], "worksPerReason": [2, 3]}})


def write_table(path, rows):
    with open(path, "w", newline="", encoding="utf-8") as f:
        csv.writer(f).writerows(rows)


def write_matrix(links, keys):
    heading = ["claim", "reason", "work_key", "bibkey", "locator", "directness", "reviewer", "verdict", "counted"]
    write_table("claim-evidence-matrix.csv", [heading] + [
        [link["claim"], link["reason"], link["work_key"], keys.get(link["work_key"], ""), link["locator"], directness_of(link),
         link["review"].get("reviewer"), link["review"].get("verdict"), link["counted"]] for link in links])


def write_search_log():
    """All search logs in one file; each line gets the name of the file it came from."""
    with open("search-log.jsonl", "w", encoding="utf-8") as out:
        for path in literature_files("search-log-C*.jsonl"):
            for line in read_text(path).split("\n"):
                if line.strip():
                    out.write(json.dumps({**json.loads(line), "file": os.path.basename(path)}, ensure_ascii=False) + "\n")


def write_screening():
    """All screening tables in one, with the heading of the first; returns the rows as records."""
    heading, rows = None, []
    for path in literature_files("screening-C*.csv"):
        with open(path, encoding="utf-8") as f:
            table = list(csv.reader(f))
        if table:
            heading = heading or table[0] + ["file"]
            rows += [row + [os.path.basename(path)] for row in table[1:]]
    write_table("screening.csv", ([heading] if heading else []) + rows)
    return [dict(zip(heading, row)) for row in rows]


def opposing_screening():
    """The screening tables of the opposing case, as (claim, rows)."""
    tables = []
    for path in literature_files("screening-redteam-C??.csv"):
        claim = os.path.basename(path).removeprefix("screening-redteam-").removesuffix(".csv")
        with open(path, encoding="utf-8", newline="") as f:
            tables.append((claim, list(csv.DictReader(f))))
    return tables


# --- Pages for readers ------------------------------------------------------------------------------------------------

def counterargument_lines(claims, comments, missed):
    """The first part of counterarguments.md: for each claim the case against it."""
    lines = ["# Counterargument register (integrated from workers and independent reviews)", ""]
    for claim in claims:
        lines += [f"## {claim['id']}", f"- **Strongest counterargument:** {claim['counterargument']}"]
        if comments.get(claim["id"]):
            lines.append(f"- **Reviewer:** {comments[claim['id']]}")
        for reason in claim["reasons"]:
            for work in reason["contrary"]:
                lines.append(f"- {reason['id']} contrary: {work.get('title') or work.get('work_key')} ({work.get('locator', '')}): "
                             f"{work.get('finding', '')} Bearing: {work.get('bearing', '')}")
        for work in missed.get(claim["id"], []):
            lines.append(f"- Missed by worker (reviewer): {json.dumps(work, ensure_ascii=False)}")
        lines.append("")
    return lines


def search_text(record, claim):
    """A "no direct study" search record as sentences; a record that is already text is returned as it is (RP-486)."""
    if isinstance(record, str):
        return record
    queries = "; ".join(f'{q["source"]} "{q["query"]}" on {q["date"]} ({q["examined"]} of {q["returned"]} results examined)'
                        for q in record["queries"])
    return (f"Looked for: {record['scope']}. Queries: {queries}. Conclusion: {record['conclusion']} "
            f"(full record: evidence/literature/{claim}.json)")


def outline_reason(claim, reason, keys):
    """The section of one reason in the outline: its text, the counted links, then the others."""
    original, revised = reason["text"], reason["revised_text"]
    if revised == "same":
        revised = None
    lines = [f"### {reason['id']} ({reason['status']}; {reason['countable']} verified; {reason['gate'].upper()})",
             f"{revised or original}"]
    if revised and revised != original:
        lines.append(f"*Original:* {original}")
    for number, link in enumerate([link for link in reason["links"] if link["counted"]], 1):
        lines.append(f"- E{number}: [{keys[link['work_key']]}] {link['locator']}: {link['finding']} ({directness_of(link)})")
    for link in reason["links"]:
        if not link["counted"]:
            why = "" if link["provenance_ok"] else "no recorded PDF source/hash; "
            lines.append(f"- not counted: {link['work_key']} ({why}review: {link['review'].get('verdict') or 'none'}; "
                         f"{(link['review'].get('notes') or '')[:160]})")
    if reason["argument_note"]:
        lines.append(f"*Argument:* {reason['argument_note']}")
    if reason["no_direct_search"]:
        lines.append(f"*No direct study found after:* {search_text(reason['no_direct_search'], claim)}")
    return lines + [""]


def outline_lines(claims, keys):
    """The page assertionoutline.md. `claims` has None for a claim without a file."""
    lines = ["# Assertion outline (integrated)", "",
             "Generated by tools/integrate.py from evidence/literature/C##.json and the independent reviews. A reason's evidence lists only "
             "links an independent reviewer verified (identity, locator, accurate finding, supports). Reasons with fewer "
             "than 2 such links are marked BLOCKED. Original hypothesis texts are kept where a reason was narrowed or "
             "replaced. Repository experiments never appear here (see experiments.md).", ""]
    for name, claim in claims.items():
        if claim is None:
            lines += [f"## {name}", "", "MISSING worker output.", ""]
            continue
        lines += [f"## {name}", "", f"**Claim (revised):** {claim['revised_claim'] or claim['claim_text']}", "",
                  f"*Original:* {claim['claim_text']}", ""]
        for reason in claim["reasons"]:
            lines += outline_reason(name, reason, keys)
        lines += [f"Counterargument: {claim['counterargument']}", ""]
    return lines


# --- Validation report ------------------------------------------------------------------------------------------------

def report_counts(claims, reasons, links):
    """The first part of the report; the build also prints it."""
    counted = [link for link in links if link["counted"]]
    enough = sum(1 for reason in reasons if reason["gate"] == "ok")
    counted_twice = len(counted) - len({(link["reason"], same_work(link["work_key"])) for link in counted})
    per_claim = ", ".join(f"{name} {len(claim['reasons']) if claim else 0}" for name, claim in claims.items())
    return ["# Validation report (RP-027 evidence audit, generated)", "",
            f"- Claims with worker output: {sum(1 for claim in claims.values() if claim)} of 20",
            f"- Reasons: {len(reasons)} (target 80; bounds 60-100); per claim: {per_claim}",
            f"- Reasons with >=2 verified links: {enough}; blocked: {len(reasons) - enough}",
            f"- Links proposed: {len(links)}; verified and counted: {len(counted)} (target 240; bounds 120-300)",
            f"- Unique works cited by counted links: {len({link['work_key'] for link in counted})}",
            f"- Links without any review: {sum(1 for link in links if not link['review'].get('verdict'))}",
            f"- Indirect counted links: {sum(1 for link in counted if directness_of(link) == 'indirect')}",
            f"- Duplicate study within a reason (counted twice): {counted_twice}", "",
            "## Blocked reasons", ""]


def report_list(title, problems):
    return ["", f"## {title} ({len(problems)})", ""] + [f"- {problem}" for problem in problems]


def report_shared_authors(pairs, keys):
    reasons = {reason for reason, _, _, _ in pairs}
    return ["", f"## Counted works of one reason that share an author ({len(pairs)} pairs in {len(reasons)} reasons)", "",
            "Exact names only: a spelling variant is missed, and two people may have the same name. Report only.", ""] + [
            f"- {reason}: {keys[a]}, {keys[b]} ({', '.join(names)})" for reason, a, b, names in pairs]


def report_reused_works(counted, keys):
    reasons_of = defaultdict(set)
    for link in counted:
        reasons_of[link["work_key"]].add(link["reason"])
    most_used_first = sorted(reasons_of.items(), key=lambda work_and_reasons: -len(work_and_reasons[1]))
    return ["", "## Reused works (cited under more than one reason)", ""] + [
        f"- {keys[work]}: {', '.join(sorted(reasons))}" for work, reasons in most_used_first if len(reasons) > 1]


# --- The build --------------------------------------------------------------------------------------------------------

def stop_if_links_are_lost(links):
    lost = no_longer_counted(read_json("evidence-register.json")["links"], links)
    if lost and "--accept-lost" not in sys.argv:
        sys.exit("nothing written: these links counted at the last build and do not count now; mend the record, or run "
                 "again with --accept-lost: " + ", ".join(" ".join(one) for one in lost))


def main():
    # Read the records.
    reviews, comments, missed = load_reviews()
    contrary_reviews = load_contrary_reviews()
    pages = {claim: read_json(f"{LITERATURE}{claim}.json") for claim in CLAIMS if os.path.exists(f"{LITERATURE}{claim}.json")}
    source_links = all_source_links(pages)
    works = collect_works(source_links)

    # Decide what counts.
    sides = [redteam_side(claim, page, contrary_reviews) for claim, page in pages.items()]
    claims = {claim: build_claim(claim, pages[claim], reviews) if claim in pages else None for claim in CLAIMS}
    present = [claim for claim in claims.values() if claim]
    reasons = [reason for claim in present for reason in claim["reasons"]]
    links = [link for reason in reasons for link in reason["links"]]
    counted = [link for link in links if link["counted"]]
    keys = reference_keys(works, {link["work_key"] for link in counted})

    # Look for faults in the records.
    field_problems = [f"{reason} {key}: {problem}" for reason, key, link in source_links for problem in link_problems(link)]
    disagreements = [f"{reason} {key}: {problem}" for reason, key, link in source_links
                     for problem in review_problems(link, reviews.get((reason, key)) or {})]
    faults_of_lists = [fault for claim, page in pages.items() for fault in contrary_faults(claim, page)]
    uncounted = [f"{link['reason']} {link['work_key']}: {why_not_counted(link, link['review'])}"
                 for link in links if link["review"].get("verdict") == "supports" and not link["counted"]]

    unplaced = [json.dumps(work, ensure_ascii=False) for place, works_missed in missed.items() if place not in pages
                for work in works_missed]

    # Write the pages; both refusals come before the first page.
    stop_if_links_are_lost(links)
    bibliography = bibliography_text(works, keys)
    write_register(works, links, keys)
    write_matrix(links, keys)
    write_text("bibliography.bib", bibliography)
    write_search_log()
    reversals = reversal_problems(write_screening())
    contradictions = irrelevant_evidence(all_opposing_screening(), read_json("evidence-register.json"))  # RP-649, wider
    counterarguments = counterargument_lines(present, comments, missed) + redteam_table(sides)
    write_redteam_register(sides)
    write_text("counterarguments.md", "\n".join(counterarguments))
    write_text("assertionoutline.md", "\n".join(outline_lines(claims, keys)))

    report = report_counts(claims, reasons, links)
    report += [f"- {reason['id']}: {reason['countable']} verified" for reason in reasons if reason["gate"] != "ok"]
    report += report_list("Link fields that are missing or not usable", field_problems)
    report += report_list("Links whose review supports the reason, but that do not count", uncounted)
    report += report_list("Links whose record and review disagree, or without a source address", disagreements)
    report += report_list("Faults in the lists of contrary works", faults_of_lists)
    report += report_list("Screening decisions changed without a right \"supersedes\" entry", reversals)
    report += report_list("Evidence works that a screening table calls irrelevant to the same reason", contradictions)
    report += report_list("Works missed by a worker, in no claim's list because the reviewer named no claim", unplaced)
    report += report_shared_authors(shared_authors(counted, works), keys)
    report += report_reused_works(counted, keys)
    write_text("validation-report.md", "\n".join(report) + "\n")
    print("\n".join(report[:12]))  # the counts

    if any("music_domain" in problem for problem in field_problems):
        sys.exit("integrate: a music_domain value is not true or false, see validation-report.md")
    check_papers(ENGINEERING_LEDGER)


if __name__ == "__main__":
    if sys.argv[1:2] == ["--check-papers"]:
        ledger = sys.argv[2] if len(sys.argv) > 2 else ENGINEERING_LEDGER
        problems = check_papers(ledger)
        problems += check_irrelevant_evidence()
        sys.exit(1 if problems else 0)
    main()
