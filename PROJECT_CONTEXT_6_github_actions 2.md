# PROJECT CONTEXT 6: GitHub Actions runbook for the u13 sweep workflow (general instructions)

**Document version 3.** Updated 12 Dec 2026 (v2 written 11 Dec 2026) against the repo and workflow as they exist on that date. It adds to PROJECT_CONTEXT_4.md (the tmx accelerator suite) and the earlier contexts.

## 0. MAINTENANCE RULE (read first)
This runbook describes a **process**, not one sweep. It must be kept true. **Update it whenever any of the following changes, in the same chat where the change is made, and re-save it to the project:**
- the repo URL, visibility, or the file names/layout in section 2;
- `u13_run.yml`: its `env:` keys, defaults, jobs, runner type, or how it is triggered;
- any helper script's arguments or output files (`u13_plan.py`, `u13_sweep.py`, `u13_merge.py`);
- the verification rules (section 4), engine source files, or the known-answer gate;
- GitHub limits or behaviour that this document states (section 8);
- the way the user and Claude exchange files (section 7).

When updating: bump the version number, add one line to the change log (section 11), and edit the affected section. Do **not** put sweep-specific results in sections 1 to 10; those go in the dated run log (section 12) only.
If a new chat finds that reality differs from this document (a file is missing, a workflow field has another name), **trust reality, tell the user, and propose the corrected text**.

## 1. What this is
- A public GitHub repo whose Actions run the **u13** engine (dense interned-id block macro machine: block tables indexed directly by interned ids, run chaining, automatic block size, 128-bit step counts) over a list of Turing machine codes, verify the results with the independent **tmx** engines, and commit a summary back to the repo.
- Division of labour: a **human** does the clicking on github.com (typically on an iPad) and attaches result files to the Claude chat. **Claude** has no network and no GitHub connector in the chat. Claude writes and tests code, prepares list files and edits, analyses results, and keeps this document current.
- Repo: **https://github.com/busiestbeaver3/Busy-beaver-2-6-searches** (public: unlimited Actions minutes on standard runners).
- Code format: bbchallenge. Rows joined by `_`, each entry `write digit, L or R, next state letter`; `---` = undefined transition = halt, step not counted; `xyZ` = explicit halt, step counted.

## 2. Repo layout (flat, top level; never nest or rename)
| File | Role |
|---|---|
| `u13.c`, `blk.h`, `common.h`, `analyse.h` | the engine. Build: `gcc -O2 -march=native -I. -o u13 u13.c -lm` |
| `tmx.c` | independent verifier suite. Build: `gcc -O2 -Wno-unused-result -o tmx tmx.c -lm` |
| `u13_plan.py LIST START END SHARDS` | splits an index range into contiguous slices (matrix, at most 256) |
| `u13_sweep.py LIST START END SECS OUT.jsonl [--workers W] [--audit-every N] [--deadline-min M]` | runs u13 on a slice and verifies it |
| `u13_merge.py SHARD_DIR OUT_DIR LIST START END` | merges shards; writes `merged.jsonl.gz`, `summary.md`, `halts.txt`, `top_reach.txt`, `audit_failures.txt`, `unconfirmed.txt`, `todo_ranges.txt`, `manifest.json` |
| `2x6_holdouts_383735.txt.gz` | **current working holdout list**: only undecided machines (original list minus all decided halters and non-halters). Use for new sweeps. Indices differ from the original list, never mix them |
| `2x6_decided.txt` | every machine decided so far (5,761 halts, 7 non-halts): code, kind, steps, old index, basis (section 5a) |
| `*.txt` or `*.txt.gz` list files | one code per line, at the repo root (the main list is `2x6_holdouts_389503.txt.gz`, 389,503 unique valid codes; scripts read `.gz` directly, never unzip it) |
| `.github/workflows/u13_run.yml` | **the workflow to use** (no input form; settings live in its `env:` block) |
| `u13_sweep.yml` at top level | stray older copy; unused; may be deleted |
| `results/u13_<TAG>/` | committed outputs of each run (TAG = `run<number>`) |

