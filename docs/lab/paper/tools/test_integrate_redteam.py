"""Self-check of the red-team side of integrate.py (RP-120 T050) on synthetic response shapes; no files written.
usage: python -I docs/lab/paper/tools/test_integrate_redteam.py
"""
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import integrate  # noqa: E402


def main():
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
