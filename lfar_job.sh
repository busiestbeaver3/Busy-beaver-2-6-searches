#!/bin/bash
# lfar_job.sh - run one shard of an lfar sweep.   env: LIST SHARD SHARDS WORKERS PRESET [SKIP] [OUTDIR] [AUDIT]
# Machines are dealt round-robin (list position mod nparts), so every shard sees the same mix of easy and hard machines.
set -u
LIST=${LIST:?}; SHARD=${SHARD:-0}; SHARDS=${SHARDS:-1}; WORKERS=${WORKERS:-4}; PRESET=${PRESET:-tail}; OUTDIR=${OUTDIR:-out}; AUDIT=${AUDIT:-1}
mkdir -p "$OUTDIR"; cd "$(dirname "$0")"
case "$LIST" in *.gz) zcat "$LIST" > list.txt ;; *) cp "$LIST" list.txt ;; esac
[ -x ./lfar_L2 ] || g++ -O3 -march=native -o lfar_L2 lfar_L2.cpp || exit 2
# new levels, all tried AFTER the original L1 stages (so every L1 decision is reproduced first):
KS="12:8,20:10,24:12,32:10,32:18,48:12,48:16,64:16,100:12,28:12:2,36:14:2,16:6:0:2,16:6:0:4,28:12:0:2,28:12:0:6,16:1:1,20:4:1,28:3:1,32:2:1,48:3:1,64:2:1,80:3:1,24:8:1:2,40:2:1:4"
# known-answer gate: 20 machines the original sweep proved non-halting must all be proved again
rm -f gate.out; ./lfar_L2 --list=gate.txt --out=gate.out 2>/dev/null; GN=$(awk -F'\t' '$2=="N"' gate.out | wc -l)
[ "$GN" = "20" ] || { echo "GATE FAILED: $GN/20"; exit 3; }
python3 verify_lfar.py gate.txt gate.out | tail -1
case "$PRESET" in
  l1)   ARGS="--fill=sink" ;;
  tail) ARGS="--fill=sink,self,zero --budget_ms=4000 --stage3=3e6|1000|$KS --stage4=1e6|800|128:12,200:20,300:16" ;;
  max)  ARGS="--fill=sink,self,zero --budget_ms=15000 --cfgbytes=600000000 --stage3=3e6|2000|$KS,60:12,80:16,100:20 --stage4=2e6|2000|128:12,160:16,200:20,300:16,400:24 --stage5=8e6|2000|500:20,640:28" ;;
  *) echo "unknown PRESET $PRESET"; exit 2 ;;
esac
[ -n "${SKIP:-}" ] && ARGS="$ARGS --skip=$SKIP"
NP=$((SHARDS*WORKERS)); P=0
for k in $(seq 0 $((WORKERS-1))); do
  ./lfar_L2 --list=list.txt --out="$OUTDIR/s${SHARD}_w$k.tsv" --stats="$OUTDIR/s${SHARD}_w$k.stats" --part=$((SHARD*WORKERS+k)) --nparts=$NP $ARGS 2> "$OUTDIR/s${SHARD}_w$k.log" &
done
wait
cat "$OUTDIR"/s${SHARD}_w*.tsv > "$OUTDIR/shard$SHARD.tsv"; rm -f "$OUTDIR"/s${SHARD}_w*.tsv
cat "$OUTDIR"/s${SHARD}_w*.stats > "$OUTDIR/shard$SHARD.stats" 2>/dev/null; rm -f "$OUTDIR"/s${SHARD}_w*.stats
cat "$OUTDIR"/s${SHARD}_w*.log > "$OUTDIR/shard$SHARD.log"; rm -f "$OUTDIR"/s${SHARD}_w*.log
# independent re-check of the certificates (python, separate implementation); AUDIT=K checks every K-th, 0 = none
if [ "$AUDIT" != "0" ]; then python3 verify_lfar.py list.txt "$OUTDIR/shard$SHARD.tsv" --every "$AUDIT" --tmax 120 > "$OUTDIR/shard$SHARD.audit"; echo "audit exit $?" >> "$OUTDIR/shard$SHARD.audit"; fi
gzip -9 -f "$OUTDIR/shard$SHARD.tsv"
cat "$OUTDIR/shard$SHARD.log"; cat "$OUTDIR/shard$SHARD.audit" 2>/dev/null | tail -3
