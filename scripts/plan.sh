#!/usr/bin/env bash
set -euo pipefail

PROMPT="${1:?Usage: ./scripts/plan.sh \"<planning instruction>\"}"

aider --model openrouter/anthropic/claude-sonnet-5.5 \
      --edit-format whole \
      --no-restore-chat-history \
      --yes \
      --read AGENTS.md \
      --message "Follow all rules in AGENTS.md—especially the PLAN.md Two-Level Task Format (short '- [ ] Title (files: path1, path2)' line under 100 chars, followed by 2-space indented '-' sub-bullets with no blank lines inside a task). Instruction: $PROMPT" \
      PLAN.md

# Post-flight check: verify every '- [ ]' line includes '(files: ...)'
BAD_LINES=$(grep -E '^- \[ \]' PLAN.md | grep -Ev '\(files?:[[:space:]]*[^)]+\)' || true)
if [ -n "$BAD_LINES" ]; then
    echo "WARNING: The following tasks in PLAN.md are missing '(files: ...)' and will halt overnight.sh:"
    echo "$BAD_LINES"
    exit 1
fi

echo "PLAN.md updated and validated cleanly."
