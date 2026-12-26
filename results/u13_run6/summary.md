# u13 sweep summary

list `confirm_19.txt` range [0,19) records 19 of 19  commit `473c68d15a`
engine sources (sha256 prefix): {'u13.c': 'f40d1fd86d99cc4e', 'blk.h': '8f1adf7560ea68e8', 'common.h': 'ef8c28de98072e36', 'analyse.h': 'c843b2a45a1b4364'}; tmx.c 6a09e4b8986e4c13
runners: Linux x86_64 cpus=4 Model name: AMD EPYC 7763 64-Core Processor mem_mb=15983; Linux x86_64 cpus=4 Model name: AMD EPYC 9V45 96-Core Processor mem_mb=15983; Linux x86_64 cpus=4 Model name: AMD EPYC 9V74 80-Core Processor mem_mb=15983; Linux x86_64 cpus=4 Model name: INTEL(R) XEON(R) PLATINUM 8573C mem_mb=15982; Linux x86_64 cpus=4 Model name: Intel(R) Xeon(R) 6973P-C mem_mb=15982; Linux x86_64 cpus=4 Model name: Intel(R) Xeon(R) 6975P-C mem_mb=15700; Linux x86_64 cpus=4 Model name: Intel(R) Xeon(R) Platinum 8370C CPU @ 2.80GHz mem_mb=15982

## Outcome (status: 0 timeout, 1 halt, 2 non-halt proven by exact cycle, 5 saturated 1e36, 8 block too complex, 9 table cap)

| status | machines |
|---|---|
| 1 | 19 |

## Reach of undecided machines (log10 steps)

min 0.00, median 0.00, p90 0.00, p99 0.00, max 0.00

## Verification

- fingerprint audit (u13 vs tmx block macros vs tmx hashlife, exact N): audited 0, all engines agree 0, MISMATCH 0, only one engine produced a fingerprint 0
- halts: 19 found, verified (>=2 tmx engines give u13's exact count, none differs): 18; disagreeing engine (hv_bad>0): 0
- non-halt proofs: 0 claimed, 0 confirmed by a second engine, 0 unconfirmed (see unconfirmed.txt)

## HALTING machines

| index | code | steps | verified |
|---|---|---|---|
| 0 | `1RB5LB3LA---5LA2RA_2LB0RA4RB0RB4RA2LA` | 412617040743573 | True |
| 1 | `1RB2LA1RB3LA5LA4RB_1LA2LB3RB4RA---1RA` | 12185830488485 | True |
| 2 | `1RB5RB4LA4LA1LA2LA_2LB3RB4RB2RB5RA---` | 764814757892 | True |
| 3 | `1RB5RB4LA4LA1LA2LA_2LB3RB4RB3RB5RA---` | 764814757892 | True |
| 4 | `1RB3RB---5LA1RA5LB_2LA5RA4LA2RB5RB4LB` | 70368760959229 | True |
| 5 | `1RB3LA5LA4LA1LA---_1LB2LA3RA0RA0RB4LB` | 9597066643166 | True |
| 6 | `1RB3RB1LB---3RA5RB_2LA4LB4RB5LB1RA0LB` | 882247732057 | True |
| 7 | `1RB3LA0LB---5LA0LB_2LB3LA4LB2RB4RA1RB` | 391697568699014 | True |
| 8 | `1RB5RA4LA5RB3LA2LA_2LB3LA4RB2RB5RA---` | 19348943590460 | True |
| 9 | `1RB2LA3LB4RB2LB---_1LB1RA2RB0LA5LA4RA` | 113092577836630 | False |
| 10 | `1RB3LB5LB0RB---2LB_2LA4LA3LB5RA5RA3LA` | 187649984484857 | True |
| 11 | `1RB3LB1LA4LB2RA---_2LA4RB3LB5RA0RB3RA` | 635589196194927 | True |
| 12 | `1RB3LB4LA2RB3RA---_2LA5RA0RA4LB3LA4RA` | 1737348840596 | True |
| 13 | `1RB3RA0RA2LB3RB---_1LB2LA3RB4LB5RA1LA` | 35572207819163 | True |
| 14 | `1RB1LA3RA4LA2RA---_2LA3RB3RB5RB5LB4RB` | 1100049032490 | True |
| 15 | `1RB2LA0LB4LA3LA---_1LA3LA3RB5LA2RB1RA` | 26440969028988 | True |
| 16 | `1RB3RA4LB2LA---1LB_2LA3RB2RB1LA5RB4LA` | 12185823506854 | True |
| 17 | `1RB2LB0LA1RA5LB---_2LA0RB3RA4RA1RA3LB` | 1661550347816 | True |
| 18 | `1RB3RA1LA4LA2RA1LB_2LA5RB---4RA3RB2LB` | 32474660227996 | True |

## Top 15 reach

| index | code | log10 |
|---|---|---|

## Coverage

missing index ranges: none (complete)
