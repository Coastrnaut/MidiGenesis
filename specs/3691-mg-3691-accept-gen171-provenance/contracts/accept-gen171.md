# Contract: accept.py gen171 label (MG-3691)

- Input: the contract's `traces` (pinned); otherwise `--trace FILE`. New switch `--post-edit-policy
  keep-attack-count|allow` (default keep-attack-count).
- Output: the verdict's `gen171` section (data-model.md). When the attack-count rule applies and a lane's note count
  differs from the parent's, the verdict is inconclusive with the cause
  `attack count changed against parent on <lanes> (MG-3691 label <label>: <reason or policy>)`.
- Label reasons (refused): `no edit trace`, `trace <path> missing`, `trace <path> does not match its recorded sha256`,
  `trace <path> is not an edit trace`, `the traces do not join the parent to the final`,
  `no edit between the parent and the final source`, `trace lane <code> section <n> names no track`.
- rule_hashes: rule `gen171_3691` (enabled, blocking). The 128-142 and chain_revoked hashes move to version "MG-3691".
- rules_stamp: unchanged. Exit codes unchanged (0 strict pass, 3 other, 2 usage).
- Exemption: only lanes a generator directive edited, and only when every non-generator addition or removal on the lane
  is a post edit; other lanes with a count change keep the rule.
