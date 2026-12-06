// MG-674 (R6-017): shared fixtures of the plan-brief conflict tests (scripted mock planner replies; nothing is sent).
#pragma once
#include <string>

#include "midigenesis/ai/provider.h"
#include "midigenesis/orchestration/llm_song_plan.h"

namespace r6pb {

inline std::string plan(const std::string& bpm, const std::string& meter) {
    return "MGL 1\nCOMPOSITION \"Conflict study\"\nKEY A_MINOR\nTEMPO " + bpm + "\nMETER " + meter +
           "\nSECTION A 8 BARS { TYPE VERSE; ENERGY 0.4 }\nSECTION B 8 BARS { TYPE CHORUS; ENERGY 0.7 }\nHARMONY main { Am | F | C | G }\n"
           "TRACK BASS { ENGINE bass_octave; ROLE BASS; REGISTER A1..A2 }\nTRACK KEYS { ENGINE comp_block; ROLE PIANO }\n";
}

inline mg::ai::StructuredResponse reply(std::string text) {
    mg::ai::StructuredResponse r;
    r.ok = true;
    r.text = std::move(text);
    r.stopReason = mg::ai::StopReason::EndTurn;
    r.model = "scripted-model";
    return r;
}

// The brief: 84 BPM in 3/4.
inline mg::orch::PlanDraft brief() {
    mg::orch::PlanDraft d = mg::orch::defaultPlanDraft();
    d.name = "Brief";
    d.brief.prompt = "A slow waltz for piano and bass.";
    d.brief.tempoBpm = 84;
    d.brief.meterNumerator = 3;
    d.brief.meterDenominator = 4;
    return d;
}

struct StepClock {
    std::int64_t ms = 1700000000000;
    mg::ws::UtcTime operator()() { ms += 1000; return mg::ws::UtcTime{ms}; }
};

}  // namespace r6pb
