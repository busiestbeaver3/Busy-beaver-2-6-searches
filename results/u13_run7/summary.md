# u13 sweep summary

list `confirm_13.txt` range [0,13) records 13 of 13  commit `20ba7e524a`
engine sources (sha256 prefix): {'u13.c': 'f40d1fd86d99cc4e', 'blk.h': '8f1adf7560ea68e8', 'common.h': 'ef8c28de98072e36', 'analyse.h': 'c843b2a45a1b4364'}; tmx.c aed4ad8e97334621
runners: Linux x86_64 cpus=4 Model name: AMD EPYC 7763 64-Core Processor mem_mb=15983; Linux x86_64 cpus=4 Model name: AMD EPYC 9V45 96-Core Processor mem_mb=15983; Linux x86_64 cpus=4 Model name: AMD EPYC 9V74 80-Core Processor mem_mb=15983; Linux x86_64 cpus=4 Model name: INTEL(R) XEON(R) PLATINUM 8573C mem_mb=15982; Linux x86_64 cpus=4 Model name: Intel(R) Xeon(R) 6973P-C mem_mb=15982; Linux x86_64 cpus=4 Model name: Intel(R) Xeon(R) 6975P-C mem_mb=15700; Linux x86_64 cpus=4 Model name: Intel(R) Xeon(R) Platinum 8370C CPU @ 2.80GHz mem_mb=15982

## Outcome (status: 0 timeout, 1 halt, 2 non-halt proven by exact cycle, 5 saturated 1e36, 8 block too complex, 9 table cap)

| status | machines |
|---|---|
| 1 | 13 |

## Reach of undecided machines (log10 steps)

min 0.00, median 0.00, p90 0.00, p99 0.00, max 0.00

## Verification

- fingerprint audit (u13 vs tmx block macros vs tmx hashlife, exact N): audited 0, all engines agree 0, MISMATCH 0, only one engine produced a fingerprint 0
- halts: 13 found, verified (>=2 tmx engines give u13's exact count, none differs): 12; disagreeing engine (hv_bad>0): 0
- non-halt proofs: 0 claimed, 0 confirmed by a second engine, 0 unconfirmed (see unconfirmed.txt)

## HALTING machines

| index | code | steps | verified |
|---|---|---|---|
| 0 | `1RB3LA1LA5RB2LB0LA_2LA4RB4LA1RB2RA---` | 334974500103 | True |
| 1 | `1RB3LA0RA2LB---3LA_2LA5RB1LB4LB2RB4LB` | 19098671869190 | True |
| 2 | `1RB3LB0RA---5LA2LB_2LA4RB1LB2RB3LB2RA` | 23908700524688 | True |
| 3 | `1RB3LB0LA5RA---3LA_2LA3RA4RB0RA5LB2RB` | 1132502979767153 | True |
| 4 | `1RB3LB3RB2RB2LB---_2LA2RA4RB5LA0LA1RA` | 2473901163354 | True |
| 5 | `1RB0RA3RB2LB0LA---_2LA5RB3RA4LA3RA3LA` | 1961511280943867 | False |
| 6 | `1RB3LB0RA---5LA2LB_2LA4RB1LB2RB3LB1LB` | 23908700524616 | True |
| 7 | `1RB1LA5RA4LB0RB0RA_2LA3RB1RA0LA0RA---` | 9597401971600 | True |
| 8 | `1RB3LA4RA4LA5LA0LA_1LB2LA1RB2RA---3LB` | 220646303921 | True |
| 9 | `1RB2RA3LB---0LA0RA_2LA4LA4LB0RB5RB1RA` | 373094133577 | True |
| 10 | `1RB2RA3LA1LB5RB---_2LA4RB3LB2RA0LB0RB` | 11725271881202 | True |
| 11 | `1RB4LA3LB4RA5LA0RB_2LB3LA---4LA4RA0LA` | 486760584625 | True |
| 12 | `1RB2RB4LB---5RB2RB_2LA3RA1LB5LA2LB0RA` | 393374677667 | True |

## Top 15 reach

| index | code | log10 |
|---|---|---|

## Coverage

missing index ranges: none (complete)
