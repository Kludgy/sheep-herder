set -euo pipefail

if [ -f .env ]; then
    set -a
    source .env
    set +a
fi

LOCAL_HOST="127.0.0.1:8080"
export OPENAI_API_BASE="${OPENAI_API_BASE:-http://${LOCAL_HOST}/v1}"
export OPENAI_API_KEY="${OPENAI_API_KEY:-local-no-key-needed}"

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

    aider --edit-format diff-fenced \
          --model openai/qwen4-coder \
          --yes \
          --no-auto-commits \
          --auto-test \
          --test-cmd "bash -c 'set -o pipefail; ($VERIFY_CMD) 2>&1 | tail -n 50'" \
          --message "Read AGENTS.md and PLAN.md. Implement ONLY this single unchecked task: '$NEXT_TASK'. You MUST write real code/tests (never leave header-only stubs), keep src/sim/ free of raylib headers, ensure build/tests/headless smoke check pass, and mark the task [x] in PLAN.md." \
          AGENTS.md PLAN.md || true

    # Guard 1: Reject empty/no-op runs so unimplemented tasks never advance silently
    if [ -z "$(git status --porcelain)" ]; then
        echo "ERROR: Agent made zero changes for '$SHORT_TITLE'. Stopping for human review."
        exit 1
    fi

    # Guard 2: Hard build + test + headless render verification gate
    if ! eval "$VERIFY_CMD"; then
        echo "ERROR: Task '$SHORT_TITLE' failed final verification. Reverting working tree and stopping."
        git checkout -- .
        git clean -fd
        exit 1
    fi

    # Guard 3: Ensure the worker actually checked off the task in PLAN.md
    if grep -Fq -- "- [ ] $NEXT_TASK" PLAN.md; then
        echo "ERROR: Verification passed, but '$SHORT_TITLE' was not marked [x] in PLAN.md. Stopping for human review."
        exit 1
    fi

    git add -A
    git commit -m "agent: $SHORT_TITLE"
done

echo "All tasks in PLAN.md completed cleanly on branch 'night-shift'!"
