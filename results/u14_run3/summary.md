# u14 sweep summary

List `2x6_holdouts_383735.txt.gz` indices 0 to 383735 (383735 machines); results for 383735; missing 0 (see todo_ranges.txt).

| outcome | count |
|---|---|
| halt:UNCONFIRMED | 291 |
| halt:verified | 633 |
| undecided | 382811 |

Verified decided machines (written to decided_new.txt): 633. Unverified or unconfirmed claims: 291 (claims_unverified.txt).
Halts whose second engine gave a DIFFERENT count (bug reports): 3.
Longest verified-or-not halt: 10^14.93 steps. Longest undecided reach: 10^15.67.
Best engine among top-2000 undecided: {'hl10': 1050, 'macsel': 950}.

Reach beyond the audited N is the engine's own count (lower bound); translated-cycler claims are re-checked by an independent plain Python simulation up to 3e6 steps.
