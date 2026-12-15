# Batch plan item 274 (MG-850): Studio 2.0-5 research note checks and the Studio 2.0/4 user guide checks; parity record
# tests/repo_check/parity/r6-274.json. The source register reader is tools/repo_check/helpers/source_register.h
# (the Python source register reader was removed by MG-869).
# MG-304..MG-308: Studio 2.0 human-factors research notes (structure, sources, traceability, no observed-user claims)
# (was scripts/round3_research_check.py); the negative test is the former tests/scripts/test_round3_research_check.py.
# The literal "(" is written [(]: a backslash escape does not survive the mg_add_repo_check argument list.
# A literal "(" is written [(]: a backslash escape does not survive the mg_add_repo_check argument list.
mg_add_repo_check(NAME research.round3_mg304 CHECK round3-research ARGS --feature MG-304
    PASS_REGULAR_EXPRESSION "round3 research MG-304: OK [(]18/18 guidelines traced")
mg_add_repo_check(NAME research.round3_mg305 CHECK round3-research ARGS --feature MG-305
    PASS_REGULAR_EXPRESSION "round3 research MG-305: OK [(][0-9]+ findings, 18/18 heuristics assessed")
mg_add_repo_check(NAME research.round3_mg306 CHECK round3-research ARGS --feature MG-306
    PASS_REGULAR_EXPRESSION "round3 research MG-306: OK [(][0-9]+ conventions, [4-5] verified DAWs")
mg_add_repo_check(NAME research.round3_mg307 CHECK round3-research ARGS --feature MG-307
    PASS_REGULAR_EXPRESSION "round3 research MG-307: OK [(]([5-9]|[1-9][0-9]+) primary studies")
mg_add_repo_check(NAME research.round3_mg308 CHECK round3-research ARGS --feature MG-308
    PASS_REGULAR_EXPRESSION "round3 research MG-308: OK [(][0-9]+ checklist items, 17/17 required criteria")
mg_add_repo_check(NAME research.round3_negative CHECK round3-research ARGS --self-test
    PASS_REGULAR_EXPRESSION "round3 research selftest: all [0-9]+ defects detected")
