#include "midigenesis/generators/inplace_repitch.h"
#include "midigenesis/generators/performance_edit.h"

#include "performance_curves.h"
#include "performance_windows.h"
#include "performance_selection.h"
#include "midigenesis/generators/minimalism_phase.h"
#include <iterator>
#include "midigenesis/generators/rhythm_grammar.h"
#include "midigenesis/generators/orchestration_textures.h"
#include <array>
#include <limits>
#include <tuple>
#include "midigenesis/generators/pipeline.h"
#include <algorithm>
#include <cmath>
#include <map>
#include <numeric>
#include "midigenesis/generators/transition_generation.h"

#include "midigenesis/core/portable_math.h"
#include "midigenesis/generators/expression_generation.h"
#include "midigenesis/generators/generators.h"
#include "midigenesis/generators/groove_algorithms.h"
#include "midigenesis/generators/motif_transforms.h"
#include "midigenesis/generators/narrative_energy.h"
#include "midigenesis/generators/spectral_mappings.h"

namespace mg::gen {
Json policyEditors() {
    return JsonObject{
        {"match","intersect pitch, pitch_class, velocity, duration, window, voice, catalogue (vl_common_tone, vl_register_aware, vl_spacing_targets, vl_assignment_motion, vl_contrary_outer, expect_repetition_avoidance, ii_guitar_voicing, search_interval_budget, expect_leap_compensation, expect_implication_realization, expect_controlled_surprise), fragment or outside_fragment [first,count], xenakis_sieve membership, indices [1-based note indices of the lane and section] (MG-3641)"},
        {"ax_register_exchange","[lower,upper] swap two disjoint octave bands starting at these MIDI keys"},
        {"motif_fragmentation","[first,count] retain selected onset groups, optionally transpose survivors"},
        {"tr_dropout","[from_tick,min_key] remove selected upper attacks from local tick onward"},
        {"join_touching","true with match.catalogue=vl_common_tone as a standalone policy, same pitch, rank, velocity and touching endpoints"},
        {"remove_matched","true with match only, never remove the entire section lane"},
        {"transpose","semitones -48..48"}, {"transpose_degrees","diatonic steps -21..21, declared key"},
        {"invert","MIDI axis"}, {"clamp_range","[low,high], at least 12 keys"},
        {"map_keys","[[old key,new key], ...], simultaneous replacement"},
        {"raise_below","raise one octave below this MIDI key"},
        {"lower_above","lower one octave above this MIDI key"},
        {"deduplicate","true, exact matches only"}, {"keep_range","inclusive [low,high]"},
        {"min_duration","minimum ticks"}, {"max_duration","maximum ticks"},
        {"min_velocity","minimum attack velocity"}, {"max_velocity","maximum attack velocity"},
        {"silence","[[start,end], ...], local ticks, contained notes only"},
        {"drop_keys","array of MIDI keys"}};
}

Result<PolicyResult> applyPolicy(const Json& policy, const Json& context, int length,
                                 const std::set<int>& selected, JsonArray& notes) {
    using Row = std::array<int,4>;
    const auto bounded=[](const Json& n,int lo,int hi){return n.isInt() && n.asInt()>=lo && n.asInt()<=hi;};
    using ResultType = Result<PolicyResult>;
    auto invalid=[](const std::string& why) {return ResultType::fail("chart.morph.policy",why);};
    const auto known=policyEditors();
    if (!policy.isObject() || policy.size()==0) return invalid("Choose one or more named editors");
    for (const auto& [key,value]:policy.asObject())
        if (key!="scope" && !known.contains(key)) return invalid("Unknown editor: "+key);
    if (policy.contains("scope") && (policy.size()==1 ||
        (policy["scope"].asString()!="changed" && policy["scope"].asString()!="selection")))
        return invalid("Use scope selection or changed with at least one rule");
    // Manual catalogue actions use immutable attack groups, never generated notes.
    const bool swapBands=policy.contains("ax_register_exchange");
    const bool trim=policy.contains("motif_fragmentation");
    const bool dropout=policy.contains("tr_dropout");
    if (swapBands || trim || dropout) {
        const auto name=swapBands?"ax_register_exchange":trim?"motif_fragmentation":"tr_dropout";
        const auto& args=policy[name];
        const bool shift=trim && policy.contains("transpose");
        if (policy.size()!=1u+static_cast<unsigned>(shift)+static_cast<unsigned>(policy.contains("scope")) ||
            !args.isArray() || args.size()!=2)
            return invalid("Use one catalogue action with two integer arguments");
        if (!gen::GeneratorRegistry::builtin().enabled(name)) return invalid("Disabled catalogue action");
        if ((!trim || shift) && context["channel"].asInt()==9) return invalid("Keep percussion register fixed");
        const auto& a=args.asArray()[0];
        const auto& b=args.asArray()[1];
        if (swapBands && (!bounded(a,0,116) || !bounded(b,0,116) || b.asInt()-a.asInt()<12 ||
                          (b.asInt()-a.asInt())%12!=0))
            return invalid("Choose two ascending MIDI octave starts of the same pitch class in 0..116");
        if (dropout && (!bounded(a,0,length-1) || !bounded(b,0,127)))
            return invalid("Use a local tick within the section and a MIDI key");
        if (trim && (!bounded(a,1,4096) || !bounded(b,1,4096) ||
                     (shift && !bounded(policy["transpose"],-48,48))))
            return invalid("Choose positive first and count and an optional -48..48 semitone shift");
        std::map<int,std::vector<int>> attacks;
        for (int i:selected) {
            if (i<1 || i>static_cast<int>(notes.size())) return invalid("Invalid selected index");
            const auto& n=notes[i-1];
            if (!bounded(n["start"],0,length-1) || !bounded(n["pitch"],0,127))
                return invalid("Invalid source pitch or onset");
            attacks[static_cast<int>(n["start"].asInt())].push_back(i);
        }
        const int first=static_cast<int>(a.asInt()), second=static_cast<int>(b.asInt());
        if (trim && first-1+second>static_cast<int>(attacks.size()))
            return invalid("Fragment exceeds selected attack groups");
        PolicyResult output;
        int ordinal=0;
        for (const auto& [tick,indices]:attacks) {
            ++ordinal;
            for (int index:indices) {
                auto& note=notes[index-1];
                const int key=static_cast<int>(note["pitch"].asInt());
                if ((trim && (ordinal<first || ordinal>=first+second)) ||
                    (dropout && tick>=first && key>=second)) {
                    output.removed.emplace(index,name);
                    ++output.targetCount;
                    continue;
                }
                int delta=shift?static_cast<int>(policy["transpose"].asInt()):0;
                if (swapBands) {
                    if (key>=first && key<first+12) delta=second-first;
                    if (key>=second && key<second+12) delta=first-second;
                }
                if (!delta) continue;
                if (key+delta<0 || key+delta>127) return invalid("Shift outside MIDI range");
                note["pitch"]=key+delta;
                ++output.targetCount;
            }
        }
        if (output.removed.size()==notes.size()) return invalid("Keep at least one editable event in the section");
        return output;
    }
    const auto pair=[&](const Json& a,int hi) {
        return a.isArray() && a.size()==2 && bounded(a.asArray()[0],0,hi) && bounded(a.asArray()[1],0,hi);
    };
    for (auto key:{"clamp_range","keep_range"}) if (policy.contains(key)) {
        const auto& a=policy[key];
        if (!pair(a,127) || a.asArray()[1].asInt()-a.asArray()[0].asInt() <
            (std::string(key)=="clamp_range" ? 11 : 0)) return invalid("Invalid "+std::string(key));
    }
    for (auto key:{"min_duration","max_duration","min_velocity","max_velocity"})
        if (policy.contains(key) && !bounded(policy[key],1,std::string(key).ends_with("velocity")?127:length))
            return invalid("Invalid "+std::string(key));
    const auto lo=policy["min_velocity"].asInt(1), hi=policy["max_velocity"].asInt(127);
    const auto shortest=policy["min_duration"].asInt(1), longest=policy["max_duration"].asInt(length);
    if (lo>hi || shortest>longest) return invalid("Reversed limits");
    for (auto key:{"map_keys","drop_keys","silence"}) if (policy.contains(key) &&
        (!policy[key].isArray() || !policy[key].size() || policy[key].size()>128))
        return invalid("Expected 1..128 entries in "+std::string(key));
    std::map<int,int> mapping;
    for (const auto& p:policy["map_keys"].asArray()) {
        if (!pair(p,127) || !mapping.emplace(static_cast<int>(p.asArray()[0].asInt()),
                                             static_cast<int>(p.asArray()[1].asInt())).second)
            return invalid("Use one destination per supplied MIDI key");
    }
    std::set<int> drop;
    for (const auto& key:policy["drop_keys"].asArray())
        if (!bounded(key,0,127) || !drop.insert(static_cast<int>(key.asInt())).second)
            return invalid("Expected distinct MIDI keys");
    for (const auto& w:policy["silence"].asArray())
        if (!pair(w,length) || w.asArray()[0].asInt()>=w.asArray()[1].asInt())
            return invalid("Expected nonempty local tick windows");
    if (policy.contains("deduplicate") && !policy["deduplicate"].asBool()) return invalid("Use deduplicate=true");
    std::string mode;
    for (auto key:{"transpose","transpose_degrees","invert","clamp_range","map_keys","raise_below","lower_above"}) {
        if (!policy.contains(key)) continue;
        if (!mode.empty()) return invalid("Use one pitch editor per proposal");
        mode=key;
    }
    if (!mode.empty() && context["channel"].asInt()==9) return invalid("Keep drum pitches fixed");
    gen::Context ctx;
    gen::PipelineTransform op;
    op.name=mode;
    if (mode=="transpose") {
        if (!bounded(policy[mode],-48,48)) return invalid("Use -48..48 semitones");
        op.args["semitones"]=policy[mode].asDouble();
    } else if (mode=="transpose_degrees") {
        if (!context["key_declared"].asBool() || !bounded(policy[mode],-21,21))
            return invalid("Scale steps require a declared key and -21..21 steps");
        ctx.key.tonic=static_cast<int>(context["tonic_pc"].asInt());
        ctx.key.scale=context["scale"].asString();
        op.args["steps"]=policy[mode].asDouble();
    } else if (mode=="clamp_range") {
        op.args["low"]=policy[mode].asArray()[0].asDouble();
        op.args["high"]=policy[mode].asArray()[1].asDouble();
    } else if (mode=="invert" || mode=="raise_below" || mode=="lower_above") {
        if (!bounded(policy[mode],0,127)) return invalid("Use a MIDI key in 0..127");
        if (mode=="invert") op.args["axis"]=policy[mode].asDouble();
    }
    PolicyResult result;
    RandomStream rng(0);
    std::set<Row> seen;
    const auto& match=policy["match"];
    const bool join=policy.contains("join_touching");
    const bool catalogue=match.contains("catalogue");
    selection::Matches selectedByRule;
    if (catalogue) {
        if (context["channel"].asInt()==9) return invalid("Catalogue pitch selectors require a pitched lane");
        const auto found=selection::catalogue(match,notes,length);
        if (!found) return found.error();
        selectedByRule=found.value();
    }
    if (join && (!policy["join_touching"].asBool() || match["catalogue"].asString()!="vl_common_tone" ||
                 policy.size()!=(policy.contains("scope")?3u:2u)))
        return invalid("Use join_touching=true with vl_common_tone and no other action");
    const bool remove=policy.contains("remove_matched");
    if (remove && (!policy["remove_matched"].asBool() || !policy.contains("match") ||
                   policy.size()!=(policy.contains("scope")?3u:2u)))
        return invalid("remove_matched requires true and only a nonempty match predicate");
    std::map<int,std::set<int>> voices;
    std::set<int> fragment;
    std::set<int> pickedIndices;  // MG-3641: match.indices scopes an action (for example a transpose) to chosen notes
    if (policy.contains("match")) {
        if (!match.isObject() || !match.size() || policy.size()==(policy.contains("scope")?2u:1u))
            return invalid("Use a nonempty match and an explicit action");
        for (const auto& [key,value]:match.asObject()) {
            if (catalogue && (key=="catalogue" || key=="motion_limit" || key=="span_target" || key=="side")) continue;
            if (key=="fragment" || key=="outside_fragment") {
                if (match.contains("fragment") && match.contains("outside_fragment"))
                    return invalid("Choose either fragment or outside_fragment");
                if (!pair(value,4096) || value.asArray()[0].asInt()<1 || value.asArray()[1].asInt()<1)
                    return invalid("Use [first,count] with a one-based start and positive count");
                motif::Figure figure;
                figure.span=length;
                for (int i:selected) {
                    if (i<1 || i>static_cast<int>(notes.size())) return invalid("Invalid selected index");
                    const auto& n=notes[i-1];
                    figure.notes.push_back({i,n["start"].asInt(),n["duration"].asInt(),
                                            static_cast<int>(n["velocity"].asInt()),false});
                }
                // Use original ordinals as payloads. Keep all actual ticks
                // unchanged, including any rest before the retained range.
                const auto part=motif::fragment(figure,static_cast<std::size_t>(value.asArray()[0].asInt()-1),
                                                static_cast<std::size_t>(value.asArray()[1].asInt()));
                if (!part) return part.error();
                for (const auto& n:part->notes) fragment.insert(n.degree);
            } else if (key=="indices") {
                if (!value.isArray() || !value.size() || value.size()>4096)
                    return invalid("Use 1..4096 one-based note indices in match.indices");
                for (const auto& i:value.asArray())
                    if (!bounded(i,1,static_cast<int>(notes.size())) || !pickedIndices.insert(static_cast<int>(i.asInt())).second)
                        return invalid("match.indices needs distinct note indices of this lane and section");
            } else if (key=="xenakis_sieve") {
                if (!value.isBool() || context["channel"].asInt()==9)
                    return invalid("Choose true or false for pitch sieve membership in a pitched lane");
            } else if (key=="voice") {
                static const std::set<std::string> allowed{"highest","lowest","inner","single","upper_octave","lower_octave"};
                if (!allowed.contains(value.asString()) || context["channel"].asInt()==9)
                    return invalid("Choose a named voice in a pitched lane");
                for (const auto& n:notes)
                    voices[static_cast<int>(n["start"].asInt())].insert(static_cast<int>(n["pitch"].asInt()));
            } else if (key=="pitch_class") {
                if (!bounded(value,0,11) || context["channel"].asInt()==9)
                    return invalid("Use pitch_class 0..11 on a pitched lane");
            } else {
                if (key!="pitch" && key!="velocity" && key!="duration" && key!="window")
                    return invalid("Unknown match field: "+key);
                const bool window=key=="window";
                if (!pair(value,window || key=="duration" ? length : 127) ||
                    value.asArray()[0].asInt()+(window?1:0)>value.asArray()[1].asInt() ||
                    ((key=="velocity" || key=="duration") && value.asArray()[0].asInt()==0))
                    return invalid("Invalid match range: "+key);
            }
        }
    }
    // Resolve every target before mutating anything. Moving the top voice
    // cannot make the next voice become a second target at the same tick.
    const auto matches=[&](int index,const Json& n) {
        if (!policy.contains("match")) return true;
        if (catalogue && !selectedByRule.indices.contains(index)) return false;
        const int pitch=static_cast<int>(n["pitch"].asInt());
        for (const auto& [key,value]:match.asObject()) {
            if (catalogue && (key=="catalogue" || key=="motion_limit" || key=="span_target" || key=="side")) continue;
            if (key=="fragment" || key=="outside_fragment") {
                if (fragment.contains(index)!=(key=="fragment")) return false;
            } else if (key=="indices") {
                if (!pickedIndices.contains(index)) return false;
            } else if (key=="xenakis_sieve") {
                const bool inside=pitch%3==1 || pitch%4==2 || pitch%5==0;
                if (inside!=value.asBool()) return false;
            } else if (key=="voice") {
                const auto& keys=voices.at(static_cast<int>(n["start"].asInt()));
                const auto voice=value.asString();
                if (voice=="single" ? keys.size()!=1 : keys.size()<2) return false;
                if (voice=="highest" && pitch!=*keys.rbegin()) return false;
                if (voice=="lowest" && pitch!=*keys.begin()) return false;
                if (voice=="inner" && (pitch==*keys.begin() || pitch==*keys.rbegin())) return false;
                if (voice=="upper_octave" && !keys.contains(pitch-12)) return false;
                if (voice=="lower_octave" && !keys.contains(pitch+12)) return false;
            } else if (key=="pitch_class") {
                if (pitch%12!=value.asInt()) return false;
            } else {
                const bool time=key=="window";
                const auto v=n[time?"start":key].asInt();
                if (v<value.asArray()[0].asInt() || v>value.asArray()[1].asInt()) return false;
                if (time && n["duration"].asInt()>value.asArray()[1].asInt()-v) return false;
            }
        }
        return true;
    };
    std::set<int> targets;
    for (int i:selected)
        if (i>=1 && i<=static_cast<int>(notes.size()) && matches(i,notes[i-1])) targets.insert(i);
    result.targetCount=static_cast<int>(targets.size());
    if (join) {
        // Merge only selected contacts at the same pitch, rank and level.
        // Process backwards in time so a run of contacts retains its last release.
        std::vector<int> ordered(targets.begin(),targets.end());
        std::stable_sort(ordered.begin(),ordered.end(),[&](int a,int b){
            return notes[a-1]["start"].asInt()>notes[b-1]["start"].asInt();
        });
        std::map<int,int> ends;
        for (int index:ordered) {
            const int prior=selectedByRule.predecessor.at(index);
            if (!selected.contains(prior)) continue;
            const auto& before=notes[prior-1];
            const auto& next=notes[index-1];
            if (before["velocity"].asInt()!=next["velocity"].asInt()) continue;
            const auto tick=next["start"].asInt();
            const auto duration=next["duration"].asInt();
            if (duration<1 || duration>length-tick) return invalid("Invalid release at contact");
            ends[prior]=ends.contains(index) ? ends.at(index) : static_cast<int>(tick+duration);
            result.removed.emplace(index,"join_touching");
        }
        for (auto [index,end]:ends) if (!result.removed.contains(index))
            notes[index-1]["duration"]=end-notes[index-1]["start"].asInt();
        result.targetCount=static_cast<int>(result.removed.size());
        return result;
    }
    const auto included=[&](int i){return targets.contains(i);};
    const auto row=[](const Json& n)->Row {
        return {static_cast<int>(n["start"].asInt()),static_cast<int>(n["duration"].asInt()),
                static_cast<int>(n["pitch"].asInt()),static_cast<int>(n["velocity"].asInt())};
    };
    // Prefer an untouched event over an editable duplicate.
    for (int i=1;i<=static_cast<int>(notes.size());++i)
        if (!included(i)) seen.insert(row(notes[i-1]));
    for (int i=1;i<=static_cast<int>(notes.size());++i) {
        if (!included(i)) continue;
        auto& n=notes[i-1];
        if (!bounded(n["start"],0,length-1) || !bounded(n["duration"],1,length) ||
            n["start"].asInt()+n["duration"].asInt()>length || !bounded(n["pitch"],0,127) ||
            !bounded(n["velocity"],1,127)) return invalid("Invalid event before policy");
        const auto [start,duration,key,velocity]=row(n);
        if (!mode.empty() && !mapping.contains(key)) {
            int pitch=key;
            if (mode=="raise_below" || mode=="lower_above") {
                if (mode=="raise_below" && key<policy[mode].asInt()) pitch+=12;
                if (mode=="lower_above" && key>policy[mode].asInt()) pitch-=12;
            } else if (mode!="map_keys") {
                const auto moved=gen::applyPipelineTransform({Note{0,0,1,key,velocity}},gen::LayerType::Pitched,op,ctx,0,1,rng);
                if (!moved) return moved.error();
                if (moved->size()!=1) return invalid("Unexpected pitch mapping");
                pitch=moved->front().pitch;
            }
            if (pitch<0 || pitch>127) return invalid("Register shift outside MIDI range");
            mapping.emplace(key,pitch);
        }
        const int pitch=mode.empty()?key:mapping.at(key);
        n["pitch"]=pitch;
        std::string reason;
        if (remove) reason="remove_matched";
        else if (duration<shortest) reason="min_duration";
        else if (duration>longest) reason="max_duration";
        else if (velocity<lo) reason="min_velocity";
        else if (velocity>hi) reason="max_velocity";
        else if (drop.contains(pitch)) reason="drop_keys";
        else if (policy.contains("keep_range") && (pitch<policy["keep_range"].asArray()[0].asInt() ||
                 pitch>policy["keep_range"].asArray()[1].asInt())) reason="keep_range";
        for (const auto& w:policy["silence"].asArray())
            if (start>=w.asArray()[0].asInt() && start+duration<=w.asArray()[1].asInt()) reason="silence";
        if (reason.empty() && policy.contains("deduplicate") && !seen.insert(row(n)).second) reason="deduplicate";
        if (!reason.empty()) result.removed.emplace(i,reason);
    }
    if (result.removed.size()==notes.size()) return invalid("Keep at least one editable event in the section");
    return result;
}
static const PerformanceEditor* timingEditor(const std::string& id) {
    static const std::map<std::string, PerformanceEditor> editors{
        {"pc_breakbeat_variation", {"start","grid","delay non-downbeat kick by one free subdivision, keep the original offset"}},
        {"gv_ghost_variation", {"start duration","synchrony","align an existing quiet same-key precursor to a quarter beat before its anchor"}},
        {"bi_syncopated_anticipation", {"start duration","synchrony","align sustained pre-bar pickups and interior offbeat attacks"}},
        {"bi_call_response", {"start duration","synchrony","align sustained calls and half-beat responses after beat one"}},
        {"bi_chromatic_walk", {"start duration","synchrony","align two existing semitone steps approaching a barline target"}},
        {"ax_phase_shift", {"start duration","grid","align existing register pairs to subdivision grid and cap their gates"}},
        {"at_stride", {"start duration","grid","alternating octave and chord pulse alignment"}},
        {"at_ragtime_alternating", {"start duration","grid","alternating single and three-voice pulse alignment"}},
        {"at_waltz", {"start duration","grid","sustained downbeat and short upper chords on later pulses"}},
        {"at_sparse_comping_response", {"start duration","grid","late offbeat three or four voice chord alignment"}},
        {"mp_register_accumulation", {"start duration velocity","grid","align simultaneous supplied layers on half beats as the layer count rises"}},
        {"mp_additive_process", {"start duration velocity","grid","align half beats with staged existing accents"}},
        {"tr_rhythmic_thinning", {"start duration","grid","align existing attacks at doubling window intervals, never omit unmatched attacks"}},
    };
    const auto it=editors.find(id);
    return it==editors.end() ? nullptr : &it->second;
}

static const PerformanceEditor* passageEditor(const std::string& id) {
    static const std::map<std::string, PerformanceEditor> editors{
        {"ii_brass_call_response", {"duration velocity","handoff","alternate call and response levels with a half-beat breath"}},
        {"ot_antiphonal", {"duration velocity","handoff","existing paired attacks, alternating one or two bar dynamics"}},
        {"ot_sparse_to_dense", {"duration velocity","dynamics","four supplied register bands become active by section quarter"}},
        {"rg_additive_grouping", {"duration velocity","accent","existing additive group pulse accents and gate caps"}},
        {"rg_alternating_density", {"duration velocity","accent","sparse and dense accent masks on existing attacks"}},
        {"rg_complementary", {"duration velocity","accent","supplied attacks on the two complementary pulse layers"}},
        {"rg_cross_rhythm", {"duration velocity","accent","cross pulse accents on existing attacks, stronger match wins"}},
        {"rg_hemiola", {"duration velocity","accent","two-bar metric and triple accent masks on existing attacks"}},
        {"ii_piano_hands", {"duration velocity","dynamics","existing simultaneous hand spans, at most two left and three right"}},
        {"ii_string_divisi", {"duration velocity","dynamics","two or three simultaneous voices spaced 3 to 12 semitones apart"}},
        {"ot_octave_doubling", {"duration velocity","dynamics","balance existing octave pairs only, skip ambiguous middle voices"}},
        {"ot_register_partition", {"duration velocity","dynamics","three bands by supplied distinct pitch rank, bar, beat and half beat caps"}},
        {"ii_wind_breath", {"duration velocity","release","at least eight half beats to a breath, soften the last attack and leave a half beat where possible"}},
        {"ot_melody_foreground", {"velocity","dynamics","coincident top voice and support at least three semitones below"}},
        {"riser_build", {"duration velocity","dynamics","accelerating gate caps and levels on existing attacks before each fourth bar line"}},
        {"ornamented_phrase", {"start duration","grid","seeded quarter-beat delay on long attacks, fixed releases"}},
        {"mp_rhythmic_permutation", {"duration","release","next permutation of monophonic gates per bar if the whole permutation fits"}},
        {"motif_augmentation_cycle", {"duration","release","original, doubled, doubled gate groups bounded by next onset"}},
        {"rg_metric_displacement", {"start","grid","second half of section, odd half-beat delay where it fits without wrapping"}},
        {"mp_phase_shift", {"start duration","grid","drifting voice only, compress alternate bars starting with the second by N/(N+1) for N half beats"}},
        {"look_and_say_density", {"duration velocity","accent","term-length grid, matching attacks only"}},
        {"polyrhythm_layers", {"duration velocity","accent","a:b pulse matches, upper layer wins shared pulses"}},
    };
    const auto it = editors.find(id);
    return it == editors.end() ? nullptr : &it->second;
}

const char* editorSource(const std::string& id) {
    if (windows::editor(id)) return "window";
    if (timingEditor(id)) return "timing";
    if (passageEditor(id)) return "passage";
    if (curveEditor(id)) return "curve";
    const auto* e = editorFor(id);
    if (!e) return nullptr;
    if (repitchEditor(id)) return "repitch";
    for (const char* family : {"drum", "arp", "bass", "comp"})
        if (id.starts_with(family)) return family;
    return "table";
}

const std::vector<std::string>& policySelectorIds() {
    static const std::vector<std::string> ids{
        "vl_common_tone", "vl_register_aware", "vl_spacing_targets", "vl_assignment_motion", "vl_contrary_outer",
        "expect_repetition_avoidance", "ii_guitar_voicing", "search_interval_budget", "expect_leap_compensation",
        "expect_implication_realization", "expect_controlled_surprise"};
    return ids;
}

const std::vector<std::string>& policyActionIds() {
    static const std::vector<std::string> ids{"ax_register_exchange", "motif_fragmentation", "tr_dropout"};
    return ids;
}

const PerformanceEditor* editorFor(const std::string& id) {
    if (const auto* window=windows::editor(id)) return window;
    if (const auto* timing=timingEditor(id)) return timing;
    if (const auto* passage = passageEditor(id)) return passage;
    if (const auto* curve = curveEditor(id)) return curve;
    static const PerformanceEditor drum{"velocity","accent","match existing GM key and onset within one eighth of a grid step"};
    static const PerformanceEditor arp{"duration velocity","release","chord emphasis and gate only, no pitch or attack movement"};
    static const PerformanceEditor bass{"duration velocity","accent","cap gates and apply style accents at matching bass slots"};
    static const auto bassIds = bassStyles();
    if (id.starts_with("bass_") && std::find(bassIds.begin(), bassIds.end(), id.substr(5)) != bassIds.end()) return &bass;
    static const PerformanceEditor chord{"duration velocity","release","gate and accent only, matching supplied chord voices"};
    static const auto compIds = compStyles();
    if (id.starts_with("comp_") && std::find(compIds.begin(), compIds.end(), id.substr(5)) != compIds.end()) return &chord;
    static const auto styles = drumStyles();
    static const auto patterns = arpPatterns();
    if (id.starts_with("drums_") && std::find(styles.begin(), styles.end(), id.substr(6)) != styles.end()) return &drum;
    if (id.starts_with("arp_") && std::find(patterns.begin(), patterns.end(), id.substr(4)) != patterns.end()) return &arp;
    static const std::map<std::string, PerformanceEditor> editors{
        {"ex_accent_shaping", {"velocity","accent","existing attacks"}},
        {"ex_phrase_crescendo", {"velocity","dynamics","existing attacks"}},
        {"ex_articulation_contrast", {"duration","release","existing gates"}},
        {"ex_ensemble_timing", {"start duration","synchrony","non-barline beats"}},
        {"ex_cadence_ritardando", {"start duration","grid","cadence bars"}},
        {"ex_rubato_compensation", {"start duration","grid","within bars"}},
        {"gv_accent_redistribution", {"velocity","accent","two bars, upper register"}},
        {"gv_correlated_timing", {"start","synchrony","two bars"}},
        {"gv_laid_back_bass", {"start","synchrony","two bars, lower register"}},
        {"gv_push_pull", {"start","synchrony","two bars"}},
        {"gv_swing_curve", {"start","grid","two bars, offbeat pulses"}},
        {"groove_swing_riff", {"start duration velocity","grid","eighth swing on existing attacks"}},
        {"motif_rhythm_rotation", {"start duration","grid","monophonic, no clipping"}},
        {"motif_progressive_rhythm", {"start duration","grid","monophonic, minimum gate"}},
        {"motif_metric_reinterpretation", {"velocity","accent","monophonic, 3+3+2 grouping"}},
        {"motif_rational_augmentation", {"start duration","grid","monophonic, exact 3:2 ticks and trailing space"}},
        {"motif_rational_diminution", {"start duration","grid","monophonic, exact 3:4 ticks"}},
        {"motif_metric_displacement", {"start","grid","monophonic, half beat, no wrap"}},
        {"ne_delayed_climax", {"velocity","dynamics","bar dynamics only"}},
        {"ne_multiple_climaxes", {"velocity","dynamics","bar dynamics only"}},
        {"ne_controlled_release", {"velocity","dynamics","bar dynamics only"}},
        {"ne_piecewise_target", {"velocity","dynamics","bar dynamics only"}},
        {"additive_meter_riff", {"velocity","accent","existing half beats"}},
        {"rudin_shapiro_accents", {"velocity","accent","existing eighths"}},
        {"shepard_ascent", {"velocity","dynamics","register envelope only"}},
        {"ax_rhythmic_mask", {"duration","release","monophonic, release at next attack, final release fixed"}},
        {"ot_timbral_handoff", {"duration velocity","handoff","alternating velocity and gate caps on aligned half beats"}},
        {"sa_beat_accents", {"velocity","accent","beat envelope, existing attacks"}},
        {"sa_modal_contour", {"velocity","dynamics","mode amplitude only"}},
        {"sa_interference_rhythm", {"velocity","accent","coincident pulses only, no new hits"}},
        {"tr_energy_ramp", {"velocity","dynamics","last window of existing events"}},
        {"pc_tom_fill", {"velocity","dynamics","existing GM tom hits, second half of each bar"}},
        {"pc_phrase_boundary_fills", {"velocity","dynamics","existing GM tom and snare hits in phrase endings"}},
        {"pc_brush_accents", {"velocity","accent","existing GM snare hits"}},
        {"tr_drum_fill", {"velocity","dynamics","existing GM tom hits, final window"}}
    };
    auto it = editors.find(id);
    if (it != editors.end()) return &it->second;
    // MG-3645: in-place re-pitch for the vl_*, search_*, expect_* ops and the motif_* ops without another adapter.
    static const PerformanceEditor repitch{"pitch","repitch","op-guided pitches by onset-group rank, in key; same-pitch overlaps trimmed"};
    return repitchEditor(id) ? &repitch : nullptr;
}

namespace {
using Events = std::vector<Note>;
using R = Result<Events>;

// Anchor at the first supplied attack. The ordinal survives all figure operations
// and is checked before any timing is copied back. No scale mapping or placement.
R figureEdit(const std::string& id, Events notes, Tick end, Tick beat) {
    const Tick anchor = notes.front().start;
    motif::Figure f;
    f.span = notes.back().end() - anchor;
    for (const auto& n : notes)
        f.notes.push_back({static_cast<int>(f.notes.size()), n.start - anchor, n.duration, n.velocity, false});
    if (auto st = motif::validate(f); !st) return st.error();
    if (id == "ax_rhythmic_mask") {
        for (std::size_t i = 1; i < notes.size(); ++i)
            notes[i - 1].duration = notes[i].start - notes[i - 1].start;
        return notes;
    }
    if (id == "motif_metric_displacement") {
        if (notes.back().end() > end - beat / 2) return R::fail("edit.wrap", "Displacement would wrap or clip");
        f.span = end - anchor;
    }
    auto transformed = [&]() -> Result<motif::Figure> {
        if (id == "motif_rhythm_rotation") return motif::rotateRhythm(f, 1);
        if (id == "motif_progressive_rhythm") return motif::progressiveRhythm(f, 0.5);
        if (id == "motif_rational_augmentation") return motif::augmentRational(f, 3, 2);
        if (id == "motif_rational_diminution") return motif::diminishRational(f, 3, 4);
        if (id == "motif_metric_displacement") return motif::displace(f, beat / 2);
        return motif::reinterpretMeter(f, {3,3,2}, beat / 2);
    }();
    if (!transformed) return transformed.error();
    if (transformed->notes.size() != notes.size()) return R::fail("edit.count","Figure count changed");
    for (std::size_t i = 0; i < notes.size(); ++i) {
        const auto& n = transformed->notes[i];
        if (n.degree != static_cast<int>(i)) return R::fail("edit.order","Figure reordered");
        if (id == "motif_rhythm_rotation" && n.duration != f.notes[(i + 1) % notes.size()].duration)
            return R::fail("edit.clip","Rotation would clip a gate");
        notes[i].start = anchor + n.onset;
        notes[i].duration = n.duration;
        notes[i].velocity = n.velocity;
    }
    return notes;
}

bool tom(int pitch) {
    return std::find(std::begin(tr::kToms), std::end(tr::kToms), pitch) != std::end(tr::kToms);
}

// Project only the velocity/gate term onto existing hits. Never run a catalogue
// callback that builds its own grid, draws pitches or inserts accompanying parts.
R envelope(const std::string& id, Events notes, const StrategyInput& in, RandomStream& rng) {
    const Tick tolerance = in.params.contains("grid_tolerance_ticks")
        ? static_cast<Tick>(in.param("grid_tolerance_ticks")) : 0;
    // Associate an existing hit with a nearby slot only for measuring velocity.
    // Never move the hit. An exact tie between adjacent slots is ambiguous.
    auto slot = [tolerance](Tick actual, Tick step, Tick limit) -> std::optional<Tick> {
        if (actual < 0 || actual >= limit || step < 1) return std::nullopt;
        const Tick nearest = ((actual + step / 2) / step) * step;
        const Tick distance = std::abs(nearest - actual);
        if (nearest >= limit || distance > tolerance || distance * 2 >= step) return std::nullopt;
        return nearest;
    };
    const Tick origin = in.ctx.barTick(in.startBar);
    const Tick end = in.ctx.barTick(in.startBar + in.bars);
    if (id.starts_with("ne_")) {
        auto curve = ne::targetCurve(id, in.bars, rng);
        if (!curve) return curve.error();
        for (auto& n : notes) {
            const int b = in.ctx.timeMap.tickToBar(n.start).bar - in.startBar;
            n.velocity = ne::velocityFor(curve->at(static_cast<std::size_t>(b)).dynamics);
        }
        return notes;
    }
    if (id.starts_with("tr_")) {
        const auto window = tr::windowStart(in);
        if (!window) return window.error();
        const auto quantum = in.ctx.timeMap.ticksPerBeat(in.ctx.timeMap.tickToBar(window.value()).bar) / 4;
        if (quantum <= 0 || end - window.value() < quantum) return R::fail("edit.grid","Invalid transition grid");
        const auto steps = (end - window.value()) / quantum;
        for (auto& n : notes) {
            const auto dt = slot(n.start - window.value(), quantum, end - window.value());
            if (!dt || *dt / quantum >= steps) continue;
            const auto j = *dt / quantum;
            if (id == "tr_energy_ramp") n.velocity = 60 + static_cast<int>(60 * (j + 1) / steps);
            else if (tom(n.pitch)) n.velocity = 70 + static_cast<int>(50 * j / steps);
        }
        return notes;
    }
    const auto signs = seq::rudinShapiro(64);
    const bool variant = in.params.contains("variant") && in.param("variant") >= 0.5;
    const auto [pa, pb] = sac::periodPairs().front();
    constexpr double pi = 3.14159265358979323846;
    for (auto& n : notes) {
        const auto pos = in.ctx.timeMap.tickToBar(n.start);
        const int b = pos.bar - in.startBar;
        const auto beat = in.ctx.timeMap.ticksPerBeat(pos.bar);
        const auto bar = in.ctx.timeMap.ticksPerBar(pos.bar);
        const auto half = beat / 2;
        if (beat < 4 || bar < beat) return R::fail("edit.grid","Invalid beat span");
        const auto elapsed = n.start - origin;
        const auto t = pos.tickInBar;
        if (id == "rudin_shapiro_accents") {
            if (elapsed % 240 == 0)
                n.velocity = signs[static_cast<std::size_t>(elapsed / 240) % signs.size()] > 0 ? 105 : 65;
        } else if (id == "shepard_ascent") {
            const double width = (in.high - in.low) / 2.0;
            if (width <= 0) return R::fail("edit.range","Register needs a positive width");
            const double x = (n.pitch - (in.low + in.high) / 2.0) / width;
            n.velocity = static_cast<int>(25 + 90 * pmath::exp(-2 * x * x));
        } else if (id == "sa_beat_accents") {
            const double f = sac::noteFrequency(n.pitch);
            const double df = sac::beatFrequency(f, f * pmath::exp2(sac::detuningCents().front() / 1200.0));
            const double seconds = static_cast<double>(t) / in.ctx.timeMap.ppq() * 60.0 / in.ctx.timeMap.bpmAt(n.start);
            n.velocity = 30 + static_cast<int>(std::lround(90 * std::abs(pmath::cos(pi * df * seconds))));
        } else if (id == "sa_modal_contour") {
            const double u = sac::modeShape(1, (static_cast<double>(t) + 0.5 * static_cast<double>(half)) / static_cast<double>(bar));
            n.velocity = 50 + static_cast<int>(std::lround(60 * std::abs(u * pmath::cos(2 * pi * (b + 0.5) / 8))));
        } else if (id.starts_with("pc_")) {
            const Tick step = beat / (bar / beat == 6 ? 2 : 4);
            const auto hit = slot(t, step, bar);
            if (!hit) continue;
            const int slots = static_cast<int>(bar / step);
            const int j = static_cast<int>(*hit / step) - slots / 2;
            const int denom = std::max(1, slots - slots / 2 - 1);
            if (id == "pc_brush_accents" && n.pitch == 38)
                n.velocity = *hit % beat == 0 && (*hit / beat) % 2 ? 103 : 22 + 6 * static_cast<int>((*hit % beat) / step);
            if (id == "pc_tom_fill" && tom(n.pitch) && j >= 0) n.velocity = 90 + 25 * j / denom;
            if (id == "pc_phrase_boundary_fills" && j >= 0 && (tom(n.pitch) || n.pitch == 38) &&
                ((b + 1) % (in.bars >= 4 ? 4 : 2) == 0 || b + 1 == in.bars))
                n.velocity = 70 + 45 * j / denom;
        } else if (id == "ot_timbral_handoff") {
            if (t % half == 0) {
                n.duration = std::min(n.duration, b % 2 ? half / 2 : half);
                n.velocity = b % 2 ? 64 : 96;
            }
        } else if (elapsed % half == 0) {
            const auto k = elapsed / half;
            if (id == "additive_meter_riff") {
                const auto step = k % (variant ? 7 : 8);
                n.velocity = step == 0 || step == (variant ? 2 : 3) || step == (variant ? 4 : 6) ? 105 : 70;
            } else if (id == "sa_interference_rhythm" && (k % pa == 0 || k % pb == 0)) {
                n.velocity = k % pa == 0 ? (k % pb == 0 ? 110 : 80) : 72;
            }
        }
    }
    return notes;
}

// Work in chronological groups without changing the order or identities of
// the caller's events. A simultaneous attack gets a single timing decision.
R editPassage(const std::string& id, Events notes, const StrategyInput& in, RandomStream& rng) {
    std::map<Tick,std::vector<Note*>> attacks;
    for (auto& n : notes) attacks[n.start].push_back(&n);
    const auto& tm = in.ctx.timeMap;
    std::set<int> registers;
    if (id=="ot_register_partition" || id=="ot_sparse_to_dense")
        for (const auto& n:notes) registers.insert(n.pitch);
    const Tick start = in.ctx.barTick(in.startBar);
    const Tick end = in.ctx.barTick(in.startBar + in.bars);
    if (id.starts_with("rg_") && id!="rg_metric_displacement") {
        // Only read pulse positions and accent levels. Never instantiate
        // pitches, fill rests or move an onset to obtain a grid match.
        if (in.bars<2) return notes;
        const Tick beats=tm.ticksPerBar(in.startBar)/tm.ticksPerBeat(in.startBar);
        if (beats<3 || beats>8 || in.bars>512)
            return R::fail("edit.grid","Use 3 to 8 beats per bar and at most 512 bars");
        for (int b=1;b<in.bars;++b)
            if (tm.ticksPerBeat(in.startBar+b)!=tm.ticksPerBeat(in.startBar) ||
                tm.ticksPerBar(in.startBar+b)!=tm.ticksPerBar(in.startBar))
                return R::fail("edit.grid","Pulse matching requires constant metre");
        auto grid=rgram::rhythmFigure(id,in,rng);
        if (!grid) return grid.error();
        std::map<Tick,rgram::RhythmEvent> mask;
        for (const auto& event:grid->events) {
            auto [it,added]=mask.emplace(event.start,event);
            if (!added && event.accent>it->second.accent) it->second=event;
        }
        const Tick tolerance=grid->pulse/8;
        for (auto& n:notes) {
            auto match=mask.lower_bound(n.start-tolerance);
            if (match==mask.end() || match->first>n.start+tolerance) continue;
            n.velocity=rgram::kVelocity[match->second.accent];
            n.duration=std::min(n.duration,match->second.duration);
        }
        return notes;
    }
    const int alternation=id=="ot_antiphonal" ? 1+static_cast<int>(rng.below(2)) : 1;
    if (id == "polyrhythm_layers") {
        const int a = static_cast<int>(in.param("a")), b = static_cast<int>(in.param("b"));
        const Tick bar = tm.ticksPerBar(in.startBar);
        Tick cycle = bar;
        for (int m = 1; m <= 7 && (cycle % a || cycle % b); ++m) cycle = bar * (m + 1);
        auto layers = polyrhythm({a,b},cycle);
        if (!layers) return layers.error();
        for (auto& n : notes) {
            for (std::size_t i=0; i<layers->size(); ++i) {
                const auto& layer = layers.value()[i];
                if (std::find(layer.onsets.begin(),layer.onsets.end(),(n.start-start)%cycle) == layer.onsets.end()) continue;
                n.duration = std::min(n.duration,std::max<Tick>(1,cycle / layer.pulses / 2));
                n.velocity = i == 0 ? 90 : 80;
                break;
            }
        }
        return notes;
    }
    static const auto lengths = seq::lookAndSayLengths(12);
    Tick phrase = start;
    int ordinal = 0;
    const auto half = (in.bars+1)/2;
    const int variant = id == "rg_metric_displacement" ? static_cast<int>(std::lround(in.param("variant"))) : 1;
    const auto slots = tm.ticksPerBar(in.startBar) / (tm.ticksPerBeat(in.startBar)/2);
    const int shift = variant ? (variant == 2 ? 3 : 1) :
        1 + 2 * static_cast<int>(rng.below(static_cast<std::uint64_t>(std::max<Tick>(1,slots/2))));
    for (int b = 0; b < in.bars; ++b) {
        const int bar = in.startBar + b;
        const Tick left = in.ctx.barTick(bar), right = in.ctx.barTick(bar+1);
        const Tick span = right-left, beat = tm.ticksPerBeat(bar), pulse = beat/2;
        if (beat < 4 || span < pulse) return R::fail("edit.grid","Invalid bar grid");
        auto first = attacks.lower_bound(left), last = attacks.lower_bound(right);
        if (first == last) continue;
        if (id == "mp_rhythmic_permutation") {
            std::vector<int> gates;
            for (auto it = first; it != last; ++it) {
                const auto& group = it->second;
                if (group.size()!=1 || group.front()->duration > std::numeric_limits<int>::max()) break;
                gates.push_back(static_cast<int>(group.front()->duration));
            }
            if (gates.size()<2 || gates.size()!=static_cast<std::size_t>(std::distance(first,last))) continue;
            const auto perm = mph::nextPermutation(gates);
            std::size_t i = 0;
            for (auto it = first; it != last; ++it) {
                const Tick bound = std::next(it)==last ? right : std::next(it)->first;
                if (std::max(gates[i],perm[i]) > bound-it->first) break;
                ++i;
            }
            if (i==perm.size()) {
                i=0;
                for (auto it=first; it!=last; ++it) it->second.front()->duration=perm[i++];
            }
            continue;
        }
        for (auto it=first; it!=last; ++it,++ordinal) {
            const auto& [on,group] = *it;
            const Tick next = std::next(it)==attacks.end() ? end : std::next(it)->first;
            const Tick pos = on-left;
            if (id=="ii_brass_call_response") {
                if (right-on<=pulse) continue;
                for (auto* n:group) {
                    n->velocity=b%2==0 ? 100 : 80;
                    n->duration=std::min({n->duration,beat,right-pulse-on});
                }
            } else if (id=="ot_antiphonal") {
                if (group.size()!=2 || group.front()->pitch==group.back()->pitch) continue;
                for (auto* n:group) {
                    n->velocity=(b/alternation)%2==0 ? 92 : 76;
                    n->duration=std::min(n->duration,beat);
                }
            } else if (id=="ot_sparse_to_dense") {
                if (registers.size()<4 || in.bars<4) continue;
                static constexpr int levels[]{70,78,86,94};
                for (auto* n:group) {
                    const int rank=static_cast<int>(std::distance(registers.begin(),registers.find(n->pitch)));
                    const int band=ot::bandOf(rank,static_cast<int>(registers.size()),4);
                    if (band<0 || band>4*b/in.bars) continue;
                    n->duration=std::min(n->duration,band==0 ? span : band==1 ? beat : pulse);
                    n->velocity=levels[band];
                }
            } else if (id=="ot_register_partition") {
                if (registers.size()<3) continue;
                for (auto* n:group) {
                    const int rank=static_cast<int>(std::distance(registers.begin(),registers.find(n->pitch)));
                    const int band=ot::bandOf(rank,static_cast<int>(registers.size()),3);
                    n->duration=std::min(n->duration,band==0 ? span : band==1 ? beat : pulse);
                    n->velocity=band==0 ? 72 : band==1 ? 80 : 92;
                }
            } else if (id=="ii_piano_hands" || id=="ii_string_divisi" || id=="ot_octave_doubling") {
                std::set<int> pitches;
                for (auto* n:group) pitches.insert(n->pitch);
                if (pitches.size()<2) continue;
                const int bass=*pitches.begin(), top=*pitches.rbegin();
                if (id=="ii_piano_hands") {
                    // Split only where both hand spans fit the native limits.
                    const int split=pitches.size()>4 || top-*std::next(pitches.begin())>12 ? 2 : 1;
                    if (pitches.size()>5 || (split==2 && *std::next(pitches.begin())-bass>12)) continue;
                    const int rightHand=*std::next(pitches.begin(),split);
                    if (top-rightHand>12) continue;
                    for (auto* n:group) {
                        n->velocity=n->pitch<rightHand ? 70 : 88;
                        n->duration=std::min(n->duration,beat);
                    }
                } else if (id=="ii_string_divisi") {
                    if (pitches.size()>3 || std::adjacent_find(pitches.begin(),pitches.end(),
                        [](int a,int bKey){return bKey-a<3 || bKey-a>12;})!=pitches.end()) continue;
                    for (auto* n:group) {
                        n->velocity=84;
                        n->duration=std::min(n->duration,beat);
                    }
                } else {
                    for (auto* n:group) {
                        const bool lower=pitches.contains(n->pitch+12);
                        const bool upper=pitches.contains(n->pitch-12);
                        if (lower==upper) continue;
                        n->velocity=lower ? 80 : 96;
                        n->duration=std::min(n->duration,beat);
                    }
                }
            } else if (id=="ot_melody_foreground") {
                int top=0;
                for (auto* n:group) top=std::max(top,n->pitch);
                if (std::none_of(group.begin(),group.end(),[&](auto* n){return n->pitch<=top-3;})) continue;
                for (auto* n:group) {
                    if (n->pitch==top) n->velocity=std::max(n->velocity,100);
                    if (n->pitch<=top-3) n->velocity=std::min(n->velocity,60);
                }
            } else if (id=="ii_wind_breath") {
                if (next==end || next-phrase<9*pulse || next-on<=pulse) continue;
                for (auto* n:group) {
                    n->duration=std::min(n->duration,next-on-pulse);
                    n->velocity=std::min(n->velocity,72);
                }
                phrase=next;
            } else if (id=="motif_augmentation_cycle") {
                if ((ordinal/static_cast<int>(in.param("length")))%3==0) continue;
                for (auto* n:group)
                    if (n->end()<next) n->duration+=std::min(n->duration,next-n->end());
            } else if (id=="ornamented_phrase") {
                if (!ordinal || next-on<=beat/4 ||
                    std::any_of(group.begin(),group.end(),[&](auto* n){return n->duration<=pulse;}) ||
                    !rng.chance(0.3*in.param("amount"))) continue;
                for (auto* n:group) { n->start+=beat/4; n->duration-=beat/4; }
            } else if (id=="rg_metric_displacement") {
                const Tick delay=shift*pulse;
                if (b<half || std::any_of(group.begin(),group.end(),[&](auto* n){
                    return n->end()+delay>std::min(next,right);
                })) continue;
                for (auto* n:group) n->start+=delay;
            } else if (id=="mp_phase_shift") {
                if (b%2==0 || std::any_of(group.begin(),group.end(),[&](auto* n){return n->end()>right;})) continue;
                const Tick count=span/pulse;
                auto compress=[&](Tick t){return left+(t-left)*count/(count+1);};
                for (auto* n:group) {
                    const Tick off=compress(n->end());
                    n->start=compress(on);
                    n->duration=std::max<Tick>(1,off-n->start);
                }
            } else if (id=="look_and_say_density") {
                const auto count=std::clamp<std::int64_t>(lengths[static_cast<std::size_t>(b)%lengths.size()],1,8);
                for (int i=0;i<count;++i) if (pos==span*i/count)
                    for (auto* n:group) {
                        n->duration=std::min(n->duration,std::max<Tick>(1,span/count-10));
                        n->velocity=85;
                    }
            } else if (id=="riser_build") {
                const int boundary=in.startBar+4*(b/4+1);
                if (boundary>in.startBar+in.bars) continue;
                const Tick unit=tm.ticksPerBeat(boundary-1);
                const Tick delta=on-in.ctx.barTick(boundary)+4*unit;
                if (delta<0 || unit<4) continue;
                const Tick step=delta<2*unit ? unit/2 : unit/4;
                const Tick k=delta<2*unit ? delta/step : 4+(delta-2*unit)/step;
                for (auto* n:group) {
                    n->duration=std::min(n->duration,step);
                    n->velocity=std::min(127,50+4*static_cast<int>(k));
                }
            }
        }
    }
    return notes;
}

// Timing projections inspect the immutable source. A nearest-grid match
// is deliberately local. Do not move across another attack or invent hits.
R alignSupplied(const std::string& id, const Events& src, const StrategyInput& in, RandomStream& rng) {
    Events out=src;
    std::map<Tick,std::vector<std::size_t>> attacks;
    for (std::size_t i=0;i<src.size();++i) attacks[src[i].start].push_back(i);
    const auto& tm=in.ctx.timeMap;
    const int cell=id=="mp_additive_process" ? 4+static_cast<int>(rng.below(3)) : 0;
    Tick ordinal=0;
    const int window=id=="tr_rhythmic_thinning" ? static_cast<int>(in.param("window_bars")) : 0;
    for (int b=0;b<in.bars;++b) {
        const int bar=in.startBar+b;
        const auto meter=tm.meterAtBar(bar);
        const Tick left=in.ctx.barTick(bar), right=in.ctx.barTick(bar+1), beat=tm.ticksPerBeat(bar);
        if (beat<4) return R::fail("edit.grid","Unsupported beat length");
        const bool compound=meter.denominator==8 &&
            (meter.numerator==6 || meter.numerator==9 || meter.numerator==12);
        const Tick pulse=compound ? beat*3 : beat;
        const Tick h=beat/2;
        const Tick tolerance=std::min<Tick>(15,beat/16);
        const auto nearest=[](Tick x,Tick step){return ((x+step/2)/step)*step;};
        for (auto it=attacks.lower_bound(left);it!=attacks.end() && it->first<right;++it) {
            const auto& [on,group]=*it;
            const Tick pos=on-left;
            const auto& first=src[group.front()];
            Tick target=on, cap=right-on;
            int level=0;
            if (id=="pc_breakbeat_variation") {
                const Tick step=beat/(meter.numerator==6 ? 2 : 4);
                const Tick slot=nearest(pos,step);
                if (!slot || slot+step>=right-left || std::abs(slot-pos)>tolerance) continue;
                for (auto i:group) {
                    const auto& hit=src[i];
                    if (hit.pitch!=gm::Kick || hit.end()+step>right) continue;
                    const Tick to=on+step;
                    const auto collision=[&](const Note& other) {
                        return other.pitch==gm::Kick && &other!=&hit &&
                            (std::abs(other.start-to)<=2*tolerance ||
                             (other.start<hit.end()+step && other.end()>on));
                    };
                    if (std::none_of(src.begin(),src.end(),collision)) out[i].start=to;
                }
                continue;
            } else if (id=="gv_ghost_variation") {
                const auto next=std::next(it);
                const auto amount=in.param("amount");
                if (amount<=0 || group.size()!=1 || next==attacks.end() || first.velocity>40 ||
                    first.duration>beat/4 || next->first<=left || next->first>right ||
                    (next->first-left)%beat!=0) continue;
                const auto anchor=[&](std::size_t i){return src[i].pitch==first.pitch && src[i].velocity>40;};
                if (std::none_of(next->second.begin(),next->second.end(),anchor)) continue;
                target=next->first-beat/4;
                if (std::abs(target-on)>std::llround(amount*static_cast<double>(h)/3.0)) continue;
                cap=h/3;
            } else if (id=="bi_syncopated_anticipation") {
                if (group.size()!=1) continue;
                const Tick slot=nearest(pos,h);
                if (slot<beat || (slot/h)%2!=1) continue;
                target=left+slot;
                if (target==right-h) {
                    if (b+1==in.bars || first.end()<=right) continue;
                    cap=h+beat;
                } else cap=h;
            } else if (id=="bi_call_response") {
                if (group.size()!=1) continue;
                if (b%2==0) {
                    if (first.duration<beat || pos>tolerance) continue;
                    target=left;
                    cap=right-left;
                } else {
                    target=left+nearest(pos,h);
                    if (target<left+beat) continue;
                    cap=right-target;
                }
            } else if (id=="bi_chromatic_walk") {
                if (b+1==in.bars || group.size()!=1 || right-left<3*beat) continue;
                const auto one=[&](Tick tick)->const Note* {
                    const auto p=attacks.lower_bound(tick-tolerance);
                    if (p==attacks.end() || p->first>tick+tolerance || p->second.size()!=1) return nullptr;
                    return &src[p->second.front()];
                };
                const Note *a=one(right-2*beat), *z=one(right-beat), *dest=one(right);
                if (!a || !z || !dest || (&first!=a && &first!=z) ||
                    std::abs(a->pitch-z->pitch)!=1 || a->pitch-z->pitch!=z->pitch-dest->pitch) continue;
                target=right-(&first==a ? 2 : 1)*beat;
                cap=beat;
            } else if (id=="ax_phase_shift") {
                if (group.size()!=2 || std::abs(first.pitch-src[group.back()].pitch)<12) continue;
                const Tick step=compound ? beat/2 : beat/4;
                target=left+nearest(pos,step);
                cap=step/2;
            } else if (id.starts_with("at_")) {
                const bool chord=group.size()==3 || group.size()==4;
                if (id=="at_sparse_comping_response") {
                    const Tick slot=nearest(pos,pulse/2);
                    if (!chord || slot*2<right-left || (slot/(pulse/2))%2!=1) continue;
                    target=left+slot;
                } else {
                    const Tick slot=nearest(pos,pulse)/pulse;
                    target=left+slot*pulse;
                    if (id=="at_stride") {
                        const bool oct=group.size()==2 && std::abs(first.pitch-src[group.back()].pitch)==12;
                        if (slot%2==0 ? !oct : !chord) continue;
                    } else if (id=="at_ragtime_alternating") {
                        if (group.size()!=(slot%2==0 ? 1u : 3u)) continue;
                    } else if (slot==0 ? group.size()!=1 : !chord) continue;
                }
                cap=id=="at_waltz" && target==left ? right-left : pulse/2;
            } else if (id=="mp_register_accumulation") {
                if (group.size()<2 || group.size()>static_cast<std::size_t>(b+1)) continue;
                target=left+nearest(pos,h);
                cap=h;
            } else if (id=="mp_additive_process") {
                target=left+nearest(pos,h);
                Tick offset=ordinal+(target-left)/h;
                int size=1;
                while (size<cell && offset>=2*size) {offset-=2*size; ++size;}
                level=offset%size==0 ? 92 : 76;
                cap=h;
            } else if (id=="tr_rhythmic_thinning") {
                if (window>=in.bars || b<in.bars-window) continue;
                target=in.ctx.barTick(in.startBar+in.bars-window);
                cap=tm.ticksPerBeat(in.startBar+in.bars-window)/2;
                if (!cap) continue;
                for (int k=1; target<on-tolerance; ++k) {
                    target+=cap;
                    if (k%2==0) cap*=2;
                }
            } else return R::fail("edit.unknown","Missing timing adapter");
            if (target<left || target>=right || std::abs(target-on)>tolerance || cap<1) continue;
            // Pin the old release unless the native duration cap is shorter.
            // Keep the whole attack together if a member cannot move safely.
            if ((it!=attacks.begin() && std::prev(it)->first+tolerance>=target && target<on) ||
                (std::next(it)!=attacks.end() && std::next(it)->first-tolerance<=target && target>on)) continue;
            bool safe=true;
            for (auto i:group) {
                if (src[i].end()<=target) safe=false;
                if (target<on && std::any_of(src.begin(),src.end(),[&](const Note& n){
                    return n.pitch==src[i].pitch && n.start<on && n.end()>target;
                })) safe=false;
            }
            if (!safe) continue;
            int low=first.pitch;
            for (auto i:group) low=std::min(low,src[i].pitch);
            for (auto i:group) {
                out[i].start=target;
                out[i].duration=std::min(cap,src[i].end()-target);
                if (level) out[i].velocity=level;
                if (id=="mp_register_accumulation") out[i].velocity=src[i].pitch==low ? 84 : 66;
            }
        }
        ordinal+=(right-left)/h;
    }
    return out;
}

R transform(const std::string& id, const Events& original, const StrategyInput& in, RandomStream& rng) {
    const auto start = in.ctx.barTick(in.startBar);
    const auto end = in.ctx.barTick(in.startBar + in.bars);
    const auto beat = in.ctx.timeMap.ticksPerBeat(in.startBar);
    if (original.empty() || beat < 4 || end <= start) return R::fail("edit.scope","Empty performance or invalid grid");
    for (const auto& n : original)
        if (n.start < start || n.start >= end || n.duration <= 0 || n.duration > end - n.start)
            return R::fail("edit.scope","Editor requires fully contained events");
    if (windows::editor(id)) return windows::apply(id,original,in,rng);
    if (timingEditor(id)) return alignSupplied(id,original,in,rng);
    if (passageEditor(id))
        return editPassage(id,original,in,rng);
    if (curveEditor(id)) return editCurve(id, original, in, rng);
    if (id.starts_with("bass_")) return editBassPerformance(id.substr(5), in.ctx, original, rng);
    if (id.starts_with("comp_")) {
        CompSpec s;
        s.style = id.substr(5);
        s.startBar = in.startBar;
        s.bars = in.bars;
        return editChordPerformance(s, in.ctx, original, rng);
    }
    if (id.starts_with("drums_")) {
        DrumSpec s;
        s.style = id.substr(6);
        s.startBar = in.startBar;
        s.bars = in.bars;
        s.energy = in.param("energy");
        s.energyVelocity = in.param("energy_velocity") >= 0.5;
        s.velocityScale = in.param("velocity");
        s.rules = static_cast<int>(in.param("rules"));
        return editDrumPerformance(s, in.ctx, original, rng);
    }
    if (id.starts_with("arp_")) {
        ArpSpec s;
        s.pattern = id.substr(4);
        s.startBar = in.startBar;
        s.bars = in.bars;
        s.gate = in.param("gate");
        s.notesPerBeat = 4;
        return editArpPerformance(s, in.ctx, original, rng);
    }
    if (id.starts_with("ex_")) return ex::shapeExpression(id, original, in, rng);
    if (id.starts_with("motif_") || id == "ax_rhythmic_mask") return figureEdit(id, original, end, beat);
    if (id == "groove_swing_riff") {
        const auto swing = in.params.contains("swing") ? in.param("swing") : 1.0;
        if (!(swing >= 0 && swing <= 1)) return R::fail("edit.amount","Swing must be in [0,1]");
        return applyGroove(original, findGroove("swing_8th").value(), swing, in.ctx);
    }
    if (id.starts_with("gv_") && id!="gv_ghost_variation") {
        if (in.bars < 2 || (in.ctx.barTick(in.startBar + 1) - start) / (beat/2) < 2)
            return R::fail("edit.grid", "Groove needs two bars and two pulses per bar");
        for (int b = in.startBar; b < in.startBar + in.bars; ++b)
            if (in.ctx.timeMap.ticksPerBeat(b) != beat)
                return R::fail("edit.grid", "Groove requires a constant pulse");
        return groovealg::applyGrooveAlgorithm(id, original, in, in.params.contains("amount") ? in.param("amount") : 0.6, rng);
    }
    return envelope(id, original, in, rng);
}
} // namespace

Result<Events> GeneratorRegistry::edit(const std::string& id, const Events& original, StrategyInput in, RandomStream& rng) const {
    return editPerformance(*this,id,original,std::move(in),rng,nullptr);
}

Result<Events> editPerformance(const GeneratorRegistry& registry, const std::string& id, const Events& original,
                               StrategyInput in, RandomStream& rng, InputEdits* edits) {
    const auto entry = registry.info(id);
    if (!entry) return R::fail("registry.unknown", "Unknown editor ID");
    if (!registry.enabled(id)) return R::fail("registry.disabled", "Editor is disabled");
    for (const auto& [key,value] : in.params) {
        if (key == "grid_tolerance_ticks" && !timingEditor(id) && !windows::editor(id) && (id.starts_with("pc_") || id == "tr_drum_fill")) {
            if (!(value >= 0 && value <= 30 && value == std::floor(value)))
                return R::fail("edit.tolerance","Use 0..30 whole ticks for percussion grid matching");
            continue;
        }
        const auto& specs = entry->params;
        const auto spec = std::find_if(specs.begin(), specs.end(), [&](const ParamSpec& p) { return p.name == key; });
        if (spec == specs.end()) return R::fail("registry.unknown_param","Unknown edit parameter");
        if (auto status = checkParamValue(*spec, value); !status) return status.error();
    }
    for (const auto& p : entry->params) in.params.emplace(p.name, p.def);
    if (!performanceEditor(id)) return R::fail("edit.unsupported","No verified existing-event adapter");
    if (in.bars < 1 || in.bars > 4096 || in.startBar < 0 || in.startBar > 1000000)
        return R::fail("edit.scope","Invalid section");
    const Tick start = in.ctx.barTick(in.startBar);
    const Tick end = in.ctx.barTick(in.startBar + in.bars);
    Events retained;
    JsonArray omissions;
    if (edits) {
        if (original.empty() || original.size()>4096 || end<=start || end-start>std::numeric_limits<int>::max())
            return R::fail("edit.scope","Invalid supplied events or section length");
        if (edits->rules.contains("join_touching"))
            return R::fail("edit.scope","Use join_touching as a standalone policy");
        if (edits->rules.contains("scope") && edits->rules["scope"].asString()!="selection")
            return R::fail("edit.scope","Input edits precede shaping. Use selection scope.");
        JsonArray rows;
        std::set<int> selected;
        for (const auto& n:original) {
            if (!n.id || n.id>4096 || n.start<start || n.start>=end || n.duration<1 || n.duration>end-n.start ||
                n.pitch<0 || n.pitch>127 || n.velocity<1 || n.velocity>127)
                return R::fail("edit.input","Expected valid scoped notes with original indices");
            rows.emplace_back(JsonObject{{"start",n.start-start},{"duration",n.duration},{"velocity",n.velocity},{"pitch",n.pitch}});
            if (!n.locked && (edits->selection.empty() || edits->selection.contains(static_cast<int>(n.id))))
                selected.insert(static_cast<int>(rows.size()));
        }
        const Json context=JsonObject{{"key_declared",edits->declaredKey},{"tonic_pc",in.ctx.key.tonic},
                                      {"scale",in.ctx.key.scale},{"channel",edits->percussion ? 9 : 0}};
        const auto applied=applyPolicy(edits->rules,context,static_cast<int>(end-start),selected,rows);
        if (!applied) return applied.error();
        edits->targetCount=applied->targetCount;
        std::set<StableId> ids;
        for (std::size_t i=0;i<original.size();++i) {
            auto note=original[i];
            if (!ids.insert(note.id).second) return R::fail("edit.identity","Duplicate original note index");
            auto found=applied->removed.find(static_cast<int>(i+1));
            if (found!=applied->removed.end()) {
                auto before=rows[i];
                before["pitch"]=note.pitch;
                omissions.emplace_back(JsonObject{{"index",note.id},{"reason",found->second},
                                                   {"before",before},{"matched",rows[i]}});
                continue;
            }
            note.pitch=static_cast<int>(rows[i]["pitch"].asInt());
            retained.push_back(note);
        }
    }
    const auto& input=edits ? retained : original;
    // MG-3645: the in-place re-pitch ops may change pitches and trim durations; nothing else.
    const bool repitch = repitchEditor(id);
    auto out = repitch ? repitchInPlace(registry, id, input, in, rng) : transform(id, input, in, rng);
    if (!out) return out.error();
    // Validate the exact requested survivor set, not the old pitch array or attack count.
    if (out->size()!=input.size()) return R::fail("edit.identity","Unaccounted event after shaping");
    for (std::size_t i=0;i<input.size();++i) {
        auto& n=out->at(i);
        const auto& expected=input[i];
        if (repitch ? (n.id!=expected.id || n.start!=expected.start || n.velocity!=expected.velocity || n.duration>expected.duration)
                    : (n.id!=expected.id || n.pitch!=expected.pitch))
            return R::fail("edit.identity","Editor changed an unapproved event or pitch");
        if (expected.locked || (edits && !edits->selection.empty() && !edits->selection.contains(static_cast<int>(n.id))))
            n=expected;
        if (n.start < start || n.start >= end || n.duration < 1 || n.duration > end - n.start)
            return R::fail("edit.scope","Edit exceeds the section");
        if (n.velocity < 1 || n.velocity > 127) return R::fail("edit.velocity","Invalid velocity");
    }
    if (edits) {
        std::vector<std::tuple<int,Tick,Tick>> spans;
        for (const auto& n:out.value()) spans.emplace_back(n.pitch,n.start,n.end());
        std::stable_sort(spans.begin(),spans.end());
        for (std::size_t i=1;i<spans.size();++i) {
            const auto& [pitch,on,off]=spans[i];
            const auto& previous=spans[i-1];
            if (pitch==std::get<0>(previous) && on<std::get<2>(previous))
                return R::fail("edit.overlap","Same-key overlap at pitch "+std::to_string(pitch)+" tick "+std::to_string(on));
        }
        edits->omissions=std::move(omissions);
    }
    return out;
}
} // namespace mg::gen
