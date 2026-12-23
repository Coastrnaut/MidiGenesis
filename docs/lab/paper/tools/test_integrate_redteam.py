"""Self-check of integrate.py, build_sources.py and citation_health.py on made-up records, each with planted faults; no files written.
usage: python -I docs/lab/paper/tools/test_integrate_redteam.py
"""
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import build_sources  # noqa: E402
import citation_health  # noqa: E402
import integrate  # noqa: E402


def test_lost_references():
    old = "@misc{Lee2024a,\n  title = {A}\n}\n@article{Li2025b,\n  title = {B}\n}\n"
    assert integrate.lost_references(old, old) == []
    assert integrate.lost_references(old, old.split("@article")[0]) == ["Li2025b"]  # planted: typed into the page only


def test_link_fields():
    good = {"music_domain": False, "version": "published"}
    assert integrate.link_problems(good) == []
    for bad in (None, "symbolic", 1):
        assert integrate.link_problems({**good, "music_domain": bad}) == ["music_domain is not true or false"]
    assert integrate.link_problems({**good, "version": " "}) == ["no version stated"]
    copy = {**good, "cache_source_url": "https://arxiv.org/pdf/1"}
    assert integrate.link_problems(copy) == ["read in an arXiv copy, but the version does not say so"]
    assert integrate.link_problems({**copy, "version": "published (arXiv v1 read)"}) == []
    works = {"a": {"authors": "Ann Lee; Bo Li"}, "b": {"authors": "bo li; Cy Ma"}, "c": {"authors": "Di Wu"}}
    links = [{"reason": "C99-R1", "work_key": k} for k in "abc"] + [{"reason": "C99-R2", "work_key": "b"}]
    assert integrate.shared_authors(links, works) == [("C99-R1", "a", "b", ["bo li"])]


def test_record_and_review():
    """RP-627, RP-388: every planted fault gives exactly one problem."""
    link = {"verdict_proposed": "include (music)", "source_url": "https://a.org/b.pdf", "directness": "direct"}
    review = {"verdict": "supports", "directness": "direct"}
    assert integrate.review_problems(link, review) == []
    assert integrate.review_problems({**link, "verdict_proposed": None}, {**review, "verdict": "partial"}) == []
    for bad_link, bad_review, text in (
            ({"verdict_proposed": "supports"}, {"verdict": "partial"}, 'proposed as "supports", the review says partial'),
            ({"verdict_proposed": "partial (indirect)"}, {}, 'proposed as "partial (indirect)", the review says supports'),
            ({"source_url": ""}, {}, "no source_url"),
            ({"directness": "mixed"}, {}, "directness is 'mixed'"),
            ({}, {"directness": "indirect"}, "directness is direct, the review says indirect")):
        assert integrate.review_problems({**link, **bad_link}, {**review, **bad_review}) == [text]


def test_why_not_counted():
    link = {"access": "full_text"}
    review = {"identity": "ok", "locator_checked": "yes (p. 3)", "finding_accurate": "yes", "verdict": "supports"}
    assert integrate.countable(review)
    for field, bad, text in (("identity", "wrong", "identity not confirmed"),
                             ("locator_checked", "html only", "place not checked in an archived copy"),
                             ("finding_accurate", "partly", "finding not judged fully accurate")):
        assert not integrate.countable({**review, field: bad})
        assert integrate.why_not_counted(link, {**review, field: bad}) == text
    assert integrate.why_not_counted({"access": "abstract_only"}, review) == "full text not read"
    assert integrate.why_not_counted(link, review) == "listed twice, or no recorded source and file hash"


def test_contrary_lists():
    good = {"work_key": "arxiv:2401.00001", "review_status": "reviewed", "directness": "indirect"}
    assert integrate.contrary_problems([good, {**good, "work_key": "doi:10.1/x", "directness": None}]) == []
    assert integrate.contrary_problems([good, {**good, "work_key": "doi:10.48550/arXiv.2401.00001"}]) == [
        "arxiv:2401.00001: listed 2 times"]
    for field, bad, text in (("review_status", None, "arxiv:2401.00001: review_status is None"),
                             ("review_status", "reviewed: fine", "arxiv:2401.00001: review_status is 'reviewed: fine'"),
                             ("directness", "mixed", "arxiv:2401.00001: directness is 'mixed'"),
                             ("work_key", "midigenesis:x7", "midigenesis:x7: an experiment of this project is not literature")):
        assert integrate.contrary_problems([{**good, field: bad}]) == [text]


