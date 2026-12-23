# Data Model: Controller curves survive the MIDI file (MG-3918)

No new stored data. Compared per track:
- **Controller event** `ControlEvent{tick, type, a, b}`: equal field by field, in stored order.
- **Note** `{start, duration, pitch, velocity}`: equal after sorting by (start, pitch).
- **Curve span** `[from, to)`: from the first redrawn point to one tick after the last. Points with tick < from or tick >= to
  must equal the imported ones.
