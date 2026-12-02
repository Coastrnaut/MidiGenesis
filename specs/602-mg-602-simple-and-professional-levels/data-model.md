# Data model: MG-602 Simple and professional levels

| Entity | Fields | Rules |
|---|---|---|
| ItemFacts | id, primary, newUser, homeType | from the catalogue item (users contains new_user; home.type) |
| Override | id, level, reason | reason non-empty; id must be a catalogue item |
| Simple table | catalogue ids | equals {items with minimumLevel == Simple}, retired left out |
| Catalogue table | catalogue ids | equals all non-retired catalogue ids |

State: Level ∈ {Simple, Professional} (existing presentation model). Presenter memory: the set of docks it closed at
Simple (cleared when Professional is applied).
