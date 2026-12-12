# u14 sweep summary

List `2x6_holdouts_383735.txt.gz` indices 0 to 4000 (4000 machines); results for 4000; missing 0 (see todo_ranges.txt).

| outcome | count |
|---|---|
| halt:UNCONFIRMED | 2 |
| halt:verified | 3 |
| undecided | 3995 |

Verified decided machines (written to decided_new.txt): 3. Unverified or unconfirmed claims: 2 (claims_unverified.txt).
Halts whose second engine gave a DIFFERENT count (bug reports): 0.
Longest verified-or-not halt: 10^10.50 steps. Longest undecided reach: 10^15.25.
Best engine among top-2000 undecided: {'macsel': 805, 'hl10': 1195}.

Reach beyond the audited N is the engine's own count (lower bound); translated-cycler claims are re-checked by an independent plain Python simulation up to 3e6 steps.
