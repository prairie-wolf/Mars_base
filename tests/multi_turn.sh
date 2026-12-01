#!/bin/sh
# run from the project root after make
set -eu
program=$(pwd)/mars_sim
sample=$(pwd)/tests
work=$(mktemp -d)
cd "$work"
trap 'rm -f base events actions result expected; rmdir "$work"' EXIT

run_sim()
{
    "$program" --base base --events events --actions actions --output result
}

check_result()
{
    printf 'RESULT %s\nTIME %d\nPOWER %d\nOXYGEN %d\nWATER %d\nTEMPERATURE %d\nHULL %d\nROBOT %d\nACTIVE_ROBOT %d\nREPAIRED %d\nFAILED_ACTION %d\nSCORE %d\n' "$@" > expected
    run_sim
    diff -u expected result
}

check_error()
{
    status=0
    run_sim || status=$?
    test "$status" -eq "$1"
    printf 'RESULT ERROR\nREASON %s\n' "$2" > expected
    diff -u expected result
}

# the public four-turn sample
cp "$sample/base.txt" base
cp "$sample/events.txt" events
cp "$sample/actions.txt" actions
check_result SURVIVED 4 45 47 56 14 85 1 1 1 0 35

# repair an earlier fault and keep the lab closed in the following turn
printf '5\nOXYGEN_LEAK OXYGEN -20 POWER -90\nDUST_STORM POWER 0\nDUST_STORM POWER 0\nDUST_STORM POWER 0\nDUST_STORM POWER 0\n' > events
printf '5\nWAIT\nACTIVATE ROBOT\nREPAIR OXYGEN\nSHUTDOWN LAB\nWAIT\n' > actions
check_result SURVIVED 5 0 52 57 22 100 1 1 1 0 35

# survive the maximum number of turns
sed 's/^OXYGEN 80$/OXYGEN 200/' "$sample/base.txt" > base
printf '72\n' > events
printf '72\n' > actions
i=0
while [ "$i" -lt 72 ]
do
    printf 'DUST_STORM POWER 0\n' >> events
    printf 'WAIT\n' >> actions
    i=$((i + 1))
done
check_result SURVIVED 72 100 56 0 22 100 1 0 0 0 97

# a valid second turn cannot restore a base that failed in turn one
sed 's/^OXYGEN 80$/OXYGEN 2/' "$sample/base.txt" > base
printf '2\nDUST_STORM POWER -1\nWATER_CONTAMINATION OXYGEN 100 POWER 50\n' > events
printf '2\nWAIT\nACTIVATE ROBOT\n' > actions
check_result FAILED 1 99 0 59 22 100 1 0 0 0 25

printf '3\nWAIT\nWAIT\nWAIT\n' > actions
check_error 2 'Action count 3 does not match event count 2'

# reject invalid input even in a round the base would never reach
printf '2\nDUST_STORM POWER -1\nUNKNOWN_EVENT\n' > events
printf '2\nWAIT\nWAIT EXTRA\n' > actions
check_error 4 'Event 2: unknown event UNKNOWN_EVENT'
printf '2\nDUST_STORM POWER -1\nWATER_CONTAMINATION OXYGEN 100 POWER 50\n' > events
check_error 5 "Action 2: unknown command 'WAIT EXTRA'"
cp "$sample/base.txt" base
check_error 5 "Action 2: unknown command 'WAIT EXTRA'"

printf '2\nWAIT\n' > actions
check_error 5 'Action file declares 2 records but contains 1'

printf '2\nWAIT\nWAIT\nWAIT\n' > actions
check_error 5 'Action file declares 2 records but has an extra record at 3'

printf '73\n' > events
check_error 2 'Event count must be 1 to 72, got 73'
