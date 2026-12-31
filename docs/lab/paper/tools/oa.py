"""RP-179/RP-180 metered OpenAlex client (research tool, standard library only).

usage (run from docs/lab/paper; --pass review2 selects the RP-180 log and caps, default is the RP-179 pass):
  python -I tools/oa.py [--pass review2] --who <name> batch <field> <v1|v2|...>   (N <= 50, health fields)
  python -I tools/oa.py --who <name> search "<query>" [--filter F] [--per-page N] [--abstract]
  python -I tools/oa.py --who <name> cites <W-id> [--sort publication_date:desc] [--per-page N] [--page P] [--abstract]
  python -I tools/oa.py --who <name> get <W-id | doi:10.x/y> [--abstract]
  python -I tools/oa.py budget
  python -I tools/oa.py selftest

Budget rules (specs/rp-179-peer-review-panel): pass cap 0.60 USD, per caller 0.10 USD (lead and verifiers share one
0.10 USD allowance), floor 0.03 USD of the daily key budget left unspent. RP-180 (--pass review2,
specs/rp-180-review-wave-fact-audit): log archive/review-wave2/oa-calls.jsonl, pass cap 0.80 USD, referees cc|pl|rse|law|daw 0.10
USD each, everyone else (data build, lead, verifiers) shares 0.30 USD, same floor. Costs come from the X-RateLimit-Cost-USD
response header. The key is read from the owner's key file at call time and sent only as a bearer header; it is never
printed, logged or put in a URL. Exit codes: 0 ok, 2 refused before sending, 3 HTTP, network or unreadable reply.
Refused before sending, besides the budget rules: an empty or missing key file (a call without a key is never made),
10 minutes after an HTTP 429 reply, and more than 50 results per page. A reply that cannot be read is still booked.
"""
import calendar
import io
import json
import os
import sys
import tempfile
import time
import urllib.error
import urllib.parse
import urllib.request

KEY_FILE = "C:/GIT/MidiGenesis/openalex_key"
LOG = os.path.join("archive", "review-wave1", "oa-calls.jsonl")
PASS_CAP = 0.60
CALLER_CAP = 0.10
FLOOR = 0.03
REVIEWERS = {"mir", "agents", "hci", "stats", "systems", "ethics"}
SHARED_CAP = 0.10
SHARED = "lead+verifiers"
WAIT_AFTER_429 = 600  # seconds
MAX_PER_PAGE = 50
PASSES = {
    "review1": {"LOG": os.path.join("archive", "review-wave1", "oa-calls.jsonl"), "PASS_CAP": 0.60, "CALLER_CAP": 0.10,
                "REVIEWERS": {"mir", "agents", "hci", "stats", "systems", "ethics"}, "SHARED_CAP": 0.10,
                "SHARED": "lead+verifiers"},
    "review2": {"LOG": os.path.join("archive", "review-wave2", "oa-calls.jsonl"), "PASS_CAP": 0.80, "CALLER_CAP": 0.10,
                "REVIEWERS": {"cc", "pl", "rse", "law", "daw"}, "SHARED_CAP": 0.30, "SHARED": "lead+data+verifiers"},
}
HEALTH = ",is_retracted,publication_date,locations"
BASE = "https://api.openalex.org"
SELECT = "id,doi,title,publication_year,primary_location,type,cited_by_count,open_access,authorships,ids"


def today():
    return time.strftime("%Y-%m-%d", time.gmtime())


def configure(name):
    """Select a pass: sets the log path and caps used by every function below."""
    g = globals()
    for k, v in PASSES[name].items():
        g[k] = v


def bucket(who):
    return who if who in REVIEWERS else SHARED


def cap_for(b):
    return CALLER_CAP if b in REVIEWERS else SHARED_CAP


def read_log(path=None):
    path = path or LOG
    rows = []
    if os.path.exists(path):
        with open(path, encoding="utf-8") as f:
            for line in f:
                line = line.strip()
                if line:
                    rows.append(json.loads(line))
    return rows


