# Quickstart: MG-427 Proposal overlay

```powershell
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "pianoroll_proposal|layered_roll_proposal|layered_roll_raster|pianoroll_multitrack" -j 16
cmake --build --preset windows-msvc-core-debug -j 16; ctest --preset windows-msvc-core-debug -R pianoroll_proposal
```

Expected: `pianoroll_proposal_check: OK` with the measured 100k diff time printed; widget test passes.
See [contracts/proposal-contract.md](contracts/proposal-contract.md).
