// mg_oracle_q11: independent study qualification Q11 "All parts model-written" (MG-1141, FR-008).
//   mg_oracle_q11 RESULT_JSON WIRE_JSONL
// Prints "q11: pass" (exit 0) or "q11: fail <reason>" (exit 1); usage errors exit 2. Pass only when the run record says
// every role answer was model-written (generation.all_roles_model_written true, roles_fallback 0, every role outcome
// from a model) and the wire log agrees: every result line names its role, every role's last result is ok with a stop
// reason outside {max_tokens, length, model_context_window_exceeded, refusal}, and every consulted role of the record
// has a wire result. Anything missing or unreadable fails (fail closed). Independence rule: standard library and the
// oracle family's own JSON reader only (governance.oracle_independence); see PROTOCOL.md.
#include <fstream>
#include <iostream>
#include <map>
#include <set>
#include <stdexcept>
#include <string>

#include "../metric_family/json.h"

using oracle::JValue;

namespace {

struct Fail : std::runtime_error {
    using std::runtime_error::runtime_error;
};

const JValue& need(const JValue& obj, const std::string& key, const std::string& where) {
    if (obj.kind != JValue::Kind::Object || !obj.has(key)) throw Fail("record: missing " + where + key);
    return obj[key];
}

bool badStop(const std::string& s) { return s == "max_tokens" || s == "length" || s == "model_context_window_exceeded" || s == "refusal"; }

std::string q11(const std::string& resultPath, const std::string& wirePath) {
    JValue rec;
    try {
        rec = oracle::readJsonFile(resultPath);
    } catch (const std::exception&) {
        throw Fail("record: unreadable");
    }
    const JValue& g = need(rec, "generation", "");
    const JValue& all = need(g, "all_roles_model_written", "generation.");
    if (all.kind != JValue::Kind::Bool) throw Fail("record: generation.all_roles_model_written is not a boolean");
    if (!all.b) throw Fail("record: all_roles_model_written is false");
    const JValue& fb = need(g, "roles_fallback", "generation.");
    if (fb.kind != JValue::Kind::Number || fb.i() != 0) throw Fail("record: roles_fallback is not 0");
    const JValue& outs = need(g, "role_outcomes", "generation.");
    if (outs.kind != JValue::Kind::Array || outs.size() == 0) throw Fail("record: role_outcomes is empty");
    std::set<std::string> consulted;
    for (std::size_t i = 0; i < outs.size(); ++i) {
        const JValue& o = outs[i];
        const std::string role = need(o, "role", "role_outcomes[].").s();
        const std::string source = need(o, "source", "role_outcomes[].").s();
        if (need(o, "fallback", "role_outcomes[].").truthy()) throw Fail("record: role " + role + " fell back");
        if (source != "model") throw Fail("record: role " + role + " outcome source " + source);
        if (need(o, "calls", "role_outcomes[].").i() > 0) consulted.insert(role);
    }
    std::ifstream in(wirePath, std::ios::binary);
    if (!in) throw Fail("wire: unreadable");
    std::map<std::string, JValue> last;  // role -> last result line
    std::string line;
    int n = 0, results = 0;
    while (std::getline(in, line)) {
        ++n;
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.find_first_not_of(" \t") == std::string::npos) continue;
        JValue j;
        try {
            j = oracle::parseJson(line);
        } catch (const std::exception&) {
            throw Fail("wire: unreadable line " + std::to_string(n));
        }
        if (j.kind != JValue::Kind::Object || !j.has("event") || j["event"].kind != JValue::Kind::String) continue;
        if (j["event"].s() != "result") continue;
        ++results;
        if (!j.has("role") || j["role"].kind != JValue::Kind::String || j["role"].s().empty())
            throw Fail("wire: result line " + std::to_string(n) + " has no role");
        last[j["role"].s()] = j;
    }
    if (results == 0) throw Fail("wire: no result lines");
    for (const auto& [role, j] : last) {
        if (!j.has("ok") || j["ok"].kind != JValue::Kind::Bool || !j["ok"].b) throw Fail("wire: role " + role + " last result not ok");
        if (!j.has("stop_reason") || j["stop_reason"].kind != JValue::Kind::String) throw Fail("wire: role " + role + " last result has no stop_reason");
        if (badStop(j["stop_reason"].s())) throw Fail("wire: role " + role + " last result stop_reason " + j["stop_reason"].s());
    }
    for (const auto& role : consulted)
        if (!last.count(role)) throw Fail("disagreement: role " + role + " has no wire result");
    return "pass";
}

}  // namespace

int main(int argc, char** argv) {
    if (argc != 3) {
        std::cerr << "usage: mg_oracle_q11 RESULT_JSON WIRE_JSONL\n";
        return 2;
    }
    try {
        const std::string verdict = q11(argv[1], argv[2]);  // computed first: nothing is printed before a failure
        std::cout << "q11: " << verdict << "\n";
        return 0;
    } catch (const Fail& f) {
        std::cout << "q11: fail " << f.what() << "\n";
        return 1;
    } catch (const std::exception& e) {  // any reader error fails closed
        std::cout << "q11: fail record: " << e.what() << "\n";
        return 1;
    }
}