def totals(rows):
    pass_total, per = 0.0, {}
    last_remaining = None
    for r in rows:
        c = float(r.get("cost_usd") or 0)
        pass_total += c
        b = bucket(r.get("reviewer", ""))
        per[b] = per.get(b, 0.0) + c
        # the daily budget resets at midnight UTC: only a reading from the current UTC day limits the next call
        if r.get("remaining_usd") is not None and str(r.get("ts", ""))[:10] == today():
            last_remaining = float(r["remaining_usd"])
    return pass_total, per, last_remaining


def refusal(rows, who, expected_cost):
    """Reason string when a call of expected_cost must be refused, else None."""
    if expected_cost <= 0:
        return None
    pass_total, per, remaining = totals(rows)
    if pass_total + expected_cost > PASS_CAP + 1e-9:
        return "pass_cap"
    if per.get(bucket(who), 0.0) + expected_cost > cap_for(bucket(who)) + 1e-9:
        return "reviewer_cap"
    if remaining is not None and remaining - expected_cost < FLOOR - 1e-9:
        return "floor"
    return None


def refusal_before_sending(rows, params, secret, now):
    """Reason to refuse any call, paid or free, else None."""
    if not secret:
        return "no_key"
    size = str(params.get("per-page", "1"))
    if not size.isdecimal() or not 1 <= int(size) <= MAX_PER_PAGE:
        return "per_page"
    sent = [x for x in rows if x.get("status") != "refused"]
    if sent and sent[-1].get("status") == 429:
        if now - calendar.timegm(time.strptime(sent[-1]["ts"], "%Y-%m-%dT%H:%M:%SZ")) < WAIT_AFTER_429:
            return "wait_after_429"
    return None


def log(rec):
    os.makedirs(os.path.dirname(LOG), exist_ok=True)
    with open(LOG, "a", encoding="utf-8", newline="\n") as f:
        f.write(json.dumps(rec, ensure_ascii=False) + "\n")


def key():
    """The key, or an empty text when the file is missing or empty."""
    if not os.path.exists(KEY_FILE):
        return ""
    with open(KEY_FILE, encoding="utf-8") as f:
        return "".join(f.read().split())


def compact(w, abstract=False):
    loc = w.get("primary_location") or {}
    src = (loc.get("source") or {}).get("display_name")
    oa = w.get("open_access") or {}
    out = {"id": (w.get("id") or "").rsplit("/", 1)[-1], "doi": w.get("doi"), "title": w.get("title"),
           "year": w.get("publication_year"), "venue": src, "type": w.get("type"),
           "cited_by": w.get("cited_by_count"), "oa_url": oa.get("oa_url"),
           "arxiv": next((v for k, v in (w.get("ids") or {}).items() if "arxiv" in k.lower()), None),
           "authors": "; ".join((a.get("author") or {}).get("display_name", "") for a in
                                (w.get("authorships") or [])[:6])}
    if "is_retracted" in w:
        out["is_retracted"] = w.get("is_retracted")
    if "publication_date" in w:
        out["publication_date"] = w.get("publication_date")
    if "locations" in w:
        out["locations"] = [{"source": (l.get("source") or {}).get("display_name"),
                             "source_type": (l.get("source") or {}).get("type"), "version": l.get("version"),
                             "url": l.get("landing_page_url"), "pdf_url": l.get("pdf_url")}
                            for l in (w.get("locations") or [])]
    if abstract and w.get("abstract_inverted_index"):
        pos = {}
        for word, idx in w["abstract_inverted_index"].items():
            for i in idx:
                pos[i] = word
        out["abstract"] = " ".join(pos[i] for i in sorted(pos))
    return out