Upload quirks: GitHub's uploader skips hidden folders, so `.github/workflows/u13_run.yml` is created with Add file, Create new file (type the full path as the name, paste the text). Downloads may arrive renamed (for example `tmx 2.c`): rename them back before running.

## 3. How to run (iPad-safe procedure)
The earlier form-based workflow (8 input fields) failed on an iPad (the popup jumped and nothing ran). `u13_run.yml` has no inputs, so its Run workflow popup is a branch box and one button.
1. On github.com open `u13_run.yml`, tap the pencil icon, edit **only** the `env:` block, Commit changes:
```
env:
  LIST: <list file in the repo root>       # .gz allowed
  START: "<first index, 0-based>"
  END: "<end index, exclusive; \"0\" = end of list>"
  SHARDS: "<parallel jobs, 1 to 256>"
  SECS: "<seconds per machine>"
  AUDIT: "<audit every N-th machine; 0 = none; 1 = all>"
  WORKERS: "0"                              # processes per job; 0 = all cores
  TAG: run${{ github.run_number }}          # leave as is
```
2. Actions tab, **u13 run**, **Run workflow**, green button. Jobs: `plan`, `sweep` (one per shard), `merge` (commits `results/u13_<TAG>/` to `main`).
3. Each sweep job starts with a **known-answer gate** and aborts if it fails: BB(5) `1RB1LC_1RC1RB_1RD0LE_1LA1LD_1RZ0LA` must be `status=1 steps=47176870`, and `1RB3RA4LA1LB1RB---_2LA2LB4RB5LB0RA2LB` must be `10708158348`.
4. Green tick = finished. Open `results/u13_<TAG>/`; the Summary on the run page shows the same table. Red = open the failed job and copy the last 30 lines of its log to Claude.
One-time repo setting needed by `merge`: Settings, Actions, General, Workflow permissions, **Read and write**.

## 4. Verification protocol (plain simulation is never used)
- **Known-answer gate** per job (above).
- **Fingerprint audit** (every AUDIT-th machine): u13 stops at exactly N0 = 10^p steps (p from 4 to 8, below its reach) and prints a tape fingerprint; `tmx fpmac6` (block macros) and `tmx fphl10` (hashlife) must print the identical one. Mismatch = engine bug until proven otherwise.
- **Halts (status 1)**: `tmx` block sizes 4, 8 and 12 (60 s each) and hashlife `hl10` (30 s) re-derive the step count. **Verified** = at least 2 of them give the identical count and none gives a different one. **Disagreement** = some engine halts at a *different* count. **Unconfirmed** = fewer than 2 finish. Record fields: `hv` (engine to steps or null), `hv_agree`, `hv_bad`, `hv_ok`.
- **Non-halt claims (status 2, exact cycle)**: re-run by `tmx mac6`; confirmed if it also reports status 2.
- Hashlife often exhausts its node table (status 9) before a halt, so a null from it is **not** a disagreement. If a record has `hv_agree` the current rule ran. Results from the older rule (only `tmx mac6` and `hl10`, both required) show many false `verified=False` and false `HALT-DISAGREE` lines; judge those by the `engines=[...]` list.
- Limits: fingerprints are exact only up to the audited N (at most 1e8). Reach above that is the engine's own count, a lower bound, not independently confirmed. Reach depends on runner speed (`manifest.json` lists the runner CPUs and engine source hashes).

## 5. Reading results
Status codes: 0 timeout (undecided; `log` = log10 steps reached), 1 halt, 2 non-halt proven by exact cycle, 5 saturated at 1e36, 8 block too complex, 9 table cap.
`merged.jsonl.gz` record: `i` list index, `s` status, `l` log10 steps, `n` steps (string), `k` block size, `w` seconds, optional `hv*`, `nh_confirmed`, `au` (`N`, `n`, `ok`, `mismatch`).
What the user should attach after a run: `summary.md`, `audit_failures.txt`, `halts.txt`, `top_reach.txt`, `manifest.json`; `todo_ranges.txt` and `unconfirmed.txt` only if non-empty. Files over about 4 MB (for example `merged.jsonl.gz`) may fail to attach from an iPad: send the raw link, or ask Claude for a smaller derived file.

