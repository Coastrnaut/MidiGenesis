# Contract: plan brief text (MG-1288)

`std::string orch::planBriefText(const PlanDraft& draft)`: the prompt, then one line per structured field in the order
Genre, Mood, Key, Tempo, Metre, Target duration, Instruments, Constraint..., Sections (bars). The Tempo line ("Tempo: N
BPM") is left out when `draft.defaults.tempo && draft.defaults.planDecides`; the Metre line ("Metre: N/D") when
`draft.defaults.metre && draft.defaults.planDecides`. Every other line is unchanged. `llmPlanRequest` and the started
session's stored brief both use this text.
