# Quickstart: MG-3653

From a Release build folder:

1. `midigenesis factory brief --profile funk@1 --seed 7 --tempo 102` prints one brief: tempo 102, and `derived` lists the other 12 fields.
2. Run it again: the output is byte-identical.
3. `midigenesis factory pool --profile funk@1 --count 50 --seed 2701 --out p.json`, then `midigenesis factory check-pool p.json` exits 0 with `check-pool: 50 briefs, 0 problems`.
4. Edit p.json (remove a title, set a tempo to 20, copy brief 1's title to brief 2, change a sha256). `check-pool` exits 5 and names each problem.
5. The tests are `ctest -R "factory_brief|factory_pool"`.
