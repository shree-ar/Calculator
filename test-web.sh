#!/bin/sh
# test-web.sh - tests the website from the outside, like a user would.
# The server must already be running:  python3 server.py
#
# Each request goes through the whole chain:
#   curl -> server.py -> docker run -> examprep (the C program) -> back to curl

URL="http://localhost:8000"
FAILED=0

check() {
  reply=$(curl -s "$URL$2")
  if echo "$reply" | grep -qF -- "$3"; then
    echo "PASS: $1"
  else
    echo "FAIL: $1 -> got '$reply', expected it to contain '$3'"
    FAILED=1
  fi
}

# The page itself loads
check "home page loads"     "/"   "Exam Prep Planner"

# Correct plans
check "goal 2 is TIGHT"     "/plan?credits=7.5&weeks=14&behind=11&free=4&days=30&goal=2"  "TIGHT"
check "goal 1 is ON TRACK"  "/plan?credits=7.5&weeks=14&behind=11&free=4&days=30&goal=1"  "ON TRACK"
check "goal 3 is AT RISK"   "/plan?credits=7.5&weeks=14&behind=11&free=4&days=30&goal=3"  "AT RISK"

# Bad inputs must be refused ("ok": false)
check "abc is refused"        "/plan?credits=abc&weeks=14&behind=11&free=4&days=30&goal=2"  "\"ok\": false"
check "50 free hours refused" "/plan?credits=7.5&weeks=14&behind=11&free=50&days=30&goal=2" "\"ok\": false"

if [ "$FAILED" -eq 0 ]; then
  echo "All website tests passed"
else
  echo "Some website tests failed"
fi
exit $FAILED
