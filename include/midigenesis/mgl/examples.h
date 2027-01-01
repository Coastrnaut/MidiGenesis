#pragma once
// Model-facing MGL examples and reference (MG-163). Concise, original, canonical example plans (each proven by tests: loads,
// validates, previews, compiles deterministically, formats to itself, matches the schema) and a short Markdown reference
// (rules + examples + schema pin) for prompts. The reference text is pinned by SHA-256. Part of mg_core: no Qt, no I/O.
#include <string>
#include <vector>

namespace mg::mgl {

struct ModelExample {
    std::string id;       // identifier
    std::string purpose;  // one line
    std::string text;     // canonical MGL text (formatText output)
};

// Pin history: MG-637 (plan directives realized; VOICING/CADENCE no-effect warning) replaced
// e769d2191a6466759219a8a0241164f8bcd4475fa62e45369cd84a70d8e38d15 (MG-620/MG-617 text).
// Paper/code mismatch item 23 (BPM, harmony LOCK and PATCH CLEAR as in docs/mgl/grammar.md; TENSION and CADENCE as
// realised by the TENSION/CADENCE fix, VOICING alone no-effect) replaced
// 822e59a627c92ca62c201bd8d7de88873d3abf0266cbb59381bce7a1a06a2d6a (MG-637 text).
// MG-831 (RP-178 F4-04): pickup_melody writes its pickup with PATCH on bar 0 and the rules state PICKUP placement and
// mgl.compile.pickup_empty; replaced 3df81414e56b0b927e58a4036ddecaf071c6ad1bc755c211cc14f8624c052a49 (mismatch item 23 text).
// Gate f52ec5600 fix: rules reworded shorter (same constructs, keywords and rules) so the composed plan prompt v3 fits
// its 13,600-byte budget after the MGL language revisions; replaced
// 22255902d30c79d16c4da1385d156789cb5966b26e9b1c237e8f9b9ffb4d3bad (MG-1393..1409 text).
// MG-3756/3759/3760: the reference states schema revision 7 and its SHA-256 (rules unchanged); replaced
// d83d159a6542f7d978deb571fad09d23a5b3acc5944fa52d0a7c467ca15f71da (schema revision 6 text).
// MG-3763 (merged in integ/batch-1219b with the schema revision 7 text of MG-3756/3759/3760; the branch alone gave
// f528bf979dcfaad7a4c6e84d5c3878a2a7401c0f2f615de872775d06ded9ac67): the GENRE rule says GENRE fills open tracks
// (note mgl.compile.genre_default); replaced
// 47cfa35cdb5c4dfdce7ebaee8c9236545020e5d31ad69d2d45cf0da0f5008e1b (schema revision 7 text; GENRE "changes no note").
// MG-1959 (STYLE in the statement order and one STYLE rule line, schema revision 8) trimmed in integ/batch-1220d so the composed
// plan prompt v3 stays within its 13,600-byte budget (the STYLE line says only that it changes no note); replaced
// 9514885827ad69351f8afe79078f54c280f3a12c81ae356b59c31a6f3dc99ea9 (the branch text, 8 bytes over the budget).
// MG-1424: the reference states schema revision 9 and its SHA-256 (rules unchanged; TUNING is in the full grammar page, not in the
// prompt text); replaced
// 8523eaa4f1088fa3c736dbe69e4154921a6103d810a4e1e2039a06d70dca6bc5 (schema revision 8 text).
// MG-3812 (schema revision 10 and its SHA-256; ANCHOR is in the full grammar page, not in the prompt text) and MG-3829 (VOICING shapes the
// chords, before "VOICING changes no note"); replaced
// 0754d6c2b61fcc17e33ab0293bfecca5a1f11c7388b01a9a018c877e38d37dce (schema revision 9 text).
// MG-2339, MG-2592 and MG-2370 (schema revision 11 and its SHA-256, no other word); replaced
// fa8d3bb754673c326373dd06a386cfddd15bdeed1383cbd42e626d2ac6b0fda4 (schema revision 10 text).
// MG-2592 T016 (the FOLLOW HARMONY rule names RELATIVE; 5 bytes shorter than before); replaced
// f890b7dbf675cb3145c3992c7e49f555f85a85d2fbd2623983e417c9b554569b.
inline constexpr const char* kModelReferenceSha256 = "5425ac91c594a1b932fde68adae3ae91c3d40ff845afd14212d5c558901ad36c";

// The older reference, kept for the prompt bytes of plan prompt versions 1..3, 5 and 6 only (MG-3809): some of these examples have known plan-check or lint
// warnings, listed one by one in tests/mgl/guide_examples_lint_check.cpp (MG-3792).
const std::vector<ModelExample>& modelExamples();
std::string modelReference();

// The reference as it was with schema revision 10, for requests that were registered with it: the scoped-request arms (evolution/scoped_request.h),
// whose registered template hashes hold the system prompt's SHA-256. SHA-256 fa8d3bb754673c326373dd06a386cfddd15bdeed1383cbd42e626d2ac6b0fda4.
std::string modelReferenceRevision10();

// MG-3792: the same reference (rules unchanged) with every example clean under the plan check and the lint. It is the text people and
// MCP clients get (`midigenesis mgl examples`, midigenesis://guide/mgl/v1; MG-3809) and plan prompt versions 4 (MG-3793) and 7 embed it.
// MG-1424: schema revision 9 and its SHA-256 (rules unchanged); replaced
// 82248c03aac312f630594df9556119ec5d1de2f79db469cb803ec835c6b082ea (schema revision 8 text).
// MG-3812 and MG-3829: as for kModelReferenceSha256; replaced
// 5fa423172e4aa064cc4fbe2a51f348aa4bab0f9e3b37634c85137211bbada8be (schema revision 9 text).
// MG-2339, MG-2592 and MG-2370: as for kModelReferenceSha256; replaced
// 4cebaa33a049cfa38f1d740e4ff8f909472e1479aff5c28df2dcfd4b5cf8a78f.
// MG-2592 T016: as for kModelReferenceSha256; replaced
// 2b19f3cf36c69adbef4658b5e307d2f6a43110a06b53129fe06d0848901d14bb.
inline constexpr const char* kModelReferenceLintCleanSha256 = "513d8db690d335aac4ccba5601ecae2d4581850e838bd4864e51593f21731d2c";
const std::vector<ModelExample>& modelExamplesLintClean();
std::string modelReferenceLintClean();

}  // namespace mg::mgl
