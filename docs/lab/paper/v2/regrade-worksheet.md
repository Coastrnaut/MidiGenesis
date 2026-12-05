# Paper v2 regrade worksheet (RP-184, 2026-12-05)

Fill after R6-090 from the claim table, family table and release manifest, then read the grade off by
`decision-rules.md` (frozen; sha256 in `specs/rp-184-paper-v2-prebuild/status.md`). Machine-readable copy with every
column: `regrade-worksheet.csv`. No result is filled in: Round 6 has produced none at the time of writing.

Reasons: 80; family reasons (an entry can strengthen them): 16; listing-only (can only be weakened): 49; unmapped (unmoved by Round 6): 15.

Columns: now = round 2 grade (G-1 for reasons; claim-strength.md for claims); links = direct/counted; flags: c = conceded, d = design property. Branch grades assume every other entry on the reason passes and a family
support that passes M-1, M-3 and M-4; `robust`/`mixed` is the E39 label (M-2). `list fail` = a listing entry
ends contrary or fails its invariant (W-2/L-2). Empty columns (`outcome`, `adj p`, `status`, `after`) are filled
after R6-090; `after` is computed by C-1 over all mapped entries, not read from one branch.

## C01 (now B; cap B; reachable by rule: best B, worst C)

| Reason | now | links | flags | family entries | listing entries | rules | if support robust / mixed | if null | if contrary | if not run | if list fail | outcome | adj p | status | after |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| C01-R1 | A | 5/5 | - | - | E42 E57 E65 | W-1..W-3 | n/a | n/a (no family entry) | n/a (no family entry) | A (claim B) | B (claim B) | | | | |
| C01-R2 | A | 2/5 | - | - | E05 E49 E50 E56 E57 E58 | W-1..W-3 L-1..L-2 OPT | n/a | n/a (no family entry) | n/a (no family entry) | A (claim B) | B (claim B) | | | | |
| C01-R3 | B | 1/5 | c | E63 | E42 E52 | O-1..O-6 M-1..M-4 W-1..W-3 L-1..L-2 | B (claim B) / B (claim B) | B (claim B) | C (claim C) | B (claim B) | B (claim B) | | | | |
| C01-R4 | A | 4/4 | - | E52 | E63 | O-1..O-6 M-1..M-4 L-1..L-2 | A (claim B) / A (claim B) | B (claim B) | C (claim C) | A (claim B) | B (claim B) | | | | |

Support predicate (C01-R3): E63: holm_p < 0.05 and lower_95(heldout_rate - tuning_rate) > -0.15

Support predicate (C01-R4): E52: holm_p < 0.05 and notes_only_clear_accuracy > 0.90

## C02 (now B; cap B; reachable by rule: best B, worst C)

| Reason | now | links | flags | family entries | listing entries | rules | if support robust / mixed | if null | if contrary | if not run | if list fail | outcome | adj p | status | after |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| C02-R1 | A | 5/5 | - | E02 | - | O-1..O-6 M-1..M-4 | A (claim B) / A (claim B) | B (claim B) | C (claim C) | A (claim B) | n/a | | | | |
| C02-R2 | A | 3/3 | - | - | - | U-1 | unmoved by Round 6 | | | | | | | | A |
| C02-R3 | A | 4/5 | - | - | E17 E51 | W-1..W-3 L-1..L-2 | n/a | n/a (no family entry) | n/a (no family entry) | A (claim B) | B (claim B) | | | | |
| C02-R4 | A | 6/7 | - | - | E29 E50 E56 E57 E59 E65 | W-1..W-3 L-1..L-2 OPT | n/a | n/a (no family entry) | n/a (no family entry) | A (claim B) | B (claim B) | | | | |

Support predicate (C02-R1): E02: holm_p < 0.05 and hl_shift(full - flat) > 0 on notes-only brief-level form adherence

## C03 (now B; cap B; reachable by rule: best B, worst B)

