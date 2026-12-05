# Real-validation sub-gates pending and blocked; evidence as objects and as strings, an empty path, pipes in scope.
string(JSON doc SET "${doc}" features 703 real_validation [=[{"state": "pending", "scope": "real | scope", "note": "", "evidence": [{"path": ".autonomy\\evidence\\MG-704\\x.json"}, "docs/a.md", {"path": ""}]}]=])
string(JSON doc SET "${doc}" features 704 real_validation [=[{"state": "blocked", "note": "waits on the owner | later"}]=])
string(JSON doc SET "${doc}" features 705 real_validation [=[{"state": "pass", "scope": "done"}]=])
