# Research: what grows with the square

- `setTempoMicros` and `setMeter` search the whole list and sort it again for every change.
- `tickToBar` walks all metre changes; it is called for every time signature, key signature and marker.
- Every key signature is compared with every exact key text; a key signature looks back over all others at its place.
- Every instrument change looks through all controllers read before it.
- Decision: keep the starts of the metre changes in the time map. Alternative: a moving position only in the conversion; rejected, keys and
  markers would need their own.
- Decision: set tempo changes of all tracks with one stable sort; the last of equal places wins. Alternative: insert each at its place;
  rejected, a second track would move the list again for every change.
- Exact key texts: a text can agree only with signatures of the same written key, so a queue per place, track and written key gives the pairs of
  the old loops. After a text that names another scale the signature agrees with no further text, as before.
- A position of 2^40 ticks at one tick per bar is bar 1,099,511,627,776, more than a bar number can hold. Decision: stop at 2,000,000,000, so
  that the next bar is still a valid number.
