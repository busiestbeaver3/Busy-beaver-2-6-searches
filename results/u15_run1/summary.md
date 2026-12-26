# u15 sweep summary

List `2x6_holdouts_300378.txt.gz` indices 0 to 300378 (300378 machines); results for 300378; missing 0 (see todo_ranges.txt).

| outcome | count |
|---|---|
| halt:UNCONFIRMED | 13 |
| halt:verified | 849 |
| undecided | 299516 |

Verified decided machines (written to decided_new.txt): 849. Unverified or unconfirmed claims: 13 (claims_unverified.txt).
Halts whose second engine gave a DIFFERENT count (bug reports): 0.
Longest verified-or-not halt: 10^19.56 steps. Longest undecided reach: 10^20.65.
Best engine among top-2000 undecided: {'hlgc10': 764, 'macsel': 1236}.

Reach beyond the audited N is the engine's own count (lower bound); translated-cycler claims are re-checked by an independent plain Python simulation up to 3e6 steps.

Final rung reached (rung: machines / decisions made at that rung): 0: 225278 / 8, 1: 56320 / 162, 2: 14080 / 595, 3: 3520 / 81, 4: 880 / 12, 5: 300 / 4