def test_reversals():
    first = {"work_key": "arxiv:1", "claim_reason": "C99-R1", "stage": "title", "decision": "exclude", "supersedes": ""}
    second = {**first, "stage": "full_text", "decision": "include", "supersedes": "arxiv:1 title exclude"}
    assert integrate.reversal_problems([first, second, {**second, "supersedes": ""}]) == []
    assert integrate.reversal_problems([first, {**second, "claim_reason": "C99-R2", "supersedes": ""}]) == []
    assert len(integrate.reversal_problems([first, {**second, "supersedes": ""}])) == 1  # planted: no link
    assert len(integrate.reversal_problems([first, {**second, "supersedes": "arxiv:2 title exclude"}])) == 1  # planted: wrong row
    assert len(integrate.reversal_problems([second])) == 1  # planted: a link to a row that is not there


def test_screening_contradictions():
    links = [{"reason": "C99-R1", "work_key": "arxiv:1"}]
    row = {"work_key": "arxiv:1", "reason": "R1", "stance": "supports"}
    assert integrate.screening_contradictions([("C99", [row, {**row, "reason": "R2", "stance": "irrelevant"}])], links) == []
    planted = [row, {**row, "stance": "irrelevant"}, {**row, "reason": "C99-R1", "stance": "irrelevant"}]
    found = integrate.screening_contradictions([("C99", planted)], links)
    assert [p.split(":")[0][-1] for p in found] == ["3", "4"]  # the two planted rows, by their row in the file


def test_lost_counts():
    before = [{"reason": "C99-R1", "work_key": "a", "counted": True}, {"reason": "C99-R1", "work_key": "b", "counted": False}]
    assert integrate.no_longer_counted(before, before) == []
    assert integrate.no_longer_counted(before, [{**before[0], "counted": False}, before[1]]) == [("C99-R1", "a")]


def test_citing_flags():
    whole = {"year": 2026, "venue": "V", "doi": "10.1/a"}
    good = {"count_total": 1, "fetched": 1, "recent": [whole]}
    assert citation_health.citing_flags(good, 2026) == []
    assert citation_health.citing_flags({"count_total": 0, "fetched": 0, "recent": []}, 2026) == []
    assert len(citation_health.citing_flags({"count_total": 4, "fetched": 0, "recent": []}, 2026)) == 1
    planted = {"count_total": 2, "fetched": 2, "recent": [whole, {"year": 2027, "venue": None, "doi": ""}]}
    assert len(citation_health.citing_flags(planted, 2026)) == 3  # a future year, no venue, no DOI


def test_register_tables():
    keys = ["arxiv:1", "doi:10.1/a"]
    kinds = {"arxiv:1": "journal"}
    assert build_sources.table_problems("t", kinds, keys, build_sources.VENUE_TYPES) == []
    planted = {"arxiv:9": "journal", "doi:10.1/a": "magazine"}  # a work outside the register, a kind that does not exist
    assert len(build_sources.table_problems("t", planted, keys, build_sources.VENUE_TYPES)) == 2
    work = {"work_key": "arxiv:1", "venue": "Scientific Reports 11"}
    assert build_sources.venue_type(work, kinds) == "journal"
    assert build_sources.venue_type(work, {}) == build_sources.venue_type(work) == "other"
    assert build_sources.access_state(["abstract_only", "full_text (Europe PMC XML)"], False) == "full_text"
    assert build_sources.access_state([None], True) == "copy_held"  # a file alone does not show that it was read
    assert build_sources.access_state([], False) == "abstract_only"
    root = build_sources.REPO
    assert build_sources.folder_label(root + "/docs/lab/pdf") == build_sources.folder_label(root + "/../MG-doc/pdf") == "docs/lab/pdf"
    assert build_sources.folder_label(root + "/other/pdf") == "other/pdf"


