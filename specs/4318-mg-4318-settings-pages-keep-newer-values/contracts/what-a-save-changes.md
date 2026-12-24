# Contract: what each save changes

Everything not named in a row stays as it is stored at the press.

| Page and control | Changes |
|---|---|
| AI settings, pinned model | the pin |
| AI settings, Save local connection | of address, model and context the fields that were changed; a changed address also takes the tick from "This server accepts a GBNF grammar" |
| AI settings, Remove local connection | address, model and values of the local model, its token; the provider becomes Offline only if it was the local server |
| AI settings, Use detected model | provider, address, model and values of the local model; the output limit unless it was changed elsewhere since the page opened and fits the context; a changed address also takes the tick from "This server accepts a GBNF grammar" |
| AI settings, Replace key | the stored key and the choice of it (MG-4286) |
| AI settings, the two grammar boxes ("This server accepts a GBNF grammar", "Constrain plans to the MGL grammar") | the box that was changed |
| Models panel, a limit | this limit |
| Models panel, model or address | that of the provider the panel showed |
| Models panel, any other provider control | its own setting; Stop using key file also drops an account chosen from the file |
| Models panel, network mode | the mode; with no mode chosen yet the lists are stored without one (MG-4110) |
| Models panel, add or remove a host or server | this entry |
| Provider parameters, Apply | the changed parameters, and the limits that belong to them; the limits only while this provider is the chosen one; a changed context length also sets the output limit when the stored one does not fit it |
| Provider parameters, Reset to automatic | all parameters of this provider and the 3 limits; the limits only while this provider is the chosen one |
| Provider studio, a limit or a switch | its own setting, never the transcript retention |
| Provider studio, keep transcripts | the retention and the person's agreement to it (MG-4173) |
| Provider studio, Apply prices | the price row: model, the 4 prices, currency; one refused price stores nothing |
| Provider studio, provider list | demo mode, and the provider in the Models panel |

A save that stores an output limit that doesn't fit the local model's context leaves that connection's context, timeout and switches
as they are (MG-4430).
Two presses on the same setting: the later one is stored.
A value the page shows already is stored as well when the person chooses it again in a list, or types it again in a field (FR-014). Leaving a field without typing stores nothing.

## What follows the stored settings without a save

| Place | Uses |
|---|---|
| AI settings, Detect | the stored consent for this computer; the typed address, or the stored one where none was typed |
| AI settings, What is sent and to whom | the stored provider; shown again when the Models panel changes |
| Models panel, "Test connection" and local planning | the stored local address and model |
| Provider studio, prices | the stored prices; typed ones only after Apply prices. While they differ the page says: "The typed prices are not applied yet and not used. Press Apply prices to use them." |
