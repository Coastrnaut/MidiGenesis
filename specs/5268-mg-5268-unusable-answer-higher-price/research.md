# Research: MG-5268

Everything was read in the code at 1076b5a884 (MG-5239's branch) on 2026-12-28. Nothing was looked up outside.

## R1. Which name does an answer give, and when?

- **Decision**: use the answer's `model` field, and compare it through `billedModel`, so that a dated name of the asked model counts as the asked model.
- **Rationale**: MG-5239 (FR-030) keeps the name for a damaged answer, for one that broke off after its start and for the other connections. A pure error of the service names no model.
- **Alternatives considered**: a new field "answered by" beside it; one more thing to keep in step, with the same content.

## R2. What is "the worst case at the other model's prices"?

- **Decision**: the held tokens and the usable counts stay as they are; only the price list changes. When the request was held at the price for storing a prompt, the storing price of the other model is used too.
- **Rationale**: `bookAnswer` (MG-5239) already does it so for the key. The batch keeps only tokens and cost of its worst case, not the request, so the function must work from those.
- **Alternatives considered**: ask for the estimate again from the request (as MG-5239's guard in the session does). The batch has no request at that point.

## R3. Why not `bookAnswer` in the studio as well?

- **Decision**: a function of its own, with a shared helper.
- **Rationale**: for an unknown price `bookAnswer` takes the highest known price (ruling 469, for a run that then stops). The studio keeps the reservation (rulings 452 and 454). A switch inside `bookAnswer` would make a mistake easy.
- **Alternatives considered**: `bookAnswer` with a flag.

## R4. Can the higher sum lower a limit anywhere?

- **Decision**: no. The function starts from the sum at the asked price and replaces it only by a higher one.
- **Rationale**: a cheaper model's name would otherwise bring the amount below the reservation. This is the fault that MG-5239 found in the session.

## R5. The song project's record

- **Decision**: write the higher amount as the attempt's use.
- **Rationale**: a reservation can't be raised afterwards. MG-5240 chose this for a high count, and readers of the record already show such an attempt as "more than reserved".
- **Alternatives considered**: a second reservation for the difference; it would count as one more request.

## R6. The reason's words

- **Decision**: the beginning is "usage not reported; worst case counted; ". Behind it "cost unknown: no price for X, which answered; " or, at the end, "; another model answered, the higher price is booked".
- **Rationale**: both phrases exist (MG-4969, MG-1329). "Counted" replaces "charged" because the program doesn't know what the provider bills; the approved guide and the neighbouring reasons already say "counted".
