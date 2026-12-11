# Data model: MG-1083 slice A

family_d.tsv: `path	kind	tests	slice	reason`; kind in {active-check, historical-parity, helper, oracle}; tests is a
`;`-joined sorted list of CTest names or `-`; slice is a slice id from family_d_slices.tsv, or `extended-after-audit`
(historical-parity rows and helpers used only by them, and only those). Unique path; the path set equals the census
rows with successor MG-1083.

family_d_slices.tsv: `slice	area	tests	assertions	expected	hours`; unique id; hours a number at most 4; every slice
named by at least one map row.
