# Research: MG-238 Dynamical systems research

All six systems are implemented by original code from their published equations (equations are mathematics, not
copyrightable). Primary sources were located and their bibliographic records verified on 2026-11-30 through the
Crossref API (verification level "bibliographic record": claims below are limited to what the title, venue and the
standard equations establish; article text was not read). They are added to the register as S088-S094.

## Sources (register `docs/research/source-register.md`; feature map MG-238: S052, S055, S056, S057, S088-S094)

| Id | Source | Used for |
|---|---|---|
| S088 | O. E. Rössler (1976), An equation for continuous chaos, Physics Letters A 57(5):397-398, DOI 10.1016/0375-9601(76)90101-8 | Rössler flow; classical parameters a = b = 0.2, c = 5.7 (standard in later literature; not confirmed from the article text) |
| S089 | R. Thomas (1999), Deterministic chaos seen in terms of feedback circuits: analysis, synthesis, "labyrinth chaos", Int. J. Bifurcation and Chaos 9(10):1889-1905, DOI 10.1142/S0218127499001383 | cyclically symmetric flow dx/dt = sin y - b x (and cyclic); b = 0.208186 is a commonly used chaotic value |
| S090 | K. Ikeda (1979), Multiple-valued stationary state and its instability of the transmitted light by a ring cavity system, Optics Communications 30(2):257-261, DOI 10.1016/0030-4018(79)90090-7 | origin of the Ikeda ring-cavity map |
| S091 | S. M. Hammel, C. K. R. T. Jones, J. V. Moloney (1985), Global dynamical behavior of the optical field in a ring cavity, JOSA B 2(4):552, DOI 10.1364/JOSAB.2.000552 | the planar map form with parameter u used here (u = 0.9) |
| S092 | R. M. May (1976), Simple mathematical models with very complicated dynamics, Nature 261:459-467, DOI 10.1038/261459a0 | background for one-dimensional maps (tent map family); the rational-orbit property is elementary and proved below |
| S093 | M. H. Jensen, P. Bak, T. Bohr (1983), Complete devil's staircase, fractal dimension, and universality of mode-locking structure in the circle map, Phys. Rev. Lett. 50(21):1637-1639, DOI 10.1103/PhysRevLett.50.1637 | sine circle map and mode locking |
| S094 | B. V. Chirikov (1979), A universal instability of many-dimensional oscillator systems, Physics Reports 52(5):263-379, DOI 10.1016/0370-1573(79)90023-1 | standard map p' = p + K sin theta, theta' = theta + p' |

Existing mapped sources S052 (Xenakis), S055 (Voss and Clarke), S056 (Wolfram), S057 (Pearson) remain background
for mathematical/stochastic generation; none supplies a parameter used here.

## Decisions

1. **Integration**: classical RK4, fixed step (Rössler 0.02, Thomas 0.05), fixed transient and sampling stride, double
   precision, fixed evaluation order. Rationale: simple, widely documented, deterministic per platform; the reference
   test at one tenth of the step bounds discretisation error over the musical horizon used in tests. Alternatives:
   adaptive RK45 (step sequence depends on tolerances; harder to reproduce), fixed-point arithmetic (needs a
   custom sine; rejected as unnecessary complexity). Limitation: chaotic orbits are not bit-reproducible across
   compilers/flags; only per-platform determinism is claimed.
2. **Exact tent map**: on x = p / q with q odd, T(p) = q - |q - 2p| maps 1..q-1 into itself (2p is never q), so the orbit is
   exact and eventually periodic (finite state). This avoids the floating tent map's collapse to 0 (doubling exhausts
   binary digits) and gives a checkable property. Proof of closure: if 2p < q then T = 2p in 2..q-1; if 2p > q then
   T = 2q - 2p in 2..q-1.
3. **Circle map**: K = 0.95 < 1 keeps the lift a strictly increasing homeomorphism (derivative 1 - K cos(2 pi theta) > 0);
   Omega <= 0.62 keeps per-step advance below 1 so at most one onset per step; onsets count integer crossings exactly.
4. **Declared bounds** (clarified in spec) contain the attractors with margin; clamping guarantees register safety even
   if a transient leaves them.
5. **Comparators**: `rossler_melody` (y-coordinate as legato pitch), `lorenz_two_voice`, `logistic_melody`,
   `tent_map_rhythm` (floating tent map gating sixteenths), `henon_melody`, `poisson_onsets`.

## Musically meaningful vs arbitrary (honest assessment)

| Strategy | Meaningful aspect | Arbitrary choices |
|---|---|---|
| Rössler spikes | the slow spiral in x gives a rising/falling contour; the rare z spikes give sparse accents in a second voice | threshold z > 1; zone split |
| Thomas rotation | cyclic symmetry makes the dominant coordinate rotate among three registers | equal thirds; per-third quantisation |
| Ikeda dynamics | coupled pitch and loudness from one 2-D orbit | bounds and velocity range 50-113 |
| Tent rational rhythm | an exactly periodic (after transient) rhythm of 1-4 half beats derived from a rational orbit | q set; IOI formula |
| Circle-map lock | mode locking gives regular rhythms whose density is the rotation number | K, the Omega set |
| Standard-map two voice | area preservation: orbits neither settle nor escape, giving wandering but bounded dyads | K set; dyad mapping |

No aesthetic or perceptual claim is made; no listening evaluation was run.

## Provenance and licence

Original implementation, MIT; no code copied; papers cited by bibliographic record only; no network access at runtime.
