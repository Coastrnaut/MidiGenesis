# Contract: plan roles kept through migration (check rule)

For a plan P and its migrated, loaded document D:
1. For every section s of P with a non-empty harmony, D's section s names a harmony H, H has as many bars as s has
   chord items, and bar n of H holds exactly the n-th item.
2. A section with no harmony names none.
3. For the k-th track of P, D's k-th track has the same role, and the same instrument when P names one.
4. Compiling D gives the chords track the program `theory::findInstrument(instrument)` gives.
Any failure is a loss, printed with its section or track; a planted losing document must produce at least one loss.
