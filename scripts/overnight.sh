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
    SHORT_TITLE=$(echo "$NEXT_TASK" | cut -d':' -f1 | sed 's/ (files:.*//')
    echo "=========================================="
    echo "Starting Task: $SHORT_TITLE"
    echo "=========================================="

    aider --model openai/qwen4-coder \
          --yes \
          --no-auto-commits \
          --auto-test \
          --test-cmd "bash -c 'set -o pipefail; ($VERIFY_CMD) 2>&1 | tail -n 50'" \
          --message "Read AGENTS.md and PLAN.md. Implement ONLY this single unchecked task: '$NEXT_TASK'. If this task is already implemented and tested, do not modify code—simply mark it [x] in PLAN.md. Keep src/sim/ free of raylib headers, ensure build/tests/headless smoke check pass, and mark the task [x] in PLAN.md." \
          AGENTS.md PLAN.md || true

    # Hard verification gate: never commit broken code
    if ! eval "$VERIFY_CMD"; then
        echo "ERROR: Task '$SHORT_TITLE' failed final verification. Reverting working tree and stopping."
        git checkout -- .
        git clean -fd
        exit 1
    fi

    # Auto-advance PLAN.md if the task was already implemented and left unchecked
    if grep -Fq -- "- [ ] $NEXT_TASK" PLAN.md; then
        python3 -c '
import sys
with open("PLAN.md", "r") as f: text = f.read()
text = text.replace("- [ ] " + sys.argv[1], "- [x] " + sys.argv[1], 1)
with open("PLAN.md", "w") as f: f.write(text)
' "$NEXT_TASK"
    fi

    if [ -n "$(git status --porcelain)" ]; then
        git add -A
        git commit -m "agent: $SHORT_TITLE"
    fi
done

echo "All tasks in PLAN.md completed cleanly on branch 'night-shift'!"