def request(who, kind, path, params, expected_cost, abstract):
    rows = read_log()
    secret = key()
    why = refusal_before_sending(rows, params, secret, time.time()) or refusal(rows, who, expected_cost)
    shown = path + ("?" + urllib.parse.urlencode(params) if params else "")
    if why:
        log({"ts": time.strftime("%Y-%m-%dT%H:%M:%SZ", time.gmtime()), "reviewer": who, "kind": kind,
             "path": shown, "status": "refused", "cost_usd": 0, "remaining_usd": None,
             "pass_total_usd": round(totals(rows)[0], 4), "reason": why})
        print(json.dumps({"refused": why, "budget": budget_summary(read_log())}))
        return 2
    req = urllib.request.Request(BASE + shown, headers={"Authorization": "Bearer " + secret,
                                                        "User-Agent": "midigenesis-research/1.0"})
    status, cost, remaining, body = None, 0.0, None, None
    try:
        with urllib.request.urlopen(req, timeout=60) as resp:
            status = resp.status
            cost = float(resp.headers.get("X-RateLimit-Cost-USD") or 0)
            rem = resp.headers.get("X-RateLimit-Remaining-USD")
            remaining = float(rem) if rem is not None else None
            try:
                body = json.loads(resp.read().decode("utf-8"))
            except ValueError:  # cost and remaining budget are known by now, so the call is booked below
                status = "unreadable reply"
    except urllib.error.HTTPError as e:
        status = e.code
        cost = float(e.headers.get("X-RateLimit-Cost-USD") or 0)
        rem = e.headers.get("X-RateLimit-Remaining-USD")
        remaining = float(rem) if rem is not None else None
    except (urllib.error.URLError, TimeoutError, OSError) as e:
        status = "network:" + type(e).__name__
    log({"ts": time.strftime("%Y-%m-%dT%H:%M:%SZ", time.gmtime()), "reviewer": who, "kind": kind, "path": shown,
         "status": status, "cost_usd": cost, "remaining_usd": remaining,
         "pass_total_usd": round(totals(read_log())[0] + cost, 4), "reason": ""})
    if body is None:
        print(json.dumps({"error": status}))
        return 3
    if "results" in body:
        print(json.dumps({"count": (body.get("meta") or {}).get("count"),
                          "results": [compact(w, abstract) for w in body["results"]]}, ensure_ascii=False, indent=1))
    else:
        print(json.dumps(compact(body, abstract), ensure_ascii=False, indent=1))
    return 0


def budget_summary(rows):
    p, per, rem = totals(rows)
    return {"pass_total_usd": round(p, 4), "pass_cap": PASS_CAP, "per_caller": {k: round(v, 4) for k, v in per.items()},
            "caller_cap": CALLER_CAP, "shared_cap": SHARED_CAP, "log": LOG, "last_daily_remaining_usd": rem, "floor": FLOOR, "calls": len(rows),
            "refused": sum(1 for r in rows if r.get("status") == "refused")}


class FakeReply:
    """Stands in for the service in the self-test; nothing is sent."""

    def __init__(self, body):
        self.status, self.body = 200, body
        self.headers = {"X-RateLimit-Cost-USD": "0.001", "X-RateLimit-Remaining-USD": "0.5"}

    def __enter__(self):
        return self

    def __exit__(self, *unused):
        return False

    def read(self):
        return self.body


