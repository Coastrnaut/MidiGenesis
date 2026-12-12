# Quickstart: check MG-1094

1. Configure `linux-clang-debug` with `-DMIDIGENESIS_SANITIZE=address`; `ctest -L sanitize` passes;
   `reliability.planted_asan` fails as expected (WILL_FAIL).
2. Configure a Release preset with the option set: configure refuses.
3. Through the test token: `ctest -R "^governance\.r8_(candidate_matrix|sanitize_set)"` passes.
4. `platform-matrix.tsv` rows all name the same candidate commit; `review.md` has the three checks and a walkthrough
   line in an allowed state.