| Reason | now | links | flags | family entries | listing entries | rules | if support robust / mixed | if null | if contrary | if not run | if list fail | outcome | adj p | status | after |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| C03-R1 | B | 1/7 | - | - | E41 E51 | W-1..W-3 | n/a | n/a (no family entry) | n/a (no family entry) | B (claim B) | B (claim B) | | | | |
| C03-R2 | A | 4/4 | - | - | E03 | L-1..L-2 | n/a | n/a (no family entry) | n/a (no family entry) | A (claim B) | B (claim B) | | | | |
| C03-R3 | B | 1/4 | - | - | E42 | W-1..W-3 | n/a | n/a (no family entry) | n/a (no family entry) | B (claim B) | B (claim B) | | | | |
| C03-R4 | B | 0/6 | - | - | E01 E49 | W-1..W-3 OPT | n/a | n/a (no family entry) | n/a (no family entry) | B (claim B) | B (claim B) | | | | |

## C04 (now B; cap none; reachable by rule: best A, worst C)

| Reason | now | links | flags | family entries | listing entries | rules | if support robust / mixed | if null | if contrary | if not run | if list fail | outcome | adj p | status | after |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| C04-R1 | A | 2/7 | - | - | - | U-1 | unmoved by Round 6 | | | | | | | | A |
| C04-R2 | A | 3/8 | - | - | - | U-1 | unmoved by Round 6 | | | | | | | | A |
| C04-R3 | B | 1/4 | - | E47 | E48 | O-1..O-6 M-1..M-4 W-1..W-3 | A (claim A) / B (claim B) | B (claim B) | C (claim C) | B (claim B) | B (claim B) | | | | |
| C04-R4 | A | 2/3 | - | - | E06 | L-1..L-2 | n/a | n/a (no family entry) | n/a (no family entry) | A (claim B) | B (claim B) | | | | |

Support predicate (C04-R3): E47: holm_p < 0.05 (family C04-R3, computed in R6-090) and hodges_lehmann_shift > 0 over the 24 song differences

## C05 (now B; cap none; reachable by rule: best B, worst C)

| Reason | now | links | flags | family entries | listing entries | rules | if support robust / mixed | if null | if contrary | if not run | if list fail | outcome | adj p | status | after |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| C05-R1 | B | 1/4 | c | - | E34 E36 E48 E56 | W-1..W-3 | n/a | n/a (no family entry) | n/a (no family entry) | B (claim B) | B (claim B) | | | | |
| C05-R2 | A | 2/3 | - | E05 | - | O-1..O-6 M-1..M-4 | A (claim B) / A (claim B) | B (claim B) | C (claim C) | A (claim B) | n/a | | | | |
| C05-R3 | A | 4/5 | - | E50 | E05 E35 E49 | O-1..O-6 M-1..M-4 W-1..W-3 L-1..L-2 OPT | A (claim B) / A (claim B) | B (claim B) | C (claim C) | A (claim B) | B (claim B) | | | | |
| C05-R4 | B | 4/4 | c | - | - | U-1 | unmoved by Round 6 | | | | | | | | B |

Support predicate (C05-R2): E05: holm_p < 0.05 and false_pass_rate < 0.05

Support predicate (C05-R3): E50: holm_p < 0.05 and mean_code_difference(C - B) > 0

## C06 (now B; cap none; reachable by rule: best B, worst C)

| Reason | now | links | flags | family entries | listing entries | rules | if support robust / mixed | if null | if contrary | if not run | if list fail | outcome | adj p | status | after |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| C06-R1 | A | 3/3 | - | E29 | E47 E50 E58 | O-1..O-6 M-1..M-4 W-1..W-3 L-1..L-2 OPT | A (claim B) / A (claim B) | B (claim B) | C (claim C) | A (claim B) | B (claim B) | | | | |
| C06-R2 | B | 5/6 | c | - | - | U-1 | unmoved by Round 6 | | | | | | | | B |
| C06-R3 | A | 6/8 | - | - | E29 | L-1..L-2 OPT | n/a | n/a (no family entry) | n/a (no family entry) | A (claim B) | B (claim B) | | | | |
| C06-R4 | A | 4/5 | - | - | E29 E34 E36 E47 E48 | W-1..W-3 L-1..L-2 OPT | n/a | n/a (no family entry) | n/a (no family entry) | A (claim B) | B (claim B) | | | | |

