#!/usr/bin/env bash
set -euo pipefail

PROMPT="${1:?Usage: ./scripts/plan.sh \"<planning instruction>\"}"

aider --model openrouter/anthropic/claude-sonnet-5.5 \
      --edit-format whole \
      --no-restore-chat-history \
      --yes \
      --read AGENTS.md \
      --message "$PROMPT" \
      PLAN.md