def selftest_calls():
    """One planted case per fault of RP-735, through request() itself, with a temporary log and a made-up key file."""
    g, ok = globals(), True
    saved = {k: g[k] for k in ("LOG", "KEY_FILE")}
    real_open, real_out = urllib.request.urlopen, sys.stdout
    sent, shown = [], []

    def fake_open(body):
        def opener(req, timeout):
            sent.append(req.full_url)
            return FakeReply(body)
        return opener
    ts = time.strftime("%Y-%m-%dT%H:%M:%SZ", time.gmtime())
    old = time.strftime("%Y-%m-%dT%H:%M:%SZ", time.gmtime(time.time() - WAIT_AFTER_429 - 5))
    too_many = {"reviewer": "mir", "cost_usd": 0, "remaining_usd": 0.5, "status": 429}
    k = "made-up-selftest-key"
    cases = [  # name, rows already logged, key, reply, per-page, wanted exit, calls sent, last status, cost booked
        ("good reply is booked", [], k, b'{"results": []}', "10", 0, 1, 200, 0.001),
        ("unreadable reply is booked", [], k, b"<html>", "10", 3, 1, "unreadable reply", 0.001),
        ("no key, no call", [], "", b"{}", "10", 2, 0, "refused", 0),
        ("no call right after a 429", [{**too_many, "ts": ts}], k, b"{}", "10", 2, 0, "refused", 0),
        ("a refusal does not end the wait", [{**too_many, "ts": ts}, {**too_many, "ts": ts, "status": "refused"}], k,
         b"{}", "10", 2, 0, "refused", 0),
        ("call allowed after the wait", [{**too_many, "ts": old}], k, b'{"results": []}', "10", 0, 1, 200, 0.001),
        ("page too large", [], k, b"{}", "200", 2, 0, "refused", 0),
    ]
    with tempfile.TemporaryDirectory() as folder:
        for i, (name, rows, secret, body, size, code, calls, status, cost) in enumerate(cases):
            g["LOG"] = os.path.join(folder, f"{i}.jsonl")
            made_up = os.path.join(folder, f"{i}.key")
            with open(made_up, "w", encoding="utf-8") as f:
                f.write(secret)
            g["KEY_FILE"] = made_up
            for x in rows:
                log(x)
            sent.clear()
            urllib.request.urlopen, sys.stdout = fake_open(body), io.StringIO()
            try:
                got = request("mir", "search", "/works", {"per-page": size}, 0.001, False)
            finally:
                shown.append(sys.stdout.getvalue())
                urllib.request.urlopen, sys.stdout = real_open, real_out
                last = read_log()[-1] if os.path.exists(LOG) else {}
            good = (got, len(sent), last.get("status"), last.get("cost_usd")) == (code, calls, status, cost)
            print("PASS" if good else "FAIL", name, "->", got, len(sent), last.get("status"), last.get("cost_usd"))
            ok &= good
            shown += sent + ([open(LOG, encoding="utf-8").read()] if os.path.exists(LOG) else [])
    g.update(saved)
    leaks = any(k in text for text in shown)
    print("FAIL" if leaks else "PASS", "made-up key never printed, logged or put in a URL")
    ok &= not leaks
    return ok


