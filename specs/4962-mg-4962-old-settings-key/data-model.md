# Data Model: MG-4962

## What happens to a key-like value in the settings file

| Value | Store | Written to the store | In the file afterwards | Counted as |
|---|---|---|---|---|
| not usable | any | no | no | erased |
| usable | gives out a usable key | no | no | erased |
| usable | gives out a value that isn't a usable key | no | yes | kept |
| usable | says "nothing stored", takes the key | yes | no | moved and erased |
| usable | says "nothing stored", refuses the key | tried | yes | kept |
| usable | holds a value it can't read out | no | yes | kept |
| usable | can't say | no | yes | kept |
| usable | none was given (never in the studio) | no | no | erased |

"Usable" is the check of MG-4060 for a new Claude key. The rows with "kept" are new; before, the value was written over what was there, or erased.

## Report

`secretsKept`: how many usable keys stayed. Its lines name the setting and the store's reason, never the value.

`keptNames`: the settings in which these keys stand. The notice is shown only while one of them still holds a key.

`storeRefused`: the store said "nothing stored" and then did not take one of the keys. Only then does the notice keep blaming the store while the store holds nothing.
