#!/bin/sh
# run from the project root after make
set -eu
program=$(pwd)/mars_sim
sample=$(pwd)/tests
work=$(mktemp -d)
cd "$work"
trap 'rm -f base events actions result expected stderr; rmdir "$work"' EXIT

check_status()
{
    expected_status=$1
    shift
    status=0
    "$program" "$@" 2>stderr || status=$?
    test "$status" -eq "$expected_status"
}

check_error()
{
    expected_status=$1
    reason=$2
    shift 2
    rm -f result
    check_status "$expected_status" "$@"
    printf 'RESULT ERROR\nREASON %s\n' "$reason" > expected
    diff -u expected result
}

check_files()
{
    check_error "$1" "$2" --base base --events events --actions actions --output result
}

printf '1\nDUST_STORM POWER 0\n' > events
printf '1\nWAIT\n' > actions

# base file diagnostics
sed 's/^POWER 100$/POWER -100/' "$sample/base.txt" > base
check_files 3 'Base field POWER out of range (0 to 1000): -100'
sed 's/^POWER 100$/POWER 12abc/' "$sample/base.txt" > base
check_files 3 'Base field POWER needs an integer, got 12abc'
sed '/^HULL /d' "$sample/base.txt" > base
check_files 3 'Missing base field HULL'
sed 's/^HULL 100$/POWER 100/' "$sample/base.txt" > base
check_files 3 'Duplicate base field POWER'
sed 's/^HULL 100$/UNKNOWN 100/' "$sample/base.txt" > base
check_files 3 'Unknown base field UNKNOWN'
cp "$sample/base.txt" base

# script count and event fields
printf 'two\n' > events
check_files 4 'Event count needs an integer, got two'
printf '1\nDUST_STORM POWER 12abc\n' > events
check_files 4 'Event 1: POWER needs an integer change, got 12abc'
printf '1\nDUST_STORM FUEL 5\n' > events
check_files 4 'Event 1: unknown resource FUEL'
printf '1\nDUST_STORM POWER\n' > events
check_files 4 'Event 1: missing change for POWER'
printf '1\nDUST_STORM POWER 0 WATER 0 HULL 0 OXYGEN 0\n' > events
check_files 4 'Event 1: at most 3 resource changes are allowed'
printf '1\nDUST_STORM POWER 0\n' > events
printf '1\nREPAIR WATER\n' > actions
check_files 5 'Action 1: unknown repair target WATER'
printf '1\nWAIT\n' > actions

# command-line and file errors
check_error 2 'Missing option --actions' --base base --events events --output result
check_error 2 'Unknown option --foo' --base base --foo events --actions actions --output result
check_error 2 'Duplicate option --base' --base base --base base --output result
check_error 4 "Could not open events file 'missing'" --base base --events missing --actions actions --output result
check_error 5 "Could not open actions file 'missing'" --base base --events events --actions missing --output result
check_error 3 "Could not open base file 'missing'" --base missing --events events --actions actions --output result

check_status 2 --base base --events events --actions actions --output
printf 'Missing file path after --output\n' > expected
diff -u expected stderr

check_status 1 --base base --events events --actions actions --output missing/result
printf "Could not write result to 'missing/result'\n" > expected
diff -u expected stderr

check_status 3 --base missing --events events --actions actions --output missing/result
printf "Could not write error result to 'missing/result'\nCould not open base file 'missing'\n" > expected
diff -u expected stderr
