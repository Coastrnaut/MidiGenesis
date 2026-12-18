# Contract: MG-3527 metric outputs

- The four metrics, when their input is missing, are unknown with these reasons:
  - dissonance_rate: "no two different pitches sound together";
  - leap_recovery: "no leaps larger than a major third";
  - accent_alignment: "onsets only on or only off beats";
  - role_separation: "fewer than two pitched tracks with notes".
- Every printer shows them as "unknown" (chart report) or null (evaluation view), never as a number.
- A composite leaves them out and lists them in `excluded`.
- The chart scorer's outputs are byte-identical to the base revision on the recorded set (R2).
- Diversity search records `descriptor_rule` ("v1" by default) and gives the v1 results unchanged.
