# u15 sweep summary

List `2x6_holdouts_299516.txt.gz` indices 0 to 299516 (299516 machines); results for 299516; missing 0 (see todo_ranges.txt).

| outcome | count |
|---|---|
| halt:UNCONFIRMED | 57 |
| halt:verified | 467 |
| nonhalt:verified | 1 |
| undecided | 298991 |

Verified decided machines (written to decided_new.txt): 468. Unverified or unconfirmed claims: 57 (claims_unverified.txt).
Halts whose second engine gave a DIFFERENT count (bug reports): 0.
Longest verified-or-not halt: 10^17.17 steps. Longest undecided reach: 10^19.25.
Best engine among top-2000 undecided: {'hlgc10': 936, 'macsel': 1064}.

Reach beyond the audited N is the engine's own count (lower bound); translated-cycler claims are re-checked by an independent plain Python simulation up to 3e6 steps.

Final rung reached (rung: machines / decisions made at that rung): 0: 199677 / 7, 1: 66559 / 131, 2: 22180 / 268, 3: 11100 / 119
