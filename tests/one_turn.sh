#!/bin/sh
# run from the project root after make
set -eu
program=$(pwd)/mars_sim
sample=$(pwd)/tests
work=$(mktemp -d)
cd "$work"
trap 'rm -f base events actions result expected; rmdir "$work"' EXIT

check_result()
{
    printf 'RESULT %s\nTIME %d\nPOWER %d\nOXYGEN %d\nWATER %d\nTEMPERATURE %d\nHULL %d\nROBOT %d\nACTIVE_ROBOT %d\nREPAIRED %d\nFAILED_ACTION %d\nSCORE %d\n' "$@" > expected
    "$program" --events events --output result --actions actions --base base
    diff -u expected result
}

cp "$sample/base.txt" base
printf '1\n%s\n' "$(sed -n '2p' "$sample/events.txt")" > events
printf '1\n%s\n' "$(sed -n '2p' "$sample/actions.txt")" > actions
check_result SURVIVED 1 80 78 59 22 95 1 1 0 0 30

# the fault must be visible to the action in the same turn
printf '1\nCOMMUNICATION_LOSS POWER -95\n' > events
printf '1\nRESTART COMMUNICATION\n' > actions
check_result SURVIVED 1 0 78 59 22 100 1 0 0 0 23

printf '1\nOXYGEN_LEAK OXYGEN -25 HULL -10\n' > events
printf '1\nREPAIR OXYGEN\n' > actions
check_result SURVIVED 1 100 53 59 22 90 1 0 0 1 25

# only the action changes between these two runs
printf 'HULL 100\nROBOT 1\nWATER 1\n\nTEMPERATURE 0\nPOWER 100\nOXYGEN 2\n' > base
printf '\n1\n\nDUST_STORM%300s 0\n' POWER > events
printf '1\nWAIT\n' > actions
check_result FAILED 1 100 0 0 0 100 1 0 0 0 21
printf '1\nSHUTDOWN LAB\n' > actions
check_result SURVIVED 1 100 1 1 0 100 1 0 0 0 21

printf '1\nMETEOR_STRIKE HULL -150 OXYGEN 3 TEMPERATURE -1\n' > events
printf '1\nWAIT\n' > actions
check_result FAILED 1 100 3 0 -1 0 1 0 0 0 11

printf '1\nWATER_CONTAMINATION HULL 25 POWER -103 WATER 5\n' > events
printf '1\nREPAIR SOLAR\n' > actions
check_result FAILED 1 0 0 5 0 100 1 0 0 1 6

printf '2\nWAIT\nWAIT\n' > actions
status=0
"$program" --base base --events events --actions actions --output result || status=$?
test "$status" -eq 2
printf 'RESULT ERROR\nREASON Action count 2 does not match event count 1\n' > expected
diff -u expected result
