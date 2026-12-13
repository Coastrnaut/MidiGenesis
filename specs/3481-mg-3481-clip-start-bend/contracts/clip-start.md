# Contract: the start of a clip file

At tick 0, before any note: the program in force; the sustain pedal when it is down; the pitch bend in force when it is not 0; the channel pressure in force when it is not 0.
A bend or pressure event that stands on the clip's first tick itself replaces the carried one.

`stems.json`: `clips[].start_state` lists each carried bend and pressure; the key is absent when there is none. `controller_state` lists the other controllers as before.
The format number stays 3.
