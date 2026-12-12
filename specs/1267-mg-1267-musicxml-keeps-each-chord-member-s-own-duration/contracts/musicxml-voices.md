# Contract: voices in score.musicxml

Per measure of a part:
1. Voice 1 as before: notes, chords (`<chord/>`), ties and rests filling the measure.
2. For each further voice v that sounds in the measure, in increasing v:
   `<backup><duration>D</duration></backup>` where D is the distance from the current position back to the measure start,
   then its notes with `<voice>v</voice>`, `<forward><duration>N</duration><voice>v</voice></forward>` over silent spans,
   ties across bar lines as in voice 1.
3. No backup or forward is written in a measure where only voice 1 sounds.
