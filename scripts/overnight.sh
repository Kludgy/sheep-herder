#!/usr/bin/env bash
set -euo pipefail

if [ -f .env ]; then
    set -a
    source .env
    set +a
fi

LOCAL_HOST="127.0.0.1:8080"
export OPENAI_API_BASE="${OPENAI_API_BASE:-http://${LOCAL_HOST}/v1}"
export OPENAI_API_KEY="${OPENAI_API_KEY:-local-no-key-needed}"

# Resume existing night-shift branch (create from main only if it doesn't exist)
if git show-ref --verify --quiet refs/heads/night-shift; then
    git checkout night-shift
else
    git checkout -b night-shift
fi

VERIFY_CMD="cmake --build build -j12 && ctest --test-dir build --output-on-failure && xvfb-run -a ./build/sheep_herder --headless-frames=3"

while grep -q "^- \[ \]" PLAN.md; do
    NEXT_TASK=$(grep -m 1 "^- \[ \]" PLAN.md | sed 's/^- \[ \] //')
    echo "=========================================="
    echo "Starting Task: $NEXT_TASK"
    echo "=========================================="

    aider --model openai/qwen4-coder \
          --yes \
          --no-auto-commits \
          --auto-test \
          --test-cmd "bash -c 'set -o pipefail; ($VERIFY_CMD) 2>&1 | tail -n 50'" \
          --message "Read AGENTS.md and PLAN.md. Implement ONLY this single unchecked task: '$NEXT_TASK'. Keep src/sim/ free of raylib headers, add Catch2 unit tests if simulation logic changed, ensure build/tests/headless smoke check pass, and mark the task [x] in PLAN.md." \
          AGENTS.md PLAN.md

    if ! eval "$VERIFY_CMD"; then
        echo "ERROR: Task '$NEXT_TASK' failed final verification. Reverting working tree and stopping."
        git checkout -- .
        git clean -fd
        exit 1
    fi

    git add -A
    git commit -m "agent: $NEXT_TASK"
done

echo "All tasks in PLAN.md completed cleanly on branch 'night-shift'!"

