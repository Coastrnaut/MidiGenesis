# Data model: MG-226

- **Voicing** (`std::vector<int>`): N strictly ascending MIDI pitches (N = 3..5), all chord tones, root included, min(N, |pcs|) distinct pitch classes, upper adjacent gaps <= 12, lowest gap <= 19.
- **ChordSlot**: chord pitch classes, root pitch class, onset and end inside the span (clipped).
- **Objective**: `nodeOk(slot, v)`, `nodePenalty(slot, v)`, `edgeOk(prevSlot, a, slot, b)`, `edgePenalty(a, b)`; cost of a sequence = sum of node penalties + sum over changes of (movement + edge penalty).
- **Pin**: (chord index, voicing); must be in the candidate set and satisfy `nodeOk`, otherwise `voicelead.locked`.
- **Errors**: `voicelead.infeasible`, `voicelead.no_harmony`, `voicelead.too_large`, `voicelead.locked`.
