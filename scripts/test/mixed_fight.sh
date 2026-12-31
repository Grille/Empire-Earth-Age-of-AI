#!/bin/sh
# The fight alone: tests/scenarios/mixed_fight.eeai (15 fights a game, ~15 s) with P2's tactics (dll/ai/tactics.c) at each
# value of a test key, paired by seed.
# usage: [KEY=v_tactics] [FROM=1] [TO=12] [NAME=mf] [DLL=...] [JOBS=n] sh scripts/test/mixed_fight.sh <base value> <value> ...
cd "$(dirname "$0")/../.."
. scripts/test/jobs.sh
[ $# -ge 2 ] || { echo "usage: sh scripts/test/mixed_fight.sh <base value> <value> ..."; exit 1; }
KEY=${KEY:-v_tactics}; NAME=${NAME:-mf}_$(date +%Y%m%d%H%M%S)
for g in $(seq "${FROM:-1}" "${TO:-12}"); do for v in "$@"; do
    job -Save newgame.ees -TimeoutSec 900 -Tag "_${NAME}_v${v}_g$g" -IniExtra "headless=1,turbo=1,random_map=Continental,ai_count=2,seed=101,teams=ffa,start_epoch=2,ai_cheat=0,ai_ignore=1,ai_diplomacy=0,save_state=0,quit_minutes=26,game_seed=$g,setup=tests/scenarios/mixed_fight.eeai,variant_players=2,$KEY=$v"
done; done
jobs_wait
local/venv/Scripts/python.exe scripts/results/mixed_fight.py "$NAME" "$@"
