# Data model: MG-4274

## EngineSwap

| Field | Meaning |
| --- | --- |
| track | name of the part |
| section | name of the section |
| fromBar, toBar | first and last bar, counted from 1; both 0 when not known |
| asked | engine named by the plan, the request or the edit |
| played | engine that wrote the notes; empty when the section is silent |
| code | code of the asked engine's error |
| reason | text of the asked engine's error |

Rules:

- One entry for each part and section. Order: as the compiler or the generator worked.
- Writing over: for a part and a range of bars, the parts of old entries inside the range go, the rest stays (an entry can become two), and the
  new entries come in, cut to the range. An empty part name means all parts. When the same engine played again for the same reason, the
  old entry stays whole.

## Where a list is kept

| Holder | From | Changes |
| --- | --- | --- |
| compile result | fallback rows | never |
| edit receipt | bars written by `regenerate_phrase` | written over by a later step of the same edit; empty when refused |
| open project, song state after creation, loaded plan | compile result | never |
| candidate, song proposal | edit receipt | never |
| whole-song draft | report of the song generator, without the bars not written by an engine | each kept review round writes its bars over |
| evolution candidate | report of the song generator | crossing by section; "write again" clears its bars |
| benchmark cell | report of the song generator | never |
