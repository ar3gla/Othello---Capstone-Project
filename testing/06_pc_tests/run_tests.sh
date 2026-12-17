#!/bin/sh
# Builds and runs the PC tests with gcc. Run from the tests/ folder.
set -e
F=../firmware
gcc -O2 -std=c99 -o /tmp/test_time_limit test_time_limit.c $F/othello_ai.c $F/othello_rules.c
gcc -O2 -std=c99 -o /tmp/test_rules_dump test_rules_dump.c $F/othello_rules.c
echo "== every difficulty level stays in time";  /tmp/test_time_limit
echo "== rule engine move and flip dump";        /tmp/test_rules_dump | tail -3