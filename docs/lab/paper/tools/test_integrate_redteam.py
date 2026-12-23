"""Self-check of the red-team side of integrate.py (RP-120 T050) on synthetic response shapes; no files written.
usage: python -I docs/lab/paper/tools/test_integrate_redteam.py
"""
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import build_sources  # noqa: E402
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


def main():
    test_cited_ids()
    test_two_ids_for_one_work()
    test_cited_only()
    test_version_in_notes()
    test_unrelated_locator()
    test_lost_references()
    test_link_fields()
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
