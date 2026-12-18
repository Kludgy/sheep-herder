#!/usr/bin/env bash
set -euo pipefail

# Load .env variables (OPENAI_API_BASE, OPENAI_API_KEY)
set -a
source .env
set +a

git checkout -B night-shift

while grep -q "^- \[ \]" PLAN.md; do
    NEXT_TASK=$(grep -m 1 "^- \[ \]" PLAN.md | sed 's/^- \[ \] //')
    echo "=========================================="
    echo "Starting Task: $NEXT_TASK"
    echo "=========================================="

    aider --model openai/qwen4-coder \
          --yes \
          --auto-test \
          --test-cmd "cmake --build build -j12 && ctest --test-dir build --output-on-failure && xvfb-run -a ./build/sheep_herder --headless-frames=3" \
          --message "Read AGENTS.md and PLAN.md. Implement ONLY this single unchecked task: '$NEXT_TASK'. Keep src/sim/ free of raylib headers, add Catch2 unit tests if simulation logic changed, verify the build/tests/headless smoke check pass, and mark the task [x] in PLAN.md."

    # Hard verification gate before committing
    if ! (cmake --build build -j12 && ctest --test-dir build --output-on-failure && xvfb-run -a ./build/sheep_herder --headless-frames=3); then
        echo "ERROR: Task '$NEXT_TASK' failed final verification. Reverting uncommitted changes and stopping."
        git checkout -- .
        exit 1
    fi

    git add -A
    git commit -m "agent: $NEXT_TASK"
done

echo "All tasks in PLAN.md completed cleanly."
