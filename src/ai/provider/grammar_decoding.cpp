// MG-1254: optional grammar-constrained MGL decoding. See include/midigenesis/ai/grammar_decoding.h.
#include "midigenesis/ai/grammar_decoding.h"

#include "midigenesis/core/project.h"
#include "midigenesis/mgl/grammar_export.h"

namespace mg::ai {

std::string grammarConstrainedName(GrammarConstrained c) {
    switch (c) {
        case GrammarConstrained::On: return "on";
        case GrammarConstrained::Unsupported: return "unsupported";
        case GrammarConstrained::Off: break;
    }
    return "off";
}

Json grammarRecordToJson(const GrammarDecodingRecord& r) {
    Json j = Json::object();
    j["schema"] = kGrammarDecodingSchema;
    j["constrained"] = grammarConstrainedName(r.constrained);
    if (r.constrained == GrammarConstrained::On) {
        j["grammar_id"] = r.grammarId;
        j["grammar_sha256"] = r.grammarSha256;
    }
    if (r.constrained == GrammarConstrained::Unsupported) j["announcement"] = r.announcement;
    return j;
}

const StructuredRequest::Grammar& mglDecodingGrammar() {
    static const StructuredRequest::Grammar g = [] {
        StructuredRequest::Grammar x;
        x.id = mgl::kMglGrammarId;
        x.format = kGrammarFormatEbnf;
        x.text = mgl::mglGrammarEbnf();
        x.sha256 = sha256Hex(x.text);
        return x;
    }();
    return g;
}

const StructuredRequest::Grammar& mglDecodingGrammar(std::string_view format) {
    if (format != kGrammarFormatGbnf) return mglDecodingGrammar();
    static const StructuredRequest::Grammar g = [] {
        StructuredRequest::Grammar x;
        x.id = mgl::kMglGrammarId;
        x.format = kGrammarFormatGbnf;
        x.text = mgl::mglGrammarGbnf();
        x.sha256 = sha256Hex(x.text);
        return x;
    }();
    return g;
}

std::optional<std::string> grammarRefusal(const ProviderCapabilities& caps, const GrammarOption& option) {
    if (!option.enabled || caps.grammarConstrained) return std::nullopt;
    return std::string(kGrammarRefusal);
}

GrammarDecodingRecord applyGrammarOption(StructuredRequest& req, const ProviderCapabilities& caps, const GrammarOption& option) {
    GrammarDecodingRecord r;
    if (!option.enabled) return r;  // off: the request is not touched
    if (!caps.grammarConstrained) {
        r.constrained = GrammarConstrained::Unsupported;
        r.announcement = kGrammarUnsupportedAnnouncement;
        return r;
    }
    if (!req.grammar) req.grammar = mglDecodingGrammar(caps.grammarFormat);
    r.constrained = GrammarConstrained::On;
    r.grammarId = req.grammar->id;
    r.grammarSha256 = req.grammar->sha256;
    return r;
}

}  // namespace mg::ai
