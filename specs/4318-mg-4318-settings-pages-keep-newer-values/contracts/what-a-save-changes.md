# Contract: what each save changes

Everything not named in a row stays as it is stored at the press.

| Page and control | Changes |
|---|---|
| AI settings, pinned model | the pin |
| AI settings, Save local connection | of address, model and context the fields that were changed |
| AI settings, Remove local connection | address, model and values of the local model, its token; the provider becomes Offline only if it was the local server |
| AI settings, Use detected model | provider, address, model and values of the local model; the output limit unless it was changed elsewhere since the page opened and fits the context |
| AI settings, Replace key | the stored key and the choice of it (MG-4286) |
| Models panel, a limit | this limit |
| Models panel, model or address | that of the provider the panel showed |
| Models panel, any other provider control | its own setting; Stop using key file also drops an account chosen from the file |
| Models panel, network mode | the mode; with no mode chosen yet the lists are stored without one (MG-4110) |
| Models panel, add or remove a host or server | this entry |
| Provider parameters, Apply | the changed parameters, and the limits that belong to them |
| Provider parameters, Reset to automatic | all parameters of this provider and the 3 limits |
| Provider studio, a limit or a switch | its own setting |
| Provider studio, Apply prices | the price row: model, the 4 prices, currency |
| Provider studio, provider list | demo mode, and the provider in the Models panel |

Two presses on the same setting: the later one is stored.
