#pragma once
#include "midigenesis/core/json.h"

namespace mg::mcp {
inline Json performancePolicySchema(bool before) {
    auto s = Json::parse(R"js({"type":"object","additionalProperties":false,"properties":{
        "match":{"type":"object","additionalProperties":false,"properties":{
            "catalogue":{"type":"string","maxLength":32,"enum":["vl_register_aware","vl_spacing_targets","vl_assignment_motion","vl_common_tone","vl_contrary_outer","expect_repetition_avoidance","ii_guitar_voicing","search_interval_budget","expect_leap_compensation","expect_implication_realization","expect_controlled_surprise"]},
            "motion_limit":{"type":"integer","minimum":0,"maximum":127},
            "span_target":{"type":"integer","minimum":12,"maximum":21},
            "side":{"type":"string","maxLength":5,"enum":["upper","lower"]},
            "fragment":{"type":"array","minItems":2,"maxItems":2,"items":{"type":"integer","minimum":1,"maximum":4096}},
            "outside_fragment":{"type":"array","minItems":2,"maxItems":2,"items":{"type":"integer","minimum":1,"maximum":4096}},
            "xenakis_sieve":{"type":"boolean"},
            "pitch_class":{"type":"integer","minimum":0,"maximum":11},
            "voice":{"type":"string","enum":["highest","lowest","inner","single","upper_octave","lower_octave"],"maxLength":12},
            "pitch":{"type":"array","minItems":2,"maxItems":2,"items":{"type":"integer","minimum":0,"maximum":127}},
            "velocity":{"type":"array","minItems":2,"maxItems":2,"items":{"type":"integer","minimum":1,"maximum":127}},
            "window":{"type":"array","minItems":2,"maxItems":2,"items":{"type":"integer","minimum":0,"maximum":2147483647}},
            "duration":{"type":"array","minItems":2,"maxItems":2,"items":{"type":"integer","minimum":1,"maximum":2147483647}}
        }},
        "ax_register_exchange":{"type":"array","minItems":2,"maxItems":2,"items":{"type":"integer","minimum":0,"maximum":116}},
        "motif_fragmentation":{"type":"array","minItems":2,"maxItems":2,"items":{"type":"integer","minimum":1,"maximum":4096}},
        "tr_dropout":{"type":"array","minItems":2,"maxItems":2,"items":{"type":"integer","minimum":0,"maximum":2147483647}},
        "remove_matched":{"type":"boolean"},
        "transpose":{"type":"integer","minimum":-48,"maximum":48},
        "transpose_degrees":{"type":"integer","minimum":-21,"maximum":21},
        "invert":{"type":"integer","minimum":0,"maximum":127},
        "clamp_range":{"type":"array","minItems":2,"maxItems":2,"items":{"type":"integer","minimum":0,"maximum":127}},
        "map_keys":{"type":"array","minItems":1,"maxItems":128,"items":{"type":"array","minItems":2,"maxItems":2,"items":{"type":"integer","minimum":0,"maximum":127}}},
        "raise_below":{"type":"integer","minimum":0,"maximum":127},
        "lower_above":{"type":"integer","minimum":0,"maximum":127},
        "deduplicate":{"type":"boolean"},
        "keep_range":{"type":"array","minItems":2,"maxItems":2,"items":{"type":"integer","minimum":0,"maximum":127}},
        "min_duration":{"type":"integer","minimum":1,"maximum":2147483647},
        "max_duration":{"type":"integer","minimum":1,"maximum":2147483647},
        "min_velocity":{"type":"integer","minimum":1,"maximum":127},
        "max_velocity":{"type":"integer","minimum":1,"maximum":127},
        "silence":{"type":"array","minItems":1,"maxItems":128,"items":{"type":"array","minItems":2,"maxItems":2,"items":{"type":"integer","minimum":0,"maximum":2147483647}}},
        "drop_keys":{"type":"array","minItems":1,"maxItems":128,"items":{"type":"integer","minimum":0,"maximum":127}},
        "scope":{"type":"string","enum":["selection","changed"],"maxLength":9}
    }})js").value();
    if (before) s["properties"]["scope"]["enum"]=JsonArray{"selection"};
    else s["properties"]["join_touching"]=JsonObject{{"type","boolean"}};
    return s;
}
} // namespace mg::mcp
