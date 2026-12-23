# Contract: validity extension block

`validity_tool extended REPO [--out FILE]` prints
`{"directions":[{"metric","perturbation","stated","observed","agree"}],
  "stratified":[{"outcome","strata":[],"excluded":[],"arms":[{"arm","meanRank","strata"}],"order":[],"pooledOrder":[]}],
  "perTrack":[{"metric","combined","tracks":[{"track","name","value"|"unknown","reason"}]}]}`.
Keys sorted as the project Json writer does. No schema literal is added; `run` and `check` output is unchanged.
