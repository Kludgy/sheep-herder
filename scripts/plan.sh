#!/usr/bin/env bash
set -euo pipefail

if [ -f .env ]; then
    set -a
    source .env
    set +a
fi

if [ -z "${OPENROUTER_API_KEY:-}" ]; then
    echo "ERROR: OPENROUTER_API_KEY is not set in environment or .env."
    exit 1
fi

PROMPT="${1:?Usage: ./scripts/plan.sh \"<planning instruction>\"}"
PLAN_MODEL="${PLAN_MODEL:-openrouter/anthropic/claude-sonnet-5.6}"

aider --model "$PLAN_MODEL" \
      --reasoning-effort high \
      --edit-format whole \
      --no-restore-chat-history \
      --yes \
      --read AGENTS.md \
      --message "Follow all rules in AGENTS.md—especially the PLAN.md Two-Level Task Format (short '- [ ] Title (files: path1, path2)' line under 100 chars, followed by 2-space indented '-' sub-bullets with no blank lines inside a task). Instruction: $PROMPT" \
      PLAN.md

# Post-flight check 1: verify every '- [ ]' line includes '(files: ...)'
BAD_LINES=$(grep -E '^- \[ \]' PLAN.md | grep -Ev '\(files?:[[:space:]]*[^)]+\)' || true)
if [ -n "$BAD_LINES" ]; then
    echo "WARNING: The following tasks in PLAN.md are missing '(files: ...)' and will halt overnight.sh:"
    echo "$BAD_LINES"
    exit 1
fi

# Post-flight check 2: verify every '- [ ]' header is short enough to have been split into two-level sub-bullets
LONG_LINES=$(awk '/^- \[ \]/ && length($0) > 110 { print }' PLAN.md || true)
if [ -n "$LONG_LINES" ]; then
    echo "WARNING: The following '- [ ]' headers exceed 110 chars and were not split into two-level sub-bullets:"
    echo "$LONG_LINES"
    exit 1
fi

echo "PLAN.md updated and validated cleanly."
