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

READ_FILES=(
    AGENTS.md
    CMakeLists.txt
    src/main_native.cpp
    src/main_web.cpp
    src/sim/components.hpp
    src/sim/tuning.hpp
    src/sim/ui_contract.hpp
    src/sim/world.hpp
    src/sim/world.cpp
    src/view_raylib/world_renderer.hpp
    src/view_raylib/native_ui.hpp
    src/view_raylib/tuning_panel.hpp
    src/view_web/index.html
)

READ_ARGS=()
for f in "${READ_FILES[@]}"; do
    if [ -f "$f" ]; then
        READ_ARGS+=(--read "$f")
    fi
done

aider --model "$PLAN_MODEL" \
      --reasoning-effort medium \
      --edit-format diff \
      --no-restore-chat-history \
      --yes \
      "${READ_ARGS[@]}" \
      --message "Apply edits directly to PLAN.md using SEARCH/REPLACE blocks. Follow all rules in AGENTS.md—especially the PLAN.md Two-Level Task Format (short '- [ ] Title (files: path1, path2)' line under 100 chars, followed by 2-space indented '-' sub-bullets with no blank lines inside a task). Do NOT request additional files. Instruction: $PROMPT" \
      PLAN.md

# Post-flight check 0: ensure PLAN.md was actually modified on disk
if git diff --quiet HEAD -- PLAN.md 2>/dev/null && git diff --quiet PLAN.md; then
    echo "ERROR: PLAN.md was not modified on disk."
    exit 1
fi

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
