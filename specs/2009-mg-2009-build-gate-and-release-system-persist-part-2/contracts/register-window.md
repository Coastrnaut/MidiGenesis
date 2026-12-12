# Contract: theory/register_window.h

Namespace `mg::theory`; pure, Qt-free.

- `struct RegisterBand { int low = 0, high = -1; bool valid() const; operator== }`
- `std::string bandText(const RegisterBand&)`: "C3..G4" with sharps; empty when invalid.
- `RegisterBand roleWindow(TrackRole)`: the values in [data-model.md](../data-model.md).
- `bool isPitchedTrack(const Track&)`: false for the Drums and Percussion roles only.

`arrange/register_planner.h` names the same four in `mg::arrange`; they are the same entities.
