#pragma once

#include "midigenesis/generators/voice_leading.h"
#include "midigenesis/generators/instrument_idioms.h"
#include "midigenesis/generators/melodic_expectation.h"
#include "midigenesis/core/json.h"
#include <algorithm>
#include <cmath>
#include <map>
#include <set>
#include <string>
#include <vector>

namespace mg::gen::selection {

// The map is built once from the caller's original positions. Neither pitch
// remapping nor a removal can change the rank or identity of another target.
struct Matches {
    std::set<int> indices;
    std::map<int,int> predecessor;
};

inline Result<Matches> catalogue(const Json& match, const JsonArray& notes, int length) {
    auto invalid=[](const std::string& why) {
        return Result<Matches>::fail("chart.morph.match",why);
    };
    const auto id=match["catalogue"].asString();
    const bool low=id=="vl_register_aware", span=id=="vl_spacing_targets";
    const bool motion=id=="vl_assignment_motion", parallel=id=="vl_contrary_outer";
    const bool common=id=="vl_common_tone", repeat=id=="expect_repetition_avoidance";
    const bool guitar=id=="ii_guitar_voicing", budget=id=="search_interval_budget";
    const bool recovery=id=="expect_leap_compensation", realization=id=="expect_implication_realization";
    const bool surprise=id=="expect_controlled_surprise";
    if (!(low || span || motion || parallel || common || repeat || guitar || budget || recovery || realization || surprise))
        return invalid("Unknown catalogue selector");
    if ((motion || budget)!=match.contains("motion_limit") || span!=match.contains("span_target") ||
        (low || span || parallel || guitar)!=match.contains("side"))
        return invalid("Use only the required selector parameters for "+id);
    const auto side=match["side"].asString();
    if (match.contains("side") && side!="upper" && side!="lower") return invalid("Select upper or lower");
    if ((motion || budget) && (!match["motion_limit"].isInt() || match["motion_limit"].asInt()<0 ||
                   match["motion_limit"].asInt()>127)) return invalid("Use motion_limit 0..127 semitones");
    if (span && (!match["span_target"].isInt() || match["span_target"].asInt()<12 ||
                 match["span_target"].asInt()>21)) return invalid("Use span_target 12..21 semitones");

    using Chord=std::map<int,int>; // pitch -> original one-based index
    std::map<int,Chord> attacks;
    for (std::size_t i=0;i<notes.size();++i) {
        const auto& n=notes[i];
        const auto key=n["pitch"].asInt(-1), t=n["start"].asInt(-1);
        if (key<0 || key>127 || t<0 || t>=length) return invalid("Invalid source pitch or onset");
        if (!attacks[static_cast<int>(t)].emplace(static_cast<int>(key),static_cast<int>(i+1)).second)
            return invalid("Ambiguous simultaneous duplicate key");
    }
    Matches result;
    // Measure consecutive single attacks only. Chords break a run. A trailing
    // leap with insufficient context is unknown unless a recovery already failed.
    if (budget || recovery || realization || surprise) {
        std::vector<std::pair<int,int>> run;
        auto inspect=[&] {
            int total=0;
            for (std::size_t i=1;i<run.size();++i) {
                const auto [key,index]=run[i];
                const int prior=run[i-1].first;
                const int delta=key-prior;
                if (budget) {
                    const int limit=static_cast<int>(match["motion_limit"].asInt());
                    if (total<=limit && total+std::abs(delta)>limit) result.indices.insert(index);
                    total+=std::abs(delta);
                } else if (recovery && std::abs(delta)>=5) {
                    int recovered=0;
                    for (std::size_t j=i+1;j<run.size() && j<=i+3;++j) {
                        const int step=run[j].first-run[j-1].first;
                        if (step*delta>=0) {
                            result.indices.insert(index);
                            break;
                        }
                        recovered+=std::abs(step);
                        if (2*recovered>=std::abs(delta)) break;
                        if (j==i+3) result.indices.insert(index);
                    }
                } else if ((realization || surprise) && i>=2) {
                    const int earlier=run[i-2].first;
                    const double score=expect::expectancy(earlier,prior,key);
                    if (realization && (score<expect::kRealizationThreshold || (earlier==prior && prior==key)))
                        result.indices.insert(index);
                    if (surprise && score<expect::kSurpriseThreshold && i+1<run.size() &&
                        expect::expectancy(prior,key,run[i+1].first)<expect::kRealizationThreshold)
                        result.indices.insert(index);
                }
            }
            run.clear();
        };
        for (const auto& attack:attacks) {
            if (attack.second.size()==1) run.push_back(*attack.second.begin());
            else inspect();
        }
        inspect();
        return result;
    }
    voicelead::Voicing prev;
    std::vector<int> priorIds, history;
    for (const auto& [tick,chord]:attacks) {
        voicelead::Voicing keys;
        std::vector<int> ids;
        for (auto [key,index]:chord) {
            keys.push_back(key);
            ids.push_back(index);
        }
        const bool upper=side=="upper";
        const int outer=upper ? ids.back() : ids.front();
        if (guitar) {
            if (keys.size()>=3 && !ii::fingerable(keys)) result.indices.insert(outer);
        } else if (low) {
            for (std::size_t i=1;i<keys.size();++i)
                if (keys[i-1]<voicelead::kLowIntervalPitch && keys[i]-keys[i-1]<voicelead::kLowIntervalMin)
                    result.indices.insert(upper ? ids[i] : ids[i-1]);
        } else if (span && keys.size()==4) {
            if (std::abs(keys.back()-keys.front()-match["span_target"].asInt())>2)
                result.indices.insert(outer);
        } else if (repeat) {
            if (keys.size()!=1) history.clear();
            else {
                if (std::find(history.begin(),history.end(),keys.front())!=history.end())
                    result.indices.insert(ids.front());
                history.push_back(keys.front());
                if (history.size()>3) history.erase(history.begin());
            }
        } else if (keys.size()==prev.size()) {
            if (motion) {
                const int largest=voicelead::bottleneck(prev,keys);
                if (largest>match["motion_limit"].asInt())
                    for (std::size_t i=0;i<keys.size();++i)
                        if (std::abs(keys[i]-prev[i])==largest) result.indices.insert(ids[i]);
            } else if (parallel && keys.size()>=2) {
                if ((keys.front()-prev.front())*(keys.back()-prev.back())>0)
                    result.indices.insert(outer);
            } else if (common) {
                for (std::size_t i=0;i<keys.size();++i) {
                    const auto& before=notes[priorIds[i]-1];
                    if (keys[i]==prev[i] && before["duration"].asInt()==tick-before["start"].asInt()) {
                        result.indices.insert(ids[i]);
                        result.predecessor.emplace(ids[i],priorIds[i]);
                    }
                }
            }
        }
        prev=std::move(keys);
        priorIds=std::move(ids);
    }
    return result;
}
} // namespace mg::gen::selection
