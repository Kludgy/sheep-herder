#!/usr/bin/env bash
set -euo pipefail

# Safely load .env if present (keeps OPENROUTER_API_KEY out unless explicitly added)
if [ -f .env ]; then
    set -a
    source .env
    set +a
fi

# Ensure OPENAI_API_BASE defaults cleanly to your local llama-server (port 8080, path /v1)
LOCAL_HOST="127.0.0.1:8080"
export OPENAI_API_BASE="${OPENAI_API_BASE:-http://${LOCAL_HOST}/v1}"
export OPENAI_API_KEY="${OPENAI_API_KEY:-local-no-key-needed}"

# Create or reset the night-shift branch from current HEAD
git checkout -B night-shift

VERIFY_CMD="cmake --build build -j12 && ctest --test-dir build --output-on-failure && xvfb-run -a ./build/sheep_herder --headless-frames=3"

while grep -q "^- \[ \]" PLAN.md; do
    NEXT_TASK=$(grep -m 1 "^- \[ \]" PLAN.md | sed 's/^- \[ \] //')
    echo "=========================================="
    echo "Starting Task: $NEXT_TASK"
    echo "=========================================="

    aider --model openai/qwen4-coder \
          --yes \
          --auto-test \
          --test-cmd "$VERIFY_CMD" \
          --message "Read AGENTS.md and PLAN.md. Implement ONLY this single unchecked task: '$NEXT_TASK'. Keep src/sim/ free of raylib headers, add Catch2 unit tests if simulation logic changed, ensure build/tests/headless smoke check pass, and mark the task [x] in PLAN.md."

    # Hard verification gate: never commit broken code
    if ! eval "$VERIFY_CMD"; then
        echo "ERROR: Task '$NEXT_TASK' failed final verification. Reverting uncommitted changes and stopping."
        git checkout -- .
        exit 1
    fi

    # Commit any remaining edits (such as the [x] checkbox in PLAN.md)
    if [ -n "$(git status --porcelain)" ]; then
        git add -A
        git commit -m "agent: $NEXT_TASK"
    fi
done

echo "All tasks in PLAN.md completed cleanly on branch 'night-shift'!"