Support predicate (C06-R1): E29: holm_p < 0.05 and hl_shift(L - O) > 0 on the anytime AUC (evaluations 1-12)

## C07 (now C; cap none; reachable by rule: best C, worst C)

| Reason | now | links | flags | family entries | listing entries | rules | if support robust / mixed | if null | if contrary | if not run | if list fail | outcome | adj p | status | after |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| C07-R1 | B | 1/4 | - | - | E06 E60 | W-1..W-3 L-1..L-2 | n/a | n/a (no family entry) | n/a (no family entry) | B (claim C) | B (claim C) | | | | |
| C07-R2 | C | 1/5 | d | - | E08 | L-1..L-2 OPT | n/a | n/a (no family entry) | n/a (no family entry) | C (claim C) | C (claim C) | | | | |
| C07-R3 | C | 0/3 | - | E06 | E34 E36 | O-1..O-6 M-1..M-4 W-1..W-3 | B (claim C) / C (claim C) | C (claim C) | C (claim C) | C (claim C) | C (claim C) | | | | |
| C07-R4 | A | 2/4 | - | - | - | U-1 | unmoved by Round 6 | | | | | | | | A |

Support predicate (C07-R3): E06: holm_p < 0.05 and adjacent_false_refusal_rate < 0.1

## C08 (now B; cap B; reachable by rule: best B, worst B)

| Reason | now | links | flags | family entries | listing entries | rules | if support robust / mixed | if null | if contrary | if not run | if list fail | outcome | adj p | status | after |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| C08-R1 | B | 1/3 | - | - | E07 | W-1..W-3 OPT | n/a | n/a (no family entry) | n/a (no family entry) | B (claim B) | B (claim B) | | | | |
| C08-R2 | B | 1/4 | - | - | E07 | W-1..W-3 OPT | n/a | n/a (no family entry) | n/a (no family entry) | B (claim B) | B (claim B) | | | | |
| C08-R3 | B | 1/4 | - | - | - | U-1 | unmoved by Round 6 | | | | | | | | B |
| C08-R4 | B | 4/4 | c | - | E07 | W-1..W-3 OPT | n/a | n/a (no family entry) | n/a (no family entry) | B (claim B) | B (claim B) | | | | |

## C09 (now C; cap C; reachable by rule: best C, worst C)

| Reason | now | links | flags | family entries | listing entries | rules | if support robust / mixed | if null | if contrary | if not run | if list fail | outcome | adj p | status | after |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| C09-R1 | C | 0/3 | - | E08 | - | O-1..O-6 M-1..M-4 OPT | B (claim C) / C (claim C) | C (claim C) | C (claim C) | C (claim C) | n/a | | | | |
| C09-R2 | A | 3/5 | - | - | E08 | L-1..L-2 OPT | n/a | n/a (no family entry) | n/a (no family entry) | A (claim C) | B (claim C) | | | | |
| C09-R3 | A | 2/4 | - | - | - | U-1 | unmoved by Round 6 | | | | | | | | A |
| C09-R4 | C | 0/3 | - | - | - | U-1 | unmoved by Round 6 | | | | | | | | C |

Support predicate (C09-R1): E08: holm_p < 0.05 and loss_count == 0

## C10 (now C; cap C; reachable by rule: best C, worst C)

