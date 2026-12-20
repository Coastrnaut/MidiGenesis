# Data model: MG-1963

- Chord piece: (start tick, end tick, chord index) within one bar.
- Bar split: N equal parts, N = barLen / gcd(offsets), 1 <= N <= 16, barLen % N == 0; part symbol = symbol of the piece
  covering it.
- Projection chord: (start, duration, symbol, root, sorted pitch classes, bass), adjacent equal entries in one bar merged.
