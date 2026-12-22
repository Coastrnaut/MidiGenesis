# Contract

`mg::pmath` (header `midigenesis/core/portable_math.h`), same bits on every supported system:

- `exp(x)`: relative error at most 2.3e-16; above 709.78 infinity, below -745.14 zero; not-a-number stays
- `exp2(x)`: exact for whole `x`; otherwise relative error at most 1e-14 for `|x| <= 60`
- `pow(x, y)`: `y = 0` gives 1; whole `y` with `|y| <= 64` by multiplication; `x < 0` with another `y` gives not-a-number; `x = 0`
  gives 0 for `y > 0` and infinity for `y < 0`; otherwise relative error at most 1e-14 for `|y log x| <= 40`

`mg_repo_check portable-math-calls`: exit 1 and one line `<file>:<line> direct <name>( call` per use of `sin cos tan asin acos atan atan2
sinh cosh tanh exp exp2 expm1 pow log log2 log10 log1p cbrt hypot tgamma lgamma erf erfc sqrt` from the system's library.

`mg_core_tests note_table_check TABLE`: exit 0 when all rows agree. `--write TABLE REASON` writes a new file and never replaces one.