| Reason | now | links | flags | family entries | listing entries | rules | if support robust / mixed | if null | if contrary | if not run | if list fail | outcome | adj p | status | after |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| C10-R1 | A | 3/6 | - | - | E15 | W-1..W-3 OPT | n/a | n/a (no family entry) | n/a (no family entry) | A (claim C) | B (claim C) | | | | |
| C10-R2 | A | 2/6 | - | - | - | U-1 | unmoved by Round 6 | | | | | | | | A |
| C10-R3 | A | 6/8 | - | - | E15 E34 | W-1..W-3 OPT | n/a | n/a (no family entry) | n/a (no family entry) | A (claim C) | B (claim C) | | | | |
| C10-R4 | A | 2/4 | - | - | E15 | W-1..W-3 OPT | n/a | n/a (no family entry) | n/a (no family entry) | A (claim C) | B (claim C) | | | | |

## C11 (now C; cap C; reachable by rule: best C, worst C)

| Reason | now | links | flags | family entries | listing entries | rules | if support robust / mixed | if null | if contrary | if not run | if list fail | outcome | adj p | status | after |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| C11-R1 | A | 2/6 | - | - | E56 E58 | W-1..W-3 | n/a | n/a (no family entry) | n/a (no family entry) | A (claim C) | B (claim C) | | | | |
| C11-R2 | B | 4/5 | c | - | E35 | W-1..W-3 | n/a | n/a (no family entry) | n/a (no family entry) | B (claim C) | B (claim C) | | | | |
| C11-R3 | A | 3/4 | - | - | E13 | W-1..W-3 | n/a | n/a (no family entry) | n/a (no family entry) | A (claim C) | B (claim C) | | | | |
| C11-R4 | A | 3/4 | - | - | E13 E14 | W-1..W-3 | n/a | n/a (no family entry) | n/a (no family entry) | A (claim C) | B (claim C) | | | | |

## C12 (now B; cap B; reachable by rule: best B, worst B)

| Reason | now | links | flags | family entries | listing entries | rules | if support robust / mixed | if null | if contrary | if not run | if list fail | outcome | adj p | status | after |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| C12-R1 | B | 5/10 | c | - | E13 E36 | W-1..W-3 | n/a | n/a (no family entry) | n/a (no family entry) | B (claim B) | B (claim B) | | | | |
| C12-R2 | A | 4/6 | - | - | E36 | W-1..W-3 | n/a | n/a (no family entry) | n/a (no family entry) | A (claim B) | B (claim B) | | | | |
| C12-R3 | B | 2/6 | c | - | E13 E14 | W-1..W-3 | n/a | n/a (no family entry) | n/a (no family entry) | B (claim B) | B (claim B) | | | | |
| C12-R4 | A | 5/7 | - | - | E29 | L-1..L-2 OPT | n/a | n/a (no family entry) | n/a (no family entry) | A (claim B) | B (claim B) | | | | |

## C13 (now B; cap none; reachable by rule: best B, worst C)

| Reason | now | links | flags | family entries | listing entries | rules | if support robust / mixed | if null | if contrary | if not run | if list fail | outcome | adj p | status | after |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| C13-R1 | B | 1/8 | c | E43 E59 | E09 E41 E44 E51 E52 E57 E64 | O-1..O-6 M-1..M-4 C-2 W-1..W-3 L-1..L-2 | B (claim B) / B (claim B) | B (claim B) | C (claim C) | B (claim B) | B (claim B) | | | | |
| C13-R2 | A | 5/7 | - | - | E39 E59 | W-1..W-3 L-1..L-2 | n/a | n/a (no family entry) | n/a (no family entry) | A (claim B) | B (claim B) | | | | |
| C13-R3 | A | 2/5 | - | E10 | - | O-1..O-6 M-1..M-4 | A (claim B) / A (claim B) | B (claim B) | C (claim C) | A (claim B) | n/a | | | | |
| C13-R4 | A | 3/9 | - | - | E09 E39 E44 E64 | W-1..W-3 | n/a | n/a (no family entry) | n/a (no family entry) | A (claim B) | B (claim B) | | | | |

