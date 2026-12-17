# MG-3624 plan

Add boundInputs, boundProof and proofCheck beside timingCeiling in src/cli/suggest.cpp, reusing the verified pair, chart terms and velocityPercentiles of MG-3606. The proof hash is the SHA-256 of the canonical inputs. A check compares each input by its serialized value; a missing input makes the check unknown. Test with `cli.suggest_bound` on the funk fixture. Replay 058 and 124 locally against the private tables.
