# Data Model: MG-2989

## WizardDialSteps
- creativity_stops: [30, 50, 70]; creativity_names: ["Restate", "As planned", "Free lead"]
- complexity_step: 5
- complexity_low, complexity_high: int, multiples of 5, 0 <= low <= 50 <= high <= 100 (FR-004); has_sections: bool
- Rules: snapCreativity(v) per R2; snapComplexity(v, steps) = clamp(round(v / 5) x 5, low, high).
