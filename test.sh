#!/bin/sh
# test.sh - end-to-end tests for the Docker image.
#
# Usage: sh test.sh [image]        (default image: examprep:1.0)
#
# These tests do NOT look inside the C code. They run the real container,
# give it inputs and check what comes out, just like a user would.
#   check       -> the output must contain the expected text
#   check_fails -> the program must refuse the input (exit code not 0)

IMAGE="${1:-examprep:1.0}"
FAILED=0

check() {
  out=$(docker run --rm "$IMAGE" $1)
  if echo "$out" | grep -qF -- "$2"; then
    echo "PASS: $1 -> contains '$2'"
  else
    echo "FAIL: $1 -> expected '$2', got:"
    echo "$out"
    FAILED=1
  fi
}

check_fails() {
  if docker run --rm "$IMAGE" $1 > /dev/null 2>&1; then
    echo "FAIL: '$1' should have been refused"
    FAILED=1
  else
    echo "PASS: '$1' was refused"
  fi
}

# Normal cases: my own situation with the three different goals
check "7.5 14 11 4 30 2" "Verdict:         TIGHT"
check "7.5 14 11 4 30 1" "Verdict:         ON TRACK"
check "7.5 14 11 4 30 3" "Verdict:         AT RISK"
check "7.5 14 11 4 30 2" "Per day:         2.9 h"

# Edge case: nothing missed, so nothing to study
check "7.5 14 0 4 30 3" "Hours to study:  0.0 h"

# Error cases: the program must refuse these
check_fails "abc 14 11 4 30 2"      # credits is not a number
check_fails "7.5 14 11 50 30 2"     # more than 24 free hours a day
check_fails "7.5 14 20 4 30 2"      # more weeks behind than the course has
check_fails "7.5 14 11 4 30 5"      # goal must be 1, 2 or 3
check_fails "7.5 14"                # not enough inputs

if [ "$FAILED" -eq 0 ]; then
  echo "All tests passed"
else
  echo "Some tests failed"
fi
exit $FAILED