def selftest():
    ok = True
    def row(who, cost, rem=0.5, ts=None):
        return {"reviewer": who, "cost_usd": cost, "remaining_usd": rem, "ts": ts or today() + "T00:00:00Z"}
    cases = [
        ("free call never refused", [row("mir", 0.6)], "mir", 0.0, None),
        ("pass cap", [row(w, 0.0999) for w in ["mir", "agents", "hci", "stats", "systems", "ethics"]], "lead", 0.001,
         "pass_cap"),
        ("reviewer cap", [row("mir", 0.0995)], "mir", 0.001, "reviewer_cap"),
        ("verifiers share lead cap", [row("lead", 0.05), row("verifier-a", 0.0495)], "verifier-b", 0.001,
         "reviewer_cap"),
        ("floor", [row("mir", 0.01, 0.0305)], "mir", 0.001, "floor"),
        ("ok", [row("mir", 0.01, 0.5)], "mir", 0.001, None),
        ("floor reading from an earlier UTC day ignored", [row("mir", 0.01, 0.0305, "2000-01-01T23:59:00Z")], "mir",
         0.001, None),
    ]
    saved = {k: globals()[k] for k in PASSES["review1"]}
    configure("review1")
    for name, rows, who, cost, want in cases:
        got = refusal(rows, who, cost)
        print(("PASS" if got == want else "FAIL"), name, "->", got)
        ok &= got == want
    configure("review2")
    cases2 = [
        ("review2 shared bucket allows 0.30", [row("lead", 0.25)], "verifier-a", 0.001, None),
        ("review2 shared bucket cap", [row("lead", 0.2995)], "data", 0.001, "reviewer_cap"),
        ("review2 referee cap", [row("law", 0.0995)], "law", 0.001, "reviewer_cap"),
        ("review2 RP-179 names fall in the shared bucket", [row("mir", 0.0995)], "mir", 0.001, None),
        ("review2 pass cap 0.80", [row(w, 0.0999) for w in ["cc", "pl", "rse", "law", "daw"]] + [row("lead", 0.30)],
         "lead", 0.001, "pass_cap"),
        ("review2 floor", [row("cc", 0.01, 0.0305)], "cc", 0.001, "floor"),
    ]
    for name, rows, who, cost, want in cases2:
        got = refusal(rows, who, cost)
        print(("PASS" if got == want else "FAIL"), name, "->", got)
        ok &= got == want
    globals().update(saved)
    ok &= selftest_calls()
    log_text = "".join(open(p["LOG"], encoding="utf-8").read() for p in PASSES.values() if os.path.exists(p["LOG"]))
    leaks = "Authorization" in log_text or "Bearer" in log_text  # the owner's key file is not read here
    print(("PASS" if not leaks else "FAIL"), "no authorization header in the logs")
    return 0 if ok and not leaks else 1


def main(argv):
    # titles and abstracts are often outside the console code page: print UTF-8 so a paid call is never lost to an
    # encoding error after it was charged (seen 2026-12-04 by the stats referee)
    for stream in (sys.stdout, sys.stderr):
        try:
            stream.reconfigure(encoding="utf-8", errors="replace")
        except (AttributeError, ValueError):
            pass
    configure("review1")
    if argv[:1] == ["--pass"]:
        if len(argv) < 2 or argv[1] not in PASSES:
            print(__doc__)
            return 1
        configure(argv[1])
        argv = argv[2:]
    if not argv:
        print(__doc__)
        return 1
    if argv[0] == "budget":
        print(json.dumps(budget_summary(read_log()), indent=1))
        return 0
    if argv[0] == "selftest":
        return selftest()
    if argv[0] != "--who" or len(argv) < 4:
        print(__doc__)
        return 1
    who, cmd, arg, rest = argv[1], argv[2], argv[3], argv[4:]
    values = None
    if cmd == "batch":
        if not rest:
            print(__doc__)
            return 1
        values, rest = rest[0], rest[1:]
    opts, abstract, i = {}, False, 0
    while i < len(rest):
        if rest[i] == "--abstract":
            abstract = True
            i += 1
        else:
            opts[rest[i].lstrip("-").replace("-", "_")] = rest[i + 1]
            i += 2
    sel = SELECT + (",abstract_inverted_index" if abstract else "")
    per_page = opts.get("per_page", "10")
    if cmd == "search":
        params = {"search": arg, "per-page": per_page, "select": sel}
        if "filter" in opts:
            params["filter"] = opts["filter"]
        return request(who, "search", "/works", params, 0.001, abstract)
    if cmd == "cites":
        params = {"filter": "cites:" + arg, "per-page": per_page, "page": opts.get("page", "1"),
                  "sort": opts.get("sort", "publication_date:desc"), "select": sel}
        return request(who, "filter", "/works", params, 0.0001, abstract)
    if cmd == "batch":
        if len(values.split("|")) > 50:
            print(__doc__)
            return 1
        params = {"filter": arg + ":" + values, "per-page": "50", "select": sel + HEALTH}
        return request(who, "filter", "/works", params, 0.0001, abstract)
    if cmd == "get":
        return request(who, "lookup", "/works/" + urllib.parse.quote(arg, safe=":/"), {"select": sel}, 0.0, abstract)
    print(__doc__)
    return 1


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
