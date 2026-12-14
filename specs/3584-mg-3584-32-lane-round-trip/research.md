# Research: MG-3584

**Song shape.** Decision: one drum lane and 31 melodic lanes with different instruments, so no two melodic lanes may share (MG-3582) and exactly 3 ports are needed (15 + 15 + 1). Repeated names on lanes 3/4 and 31/32 exercise MG-3580; empty lanes 6 and 20 exercise MG-3581; the bend on lane 10 shows controller data survives the port split.

**Comparison after MIDI.** IDs and locks are not MIDI data; names, order and emptiness are. Order holds because the plan places lanes in song order and fills ports in order.

**Drum lane import.** The drum lane is on channel 10 with notes, so the import gives a drum track; its name is kept by the format 1 track name.