Support predicate (C13-R1): E43: holm_p < 0.05 (family C13-R1, computed in R6-090) and hodges_lehmann_shift > 0 on the 12 holdout songs || E59: holm_p < 0.05 and composite_auc > 0.75 against every trivial generator

Support predicate (C13-R3): E10: holm_p < 0.05 and hl_shift(unguarded_share - random_share) > 0

## C14 (now B; cap B; reachable by rule: best B, worst B)

| Reason | now | links | flags | family entries | listing entries | rules | if support robust / mixed | if null | if contrary | if not run | if list fail | outcome | adj p | status | after |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| C14-R1 | B | 1/2 | - | - | E11 E44 | W-1..W-3 | n/a | n/a (no family entry) | n/a (no family entry) | B (claim B) | B (claim B) | | | | |
| C14-R2 | A | 2/5 | - | - | E11 E44 | W-1..W-3 | n/a | n/a (no family entry) | n/a (no family entry) | A (claim B) | B (claim B) | | | | |
| C14-R3 | B | 1/4 | - | - | E04 | L-1..L-2 | n/a | n/a (no family entry) | n/a (no family entry) | B (claim B) | B (claim B) | | | | |
| C14-R4 | B | 0/4 | - | - | E11 E39 | W-1..W-3 | n/a | n/a (no family entry) | n/a (no family entry) | B (claim B) | B (claim B) | | | | |

## C15 (now B; cap B; reachable by rule: best B, worst C)

| Reason | now | links | flags | family entries | listing entries | rules | if support robust / mixed | if null | if contrary | if not run | if list fail | outcome | adj p | status | after |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| C15-R1 | A | 5/5 | - | - | E51 | W-1..W-3 | n/a | n/a (no family entry) | n/a (no family entry) | A (claim B) | B (claim B) | | | | |
| C15-R2 | A | 4/4 | - | E04 | E43 | O-1..O-6 M-1..M-4 L-1..L-2 | A (claim B) / A (claim B) | B (claim B) | C (claim C) | A (claim B) | B (claim B) | | | | |
| C15-R3 | A | 3/5 | - | - | E02 E43 | L-1..L-2 | n/a | n/a (no family entry) | n/a (no family entry) | A (claim B) | B (claim B) | | | | |
| C15-R4 | A | 2/3 | - | - | E02 E41 E51 | W-1..W-3 L-1..L-2 | n/a | n/a (no family entry) | n/a (no family entry) | A (claim B) | B (claim B) | | | | |

Support predicate (C15-R2): E04: holm_p < 0.05 and mean_song_recall > 0.8

## C16 (now B; cap B; reachable by rule: best B, worst C)

| Reason | now | links | flags | family entries | listing entries | rules | if support robust / mixed | if null | if contrary | if not run | if list fail | outcome | adj p | status | after |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| C16-R1 | A | 4/4 | - | E03 | - | O-1..O-6 M-1..M-4 | A (claim B) / A (claim B) | B (claim B) | C (claim C) | A (claim B) | n/a | | | | |
| C16-R2 | A | 3/4 | - | - | - | U-1 | unmoved by Round 6 | | | | | | | | A |
| C16-R3 | A | 2/4 | - | - | E03 | L-1..L-2 | n/a | n/a (no family entry) | n/a (no family entry) | A (claim B) | B (claim B) | | | | |
| C16-R4 | A | 2/6 | - | - | - | U-1 | unmoved by Round 6 | | | | | | | | A |

Support predicate (C16-R1): E03: holm_p < 0.05 and median_rho > 0.9 for every parameter (intersection-union p)

## C17 (now B; cap none; reachable by rule: best B, worst C)

