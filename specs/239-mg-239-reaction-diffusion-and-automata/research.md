# Research: MG-239 Reaction-diffusion and automata

All five models are implemented by original code from their definitions. New primary sources were located and their
bibliographic records verified on 2026-11-30 through the Crossref API (verification level "bibliographic record":
claims are limited to title, venue and the standard attribution of the rules; article text was not read). They are
added to the register as S095-S100.

## Sources (register; feature map MG-239: S054, S056, S057, S095-S100)

| Id | Source | Used for |
|---|---|---|
| S057 | Pearson (1993), Complex patterns in a simple system, Science 261:189-192 (existing) | Gray-Scott reaction-diffusion patterns are parameter-sensitive; register decision: fixed explicit updates, quantised mapping |
| S095 | P. Gray, S. K. Scott (1984), Autocatalytic reactions in the isothermal, continuous stirred tank reactor, Chem. Eng. Sci. 39(6):1087-1097, DOI 10.1016/0009-2509(84)87017-7 | origin of the A + 2B -> 3B, B -> C kinetics (reaction terms u v^2, feed F, kill k) |
| S096 | J. M. Greenberg, S. P. Hastings (1978), Spatial patterns for discrete models of diffusion in excitable media, SIAM J. Appl. Math. 34(3):515-523, DOI 10.1137/0134040 | resting / excited / refractory discrete excitable medium |
| S097 | T. Toffoli, N. Margolus (1990), Invertible cellular automata: a review, Physica D 45(1-3):229-253, DOI 10.1016/0167-2789(90)90185-R | invertible automata; second-order (XOR with the previous generation) construction |
| S098 | M. Bramson, D. Griffeath (1989), Flux and fixation in cyclic particle systems, Ann. Probab. 17(1):26-45, DOI 10.1214/aop/1176991492 | cyclic systems: a cell advances when a neighbour holds the next state; fixation vs flux |
| S099 | R. Fisch, J. Gravner, D. Griffeath (1991), Threshold-range scaling of excitable cellular automata, Statistics and Computing 1(1):23-39, DOI 10.1007/BF01890834 | cyclic/excitable CA family with threshold and range (we use threshold 1, range 1) |
| S100 | R. E. Mirollo, S. H. Strogatz (1990), Synchronization of pulse-coupled biological oscillators, SIAM J. Appl. Math. 50(6):1645-1662, DOI 10.1137/0150098 | pulse-coupled oscillators with absorption |
| S054, S056 | Burraston and Edmonds (2005); Wolfram (1983) (existing) | CA in music (explicit mapping modes); elementary rule numbering |

## Decisions

1. **Integer state everywhere** (fixed point S = 4096 for Gray-Scott) so runs are exact and platform-independent; the
   real-arithmetic Gray-Scott is used only as a test reference. Alternative: double precision as in S057's register
   decision (rejected: exact integers make the reference steps exact).
2. **Gray-Scott "inspired"**: on rings of 6-12 cells the model grows and dies out rather than forming stable spots
   (observed in a prototype run during planning); reseeding a cell pair when max v < S / 16 keeps the rhythm going.
   This is a deliberate departure, stated in the spec; no claim about published patterns.
3. **Excitable medium on the pitch ring** rather than the time ring, so waves become pitch sweeps (two fronts
   diverging from the pacemaker pitch); pacemaker period >= ceil(P / 2) bounds simultaneous fronts to four.
4. **Second-order reversible rule** (Toffoli and Margolus describe the second-order technique as a general way to make
   any rule invertible; stated at bibliographic level). The palindrome makes the reversal audible and testable.
5. **Cyclic CA readable from notes**: bar 0 shows the whole state, later bars only advances.
6. **Coupled oscillators**: integer phases with additive pulses and absorption; with a linear phase variable the
   Mirollo-Strogatz synchronisation theorem (which assumes a concave state function) is NOT claimed to apply.
7. **Comparators**: existing `ca_rule30_rhythm`, `ca_rule90_texture`, `ca_rule110_melody`, `ca_rule184_pulse`,
   `life_texture` (first-order automata) and `polyrhythm_layers` (periodic layered rhythm).

## Musically meaningful vs arbitrary (honest assessment)

| Strategy | Meaningful aspect | Arbitrary choices |
|---|---|---|
| Gray-Scott rhythm | a rhythm that grows from a seed, fills the bar and decays, then restarts elsewhere | F, k, diffusion, threshold, reseed offset |
| Excitable ring | pitch waves spreading from a pacemaker note in both directions | 3 refractory states; period set |
| Reversible palindrome | an exact retrograde of the rhythm, computed by running the rule backwards | rule set; chord-tone mapping |
| Cyclic waves | travelling waves of state change across the bar; may fixate | number of states; pitch spacing |
| Coupled cells | three pulses that nudge each other, sometimes firing together | coupling values; voice thirds |

No aesthetic or perceptual claim is made; no listening evaluation was run.

## Provenance and licence

Original implementation, MIT; no code copied; papers cited by bibliographic record only; no network access at runtime.
