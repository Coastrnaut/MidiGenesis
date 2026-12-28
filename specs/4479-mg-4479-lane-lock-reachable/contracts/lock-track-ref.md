# Contract: `studio lock add|remove --kind track --track REF`

1. REF that MG-4870's whole-number reader accepts is a track id. The answer, exit code and stored song are as before this
   feature, byte for byte.
2. Stage 1: any other REF is refused: exit 5, `studio.validation.lock`, `--track must be ids: ID,ID,... (got 'REF'); nothing
   was written` (MG-4870's sentence). `--tracks` and `--notes` are refused the same way for any item that is not a whole id.
3. Stage 2: any other REF is a lane reference:
   - the one track named exactly REF, or the one track with usable id N for `id:N`, is locked or unlocked;
   - the answer names it as the lane rules label it: `'<name>'`, followed by ` (id <n>)` when the name is empty or shared;
   - a shared name: exit 5, `studio.validation.lock`, `<k> tracks are named '<REF>': '<name>' (id <a>), '<name>' (id <b>);
     name it as id:<n>; nothing was written`;
   - no such track: exit 5, `studio.validation.lock`, `no track is named '<REF>'; nothing was written` (or the lane rules'
     id sentence for `id:N`).
4. Locking a locked track or unlocking an unlocked one: exit 5, "already locked" / "already unlocked", as for an id.
5. `studio lock remove` needs `--allow-lock-override` for a track, by name as by id.
6. REF longer than 256 characters or empty: refused by the option schema before the song is opened.

The sentences of point 3 are owner wording (new text a person sees); converge.md marks them.