| Reason | now | links | flags | family entries | listing entries | rules | if support robust / mixed | if null | if contrary | if not run | if list fail | outcome | adj p | status | after |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| C17-R1 | A | 4/5 | - | - | E02 | L-1..L-2 | n/a | n/a (no family entry) | n/a (no family entry) | A (claim B) | B (claim B) | | | | |
| C17-R2 | B | 1/3 | c | - | E43 | L-1..L-2 | n/a | n/a (no family entry) | n/a (no family entry) | B (claim B) | B (claim B) | | | | |
| C17-R3 | A | 5/7 | - | E17 | E51 | O-1..O-6 M-1..M-4 W-1..W-3 | A (claim B) / A (claim B) | B (claim B) | C (claim C) | A (claim B) | B (claim B) | | | | |
| C17-R4 | A | 3/3 | - | - | E03 | L-1..L-2 | n/a | n/a (no family entry) | n/a (no family entry) | A (claim B) | B (claim B) | | | | |

Support predicate (C17-R3): E17: holm_p < 0.05 and hl_shift(boundary-aware - current) > 0

## C18 (now C; cap C; reachable by rule: best C, worst C)

| Reason | now | links | flags | family entries | listing entries | rules | if support robust / mixed | if null | if contrary | if not run | if list fail | outcome | adj p | status | after |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| C18-R1 | A | 3/4 | - | - | E31 | L-1..L-2 | n/a | n/a (no family entry) | n/a (no family entry) | A (claim C) | B (claim C) | | | | |
| C18-R2 | A | 2/4 | - | E31 | E04 E32 | O-1..O-6 M-1..M-4 L-1..L-2 | A (claim C) / A (claim C) | B (claim C) | C (claim C) | A (claim C) | B (claim C) | | | | |
| C18-R3 | C | 0/4 | - | - | E31 | L-1..L-2 | n/a | n/a (no family entry) | n/a (no family entry) | C (claim C) | C (claim C) | | | | |
| C18-R4 | A | 4/5 | - | E32 | E31 | O-1..O-6 M-1..M-4 L-1..L-2 | A (claim C) / A (claim C) | B (claim C) | C (claim C) | A (claim C) | B (claim C) | | | | |

Support predicate (C18-R2): E31: holm_p < 0.05 and hl_shift(A - B) > 0

Support predicate (C18-R4): E32: holm_p < 0.05 and mean_song_recall > 0.8 and false_flag_upper <= 0.1

## C19 (now B; cap B; reachable by rule: best B, worst B)

| Reason | now | links | flags | family entries | listing entries | rules | if support robust / mixed | if null | if contrary | if not run | if list fail | outcome | adj p | status | after |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| C19-R1 | B | 0/3 | - | - | - | U-1 | unmoved by Round 6 | | | | | | | | B |
| C19-R2 | A | 3/3 | - | - | E04 E32 | L-1..L-2 | n/a | n/a (no family entry) | n/a (no family entry) | A (claim B) | B (claim B) | | | | |
| C19-R3 | B | 1/4 | c | - | - | U-1 | unmoved by Round 6 | | | | | | | | B |
| C19-R4 | A | 4/7 | - | - | - | U-1 | unmoved by Round 6 | | | | | | | | A |

## C20 (now B; cap none; reachable by rule: best B, worst B)

| Reason | now | links | flags | family entries | listing entries | rules | if support robust / mixed | if null | if contrary | if not run | if list fail | outcome | adj p | status | after |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| C20-R1 | B | 3/8 | c | - | E01 E26 | W-1..W-3 OPT | n/a | n/a (no family entry) | n/a (no family entry) | B (claim B) | B (claim B) | | | | |
| C20-R2 | A | 4/4 | - | - | E41 E52 E58 | W-1..W-3 L-1..L-2 | n/a | n/a (no family entry) | n/a (no family entry) | A (claim B) | B (claim B) | | | | |
| C20-R3 | B | 4/4 | c | - | E01 E26 E39 E41 E49 | W-1..W-3 OPT | n/a | n/a (no family entry) | n/a (no family entry) | B (claim B) | B (claim B) | | | | |
| C20-R4 | B | 2/7 | c | - | E02 E26 E46 | W-1..W-3 L-1..L-2 | n/a | n/a (no family entry) | n/a (no family entry) | B (claim B) | B (claim B) | | | | |
