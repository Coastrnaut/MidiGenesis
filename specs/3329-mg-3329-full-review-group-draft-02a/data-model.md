# Data model: MG-3329

**ReadBackField**: `field` (tempo | key | metre | length | sections | instruments), `value` (text), `source`
(stated | inferred | default | edited), `span` (brief text; empty unless stated or inferred), `preset` (preset id when
source is default; else empty).
Rules: stated implies a non-empty span; default implies a non-empty preset; edited has empty span and preset.

**BriefReadBack**: `schema` = `mg.brief_readback/1`, `prompt`, `preset` (the plan's preset id), `fields` (exactly six,
in the order above), `unresolved` (the MG-2207 unsupported words, in prompt order).

**ReadBackEdits**: optional tempo (BPM), key (KeySignature), metre (N/D), bars (count). Absent = no edit.

Field sources:
- tempo: number or number words with a unit -> stated; tempo word -> inferred (preset named in the value text); else default.
- key: compiled key -> stated (span = matched text); else default.
- metre: compiled metre -> stated (span = metre text); else default.
- length: duration -> stated (span = duration text); else default (preset form's bar count).
- sections: always the plan's section labels; inferred (span = duration text) when the length was stated or edited, else default.
- instruments: plan track roles; stated when the brief named instruments (span = the instrument words), else default.