**Decision rules on receiving results:**
| Finding | Action |
|---|---|
| `todo_ranges.txt` non-empty | re-run those index ranges (new TAG automatic) |
| audit MISMATCH > 0 | stop; report; reproduce locally on that machine and N; do not trust that sweep's counts until explained |
| halt with a *different* count in any engine (`hv_bad` > 0) | treat as a bug report; reproduce locally with every engine |
| halts unconfirmed | re-verify them on a small list with a longer time cap, or locally block size by block size |
| `unconfirmed.txt` non-empty (non-halt not confirmed) | re-check by another engine; do not publish the claim |
| no problems | analyse reach, halts, top machines; propose next sweep |
### 5a. Decided machines and list hygiene
- Halters and proven non-halters are both treated as **decided** and leave the working list. `2x6_holdouts_389503.txt.gz` is kept unchanged so old results (`results/u13_run*/merged.jsonl.gz`, which store list indices only) stay decodable; working lists are derived copies, and `2x6_decided.txt` records each removed machine with its old index.
- Non-halt basis: u13 status 2 (exact cycle or runs over blank), re-confirmed by tmx `mac6` and `mac8` (and `hl10` where it finishes). Engine-proved, not formally verified, not checked against published lists. Removed 2026-12-12: old indices 42949, 51568, 149808, 161371, 195687, 211173, 286034.
- Halt basis: u13 halt plus a matching second engine. 57 halts from the 2026-12-11 sweep had no second engine and 3,288 were judged under the older rule; they are decided but flagged in `2x6_decided.txt` for re-verification (recipe 4).
- To decide more machines later: append them to `2x6_decided.txt` and rebuild the working list from the previous one; keep this section true.

Never state that a halter, non-halter or reach is *new* without checking known lists, and say whether counts are exact-verified or lower bounds.

## 6. Recipes (substitute numbers; sizes in section 9)
1. **Whole list, quick pass**: `LIST` = main list, `START "0"`, `END "0"`, `SHARDS "256"`, `SECS "1"`, `AUDIT "50"`.
2. **Test a range** (also after any code change): `START "0"`, `END "20000"`, `SHARDS "20"`, `SECS "1"`, `AUDIT "50"`.
3. **Custom subset** (for example all halts, the top-reach machines, a retry set): Claude writes a plain text file of codes (one per line, validated for the 37-character format where applicable); the user downloads it from the file card and uploads it to the repo root; then `LIST` = that file, `START "0"`, `END "0"`, `SHARDS` = about count/100.
4. **Re-verify halts**: list of halting codes, `SECS "5"`, `AUDIT "0"`.
5. **Deeper run of chosen machines**: list of those codes, `SHARDS` = count (max 256), `SECS` = 600 to 18000 (job limit is 6 h; keep under about 20000), `AUDIT "0"`.
6. **Full audit of everything**: `AUDIT "1"` (adds a few seconds per machine).
7. **New list from an old run**: from `halts.txt` the code is the second whitespace-separated column; from `top_reach.txt` likewise.

## 7. Working rules between Claude and the human
- Presented file cards **cannot be copied from** on the user's iPad. Any text the user must paste (workflow, scripts, `env:` blocks) is printed **inline in the chat in a code block**. Files can be downloaded from cards and uploaded through Add file, Upload files.
- Claude's web fetch can open only the repo's main page, not `tree/`, `blob/`, `actions` or raw pages (robots rules, rate limits), and only for URLs the user pastes or a search returns. Therefore **the user must attach result files**. Claude cannot start runs, see run status, or push.
- Claude always tests helper scripts locally before sending them (1 CPU sandbox; `gcc` available; commands over 300 s must be split into chunks writing to files). If something was not run on GitHub itself, say so.
- Ask the user for green or red status and the last 30 log lines on failure. Common failures: wrong file name or nesting; YAML indentation damaged on paste (delete and paste again); missing write permission (merge job 403); list file name mismatch (plan job "file not found").
- Keep instructions numbered, short, and phrased for a phone-sized screen.

