#!/bin/sh
# Which soldiers beat the player's archers with a horse screen, price for price: tests/scenarios/screen_fight.eeai (22
# fights a game, ~20 s).
# usage: [FROM=1] [TO=6] [NAME=sf] [DLL=...] [JOBS=n] sh scripts/test/screen_fight.sh
cd "$(dirname "$0")/../.."
. scripts/test/jobs.sh
NAME=${NAME:-sf}_$(date +%Y%m%d%H%M%S)
for g in $(seq "${FROM:-1}" "${TO:-6}"); do
    job -Save newgame.ees -TimeoutSec 900 -Tag "_${NAME}_g$g" -IniExtra "headless=1,turbo=1,random_map=Continental,ai_count=2,seed=101,teams=ffa,start_epoch=2,ai_cheat=0,ai_ignore=1,ai_diplomacy=0,save_state=0,quit_minutes=40,game_seed=$g,setup=tests/scenarios/screen_fight.eeai${EXTRA:+,$EXTRA}"
done
jobs_wait
local/venv/Scripts/python.exe scripts/results/screen_fight.py "$NAME"
