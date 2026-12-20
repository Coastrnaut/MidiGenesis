# Contract: coordination metrics (MG-2051)

Family `coordination`, version 1, kind descriptor, appended after `relative_register`, in this order:
`texture.onset_alignment_excess` (category Arrangement), `texture.pitch_range_overlap` (Arrangement),
`melody.late_song_surprise` (Melody), `form.hierarchy_depth` (LongForm). Each entry carries the formula of the
data model, units, unknown rule, scope and source "original implementation; formula from research ruling MG-2051
(2026-12-19)" (+ "PPM after Pearce 2005, Pearce & Wiggins 2012" for surprise).

Explanations: onset alignment "value V, reference R, excess E over P part pairs"; overlap "mean overlap X over P pitched
pairs"; surprise "late B1 bits, early B0 bits, late - early D, predictability -B1 (N lead notes)"; depth "levels L of 5:
<sizes>".

Relation rows: onset alignment notpitch / tick / b_shiftref / t_barwin / ord / chan / resp / x_sim / vel0; overlap
relpitch / tick / bar / pitchdur_t / ord / chan / resp / x_pool / vel0; surprise ppm_doubt_t / tick / b_quarter /
t_barwin / ordmel / chan / resp / x_seq / vel0; depth hier_doubt_t / tick / b_block / t_barwin / ord / chan / resp /
x_form / vel0.

Not read by CHART families, lock rules or weight profiles.
