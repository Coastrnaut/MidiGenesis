"""Self-check of integrate.irrelevant_evidence (RP-649) on made-up records, with planted rows; no files read or written.
usage: python -I docs/lab/paper/tools/test_integrate_irrelevant.py
"""
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import integrate  # noqa: E402

REGISTER = {
    "works": [{"work_key": "doi:10.1/abc", "title": "Checking a Score Before Its Release"},
              {"work_key": "arxiv:2401.00001", "title": "Short", "doi": "10.2/short"}],
    "links": [{"reason": "C99-R1", "work_key": "doi:10.1/abc"}, {"reason": "C99-R2", "work_key": "arxiv:2401.00001"}],
}
ROW = {"work_key": "doi:10.9/other", "title": "Another work", "reason": "R1", "stance": "irrelevant",
       "decision": "exclude", "exclusion_reason": "off topic"}


def found(rows, name="screening-redteam-C99-R2.csv"):
    return integrate.irrelevant_evidence([(name, "C99", rows)], REGISTER)


def main():
    assert found([ROW]) == []
    assert found([{**ROW, "work_key": "10.1/abc", "stance": "supports"}]) == []  # not called irrelevant
    assert found([{**ROW, "work_key": "10.1/abc", "reason": "R2"}]) == []  # evidence for another reason
    assert found([{**ROW, "title": "Short", "reason": "R2"}]) == []  # a short title matches nothing
    # planted: the same works under key variants and a title, in a -R2 table
    for variant in ({"work_key": "10.1/ABC"}, {"work_key": "https://doi.org/10.1/abc"},
                    {"title": "Checking a score before its release."}, {"work_key": "doi:10.1/abc", "reason": "C99-R1"},
                    {"work_key": "doi:10.48550/arXiv.2401.00001v3", "reason": "R2"}):
        lines = found([ROW, {**ROW, **variant}])
        assert len(lines) == 1 and lines[0].startswith("screening-redteam-C99-R2.csv row 3: "), (variant, lines)
    assert found([{**ROW, "work_key": "10.1/abc"}]) == [
        "screening-redteam-C99-R2.csv row 2: 10.1/abc | Another work | evidence for C99-R1 as doi:10.1/abc | exclude | off topic"]
    print("ok")


if __name__ == "__main__":
    main()
