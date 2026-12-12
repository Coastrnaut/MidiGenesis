# Contract: GEN receipt row in the MG-1134 tool-result log

- Written only on the GEN route, through MG-1134's log writer, one JSON object per line, in call order.
- Fields and rules: data-model.md "Receipt row". No field holds a secret, key, header or raw transcript.
- Invariants checked by `gen.mock_f16_complete`: rows == tool calls per window (count and order); planted missing row
  -> run fails with `gen.receipt_count` naming the window; refused rows carry the code and no output hash.
- Runs without the GEN route write no receipt rows (log bytes unchanged).
