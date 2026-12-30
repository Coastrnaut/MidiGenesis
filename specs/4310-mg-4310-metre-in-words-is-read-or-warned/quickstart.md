# Quickstart: MG-4310

1. `midigenesis generate --prompt "slow piano piece in six eight" --read-back`: metre 6/8.
2. `midigenesis generate --prompt "slow piano piece in seven" --out a.mid`: one line names "in seven" and shows the form 7/8.
3. Studio, brief editor: "a slow funk waltz" gives 3/4 marked as said by you; "funk in seven" leaves the metre unresolved, and Write (offline too) refuses until you type a metre.
4. `midigenesis generate --prompt "1/8 delay on the lead, in 3/4" --out b.mid`: 3/4; "techno with a 1/16 synth line": 4/4.
5. A stored brief with `"reading": 3` and "three-four" in the text gives the same file as before.

Tests: `ctest -R "metre_words|test_proof_e_gui"`.