## 8. GitHub facts this runbook relies on (re-check if behaviour changes)
Public repo: unlimited minutes on standard runners; runners about 4 vCPU, 16 GB RAM; 6 h per job; 20 concurrent jobs on a free account; at most 256 matrix jobs per run; artifacts kept 90 days; a private repo would instead get a monthly minute allowance (2,000 on the free plan) and 2-vCPU runners. Runner CPUs vary between jobs, so wall-clock-limited reach has some noise.

## 9. Sizing rules of thumb (estimates)
- Per machine at SECS seconds on a 4-core runner with 4 workers: runner cost about `SECS / 4` runner-seconds per machine. Whole 389,503-machine list at 1 s: roughly 108 CPU-hours, about 1,600 runner-minutes, about 1.5 to 3 h wall with 256 shards (waves of 20 jobs).
- Per job wall time is roughly `(machines per shard) x (SECS + overhead) / WORKERS`. Overhead is small for undecided machines; each halt adds verification time (seconds typical, up to about 3.5 minutes worst case with all four tmx engines timing out).
- A range of 20,000 machines at 1 s in 20 shards takes about 10 minutes.
- Speedup of u13 over a plain C loop (about 2e8 steps/s) was measured once on 24 machines: 1.4x worst, 7x median, about 1,200x at the 75th percentile, about 1.7e7x best. Blocking gives a 1x to 10x constant factor; sweep and counter structure gives unbounded gains; chaotic machines get only the constant factor.

## 10. Extending the process
Add an engine, a different list, or a new check by: changing the repo files, testing locally, updating section 2 to 6 and the change log. A different symbol or state count works only if u13 supports it (the 2x6 list uses 2 states and 6 symbols; u13 and tmx parse other sizes but only 2x6 has been run on Actions). The earlier BB(2,5) pipeline workflows (`sweep.yml`, `long.yml`, `verify.yml`, scripts under `tools/`) exist only in the chat bundle `bb25-actions-repo.zip` and are **not** deployed on this repo.

## 11. Change log
| Version | Date | Change |
|---|---|---|
| 1 | 2026-12-11 | first hand-off, specific to the first full sweep |
| 2 | 2026-12-11 | rewritten as a general runbook; results moved to section 12; maintenance rule added |
| 3 | 2026-12-12 | decided machines (5,761 halts + 7 non-halts) removed from the working list; added `2x6_holdouts_383735.txt.gz`, `2x6_decided.txt`, section 5a |

## 12. Dated run log (the only section meant to change per sweep; not authoritative about the process)
| Date | List and range | SECS, shards | Outcome in brief | Notes |
|---|---|---|---|---|
| 2026-12-11 | 2x6 list, all 389,503 | 1, 256 | no gaps; 5,761 halts, 7 non-halt proofs, 0 fingerprint mismatches in 7,791 audits; 0 halt disagreements, with 57 halts lacking a second engine under the old check | run used the older halt rule; follow-up: re-verify halts with the current rule, identify the 7 non-halt proofs, deeper runs on the top-reach machines |
| 2026-12-11 | first 20,000 | 1, 20 | 311 halts, 400/400 audits agree | test runs; first used the old halt rule |
| 2026-12-12 | (no run) review of the 2026-12-11 sweep | n/a | merged.jsonl.gz read offline; the 7 non-halts re-confirmed with tmx mac6, mac8, hl10 (195687: hl10 hit node cap, two block engines agree) | working list now 383735 undecided machines; 57 halts lack a second engine |
Add one row per sweep: date, list and range, SECS and shards, outcome, open follow-ups. Keep it factual and short.

## 13. Opening message for a new chat
"Continue from PROJECT_CONTEXT_6 (runbook). Repo: github.com/busiestbeaver3/Busy-beaver-2-6-searches. I am on an iPad and can edit files on github.com, run the u13 run workflow, and attach results. Task: <what you want>. Tell me if anything in the runbook no longer matches the repo."