def test_paper_status():
    states = {"MG-1": "pass", "MG-2": "pending", "RP-3": "done"}
    fine = ("The lock check (MG-1) was recorded pass. The tool is\npending (MG-2). Songs wait; RP-3 found none.\n> MG-1 is pending.\n"
            "\n## Merged from an old page\nMG-1 is pending.\n")
    assert integrate.status_problems(fine, states) == []
    for planted, item in (("This lock check (MG-1,\npending) is new.", "MG-1"), ("| MG-1 | merged, not yet gated |", "MG-1"),
                          ("RP-3 is in progress.", "RP-3"), ("MG-2 was recorded as pass.", "MG-2")):
        found = integrate.status_problems("Text.\n" + planted + "\n" + fine, states)
        assert [f.split()[0] for f in found] == [item], planted


def test_search_text():
    query = {"source": "crossref", "query": "music rules", "date": "2026-12-03", "examined": 20, "returned": 99}
    record = {"scope": "rule checks", "queries": [query], "conclusion": "none found"}
    assert integrate.search_text("plain text", "C03") == "plain text"
    assert integrate.search_text(record, "C03") == (
        'Looked for: rule checks. Queries: crossref "music rules" on 2026-12-03 (20 of 99 results examined). '
        "Conclusion: none found (full record: evidence/literature/C03.json)")


def test_cited_ids():
    text = "See doi:10.1/a.b; arXiv:2401.01234v2. Also (https://doi.org/10.2/c), `doi:10.48550/arXiv.2402.00001`."
    assert build_sources.cited_ids(text) == {("doi", "10.1/a.b"), ("doi", "10.2/c"), ("arxiv", "2401.01234"),
                                             ("arxiv", "2402.00001")}


def test_two_ids_for_one_work():
    preprint = ("a", build_sources.identities("arxiv:2401.00001", title="Checking a Score Before Release"))
    article = ("b", build_sources.identities("doi:10.1/x", title="Checking a score before release."))
    other = ("c", build_sources.identities("doi:10.1/y", title="Another work about scores"))
    assert list(build_sources.duplicate_groups([preprint, article]).values()) == [["a", "b"]]
    assert build_sources.duplicate_groups([preprint, other]) == {}


def test_cited_only():
    entry = {"key": "Lee2024x", "id": "arxiv:2401.00001", "file": "x.pdf", "sha256": "aa", "paper": "p.md", "cited_as": "Lee 2024"}
    good = {"bib_ids": {"Lee2024x": "arxiv:2401.00001"}, "register_ids": {"doi:10.1/x"}, "papers": {"p.md": "As shown (Lee\n2024)."},
            "hashes": {"x.pdf": "aa"}}
    assert build_sources.cited_only_problems([entry], **good) == []
    assert build_sources.cited_only_problems([entry], **{**good, "hashes": None}) == []
    planted = {"bib_ids": {}, "register_ids": {"arxiv:2401.00001"}, "papers": {"p.md": "No citation."}, "hashes": {"x.pdf": "bb"}}
    for field, bad in planted.items():  # each fault alone gives one problem
        assert len(build_sources.cited_only_problems([entry], **{**good, field: bad})) == 1, field
    assert len(build_sources.cited_only_problems([entry], **planted)) == 4


def test_version_in_notes():
    assert build_sources.version_in_notes(["workshop paper", "arXiv v2 preprint"], "2401.00001") == 2
    assert build_sources.version_in_notes(["published"], "2401.00001") is None


def test_unrelated_locator():
    pages = ["Title page", "Results: 1,234 of 1,750 files passed (0.705).", "Methods", "Thanks to 12 people and 34 helpers."]
    finding = "Of 1750 files, 1234 passed."
    assert build_sources.pages_named("Table 2 (p. 5); Sec 6 (pp. 7-8), p11") == {5, 7, 8, 11}
    assert build_sources.pages_named("Abstract; Table 2 (p. 5)") == {1, 5}
    assert build_sources.numbers_in("0.33 and .33, 1,234 of 7.") == {".33", "1234"}
    assert build_sources.locator_problem(finding, "Results (p. 2)", pages) == ""
    assert build_sources.locator_problem(finding, "Thanks (p. 4)", pages) == "none of the 2 numbers of the finding is on the pages named"
    assert build_sources.locator_problem("61% of 420 pieces", "Results", pages) == "none of the 2 numbers of the finding is in the source"


