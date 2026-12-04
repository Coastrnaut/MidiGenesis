# test_round2_audit.py test_13_blocked_real_validation_without_note.
string(JSON doc SET "${doc}" features 180 real_validation
    [[{"state": "blocked", "scope": "real Claude and local Qwen run", "evidence": [], "note": null}]])
set(EXPECT "MG-181: real_validation blocked without a note naming the owner action")