def test_repairs_of_23_december():
    """RP-325: one planted case for each fault that the rewrite of integrate.py showed."""
    page = {"missed_contrary": [{"claim": "C01"}, {"reason": "C02-R1"}, {"claim_reason": "C03-R1 / C04-R2"}, "a text without a claim"]}
    files, read = integrate.review_files, integrate.read_json
    integrate.review_files, integrate.read_json = lambda: ["review-x.json"], lambda path: page
    try:
        missed = integrate.load_reviews()[2]
    finally:
        integrate.review_files, integrate.read_json = files, read
    assert sorted(missed) == ["", "C01", "C02", "C03"]  # "" is listed in the report

    kinds = {"Machine Learning 112": "article", "Journal of Information Processing 34": "article", "Minds and Machines": "article",
             "CHI 2022": "inproceedings", "Proc. 14th ISMIR": "inproceedings", "Proceedings of the VLDB": "inproceedings"}
    for venue, kind in kinds.items():
        assert integrate.entry_type({"venue": venue})[0] == kind, venue

    good = {"identity": "ok", "locator_checked": "yes", "finding_accurate": "yes", "verdict": "supports"}
    twice = ["arxiv:2401.1", "doi:10.48550/arXiv.2401.1", "doi:10.1/other"]
    reason = {"id": "C99-R1", "links": [{"work_key": key, "access": "full_text"} for key in twice]}
    built = integrate.build_reason("C99", reason, {("C99-R1", key.lower()): good for key in twice})
    assert [link["counted"] for link in built["links"]] == [True, False, True] and built["countable"] == 2
    both = [{**link, "counted": True} for link in built["links"]]  # planted: the same work counted twice
    line = "- Duplicate study within a reason (counted twice): "
    assert line + "0" in integrate.report_counts({}, [], built["links"]) and line + "1" in integrate.report_counts({}, [], both)

    assert integrate.without_quoted_lines("a\n> old\nb\n> last") == "a\nb"


def main():
    test_cited_ids()
    test_two_ids_for_one_work()
    test_cited_only()
    test_version_in_notes()
    test_unrelated_locator()
    test_lost_references()
    test_repairs_of_23_december()
    test_link_fields()
    test_record_and_review()
    test_why_not_counted()
    test_contrary_lists()
    test_reversals()
    test_screening_contradictions()
    test_lost_counts()
    test_paper_status()
    test_register_tables()
    test_citing_flags()
    test_search_text()
    d = {
        "claim_contrary": [{"work_key": "arxiv:1", "title": "T1", "stance": "mixed"}],
        "redteam_response": {
            "source": "x", "claim_verdict": "narrow", "answer_codes": {"a": "rebuttal"},
            "strongest_counterargument": "c - conceded", "R1": "narrow - see reasons[0]",
            "findings": [{"id": "CL-01", "finding": "f1", "answer_type": "b"},
                         {"id": "CL-02", "finding": "f2", "answer": "c+a"}],
            "round5": [{"id": "CL-03", "finding": "f3", "answer_type": "d", "evidence": ["arxiv:9"]}],
            "odd": "free text",
        },
        "reasons": [{
            "id": "C99-R1",
            "contrary": [{"work_key": "ARXIV:2", "title": "T2", "review_status": "awaiting re-review"}],
            "redteam_response": [{"id": "RT-1", "finding": "g", "answer_type": "a"}],
            "round3_review_response": [{"finding": "old", "response": "r", "action": "x"}],
        }],
        "wording_log": [{"round": 1}, {"round": 2}],
    }
    crev = {("C99-R1", "arxiv:2"): ["review-round3-C99.json"]}
    s = integrate.redteam_side("C99", d, crev)
    assert len(s["contrary"]) == 2, s["contrary"]
    assert s["contrary"][1]["reviewed_by"] == ["review-round3-C99.json"]
    assert s["contrary"][0]["stance"] == "mixed" and s["contrary"][0]["reviewed_by"] == []
    rt = s["redteam"]
    assert (rt["a"], rt["b"], rt["c"], rt["d"], rt["combined"], rt["none"]) == (2, 1, 2, 1, 1, 0), rt
    assert s["claim_level_CL"]["items"] == 3, s["claim_level_CL"]
    assert s["review"]["none"] == 1 and len(s["unanswered"]) == 1
    assert s["wording_log"] == 2
    assert s["unknown_shapes"] == ["C99.redteam_response.odd: string 'free text'"], s["unknown_shapes"]
    print("ok")


if __name__ == "__main__":
    main()
