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

if git show-ref --verify --quiet refs/heads/night-shift; then
    git checkout night-shift
else
    git checkout -b night-shift
fi

VERIFY_CMD="cmake --build build -j12 && ctest --test-dir build --output-on-failure && xvfb-run -a ./build/sheep_herder --headless-frames=3"

while grep -q "^- \[ \]" PLAN.md; do
    # 1. Grab the exact top-level checkbox line (for deterministic check-off)
    TASK_LINE=$(grep -m 1 "^- \[ \]" PLAN.md)
    NEXT_TASK="${TASK_LINE#- \[ \] }"
    SHORT_TITLE=$(echo "$NEXT_TASK" | sed -E 's/[[:space:]]*\(files?:.*//; s/:.*//')

    # 2. Resiliently grab the top-level line PLUS all sub-bullets/indented lines
    #    (continues across blank lines until the next top-level bullet or heading)
    TASK_BLOCK=$(awk '
        /^- \[ \]/ && !found { found=1; print; next }
        found && (/^- / || /^#/) { exit }
        found { print }
    ' PLAN.md)

    echo "=========================================="
    echo "Starting Task: $SHORT_TITLE"
    echo "=========================================="

    # 3. Extract comma-separated list inside "(file: ...)" or "(files: ...)"
    FILES_STR=$(echo "$NEXT_TASK" | sed -nE 's/.*\(files?:[[:space:]]*([^)]*)\).*/\1/p' | tr ',' ' ')
    read -ra TASK_FILES <<< "$FILES_STR"

    # Guard 0a: Ensure at least one target file was parsed from the title line
    if [ "${#TASK_FILES[@]}" -eq 0 ]; then
        echo "ERROR: No target files found in '(files: ...)' for '$SHORT_TITLE'. Stopping for human review."
        exit 1
    fi

    # Guard 0b: Warn if a referenced target file does not exist yet on disk
    for f in "${TASK_FILES[@]}"; do
        if [ ! -f "$f" ]; then
            echo "WARNING: Target file '$f' does not exist yet (Aider will create it if needed)."
        fi
    done

    # Attempt 1: Primary implementation pass (up to 3 reflections)
    aider --edit-format diff \
        --model openai/qwen4-coder \
        --yes \
        --no-auto-commits \
        --no-restore-chat-history \
        --auto-test \
        --test-cmd "bash -c 'set -o pipefail; ($VERIFY_CMD) 2>&1 | tail -n 50'" \
        --read AGENTS.md \
        --message "Read AGENTS.md. Implement ONLY this single task and all of its sub-bullets:

$TASK_BLOCK

Write real code/tests (never header-only stubs) and keep src/sim/ free of raylib headers. Do not edit PLAN.md." \
        "${TASK_FILES[@]}" || true

    # Attempt 2 (Rescue pass): If changes exist but verification still fails, run a fresh 3-reflection pass with the exact error
    if [ -n "$(git status --porcelain)" ] && ! ERR_LOG=$(eval "$VERIFY_CMD" 2>&1); then
        echo "Attempt 1 incomplete for '$SHORT_TITLE'. Launching fresh rescue pass with compiler/test output..."
        TAIL_ERR=$(echo "$ERR_LOG" | tail -n 40)

        aider --edit-format diff \
            --model openai/qwen4-coder \
            --yes \
            --no-auto-commits \
            --no-restore-chat-history \
            --auto-test \
            --test-cmd "bash -c 'set -o pipefail; ($VERIFY_CMD) 2>&1 | tail -n 50'" \
            --read AGENTS.md \
            --message "Read AGENTS.md. We are finishing this task:

$TASK_BLOCK

The code changes are partially applied, but verification failed with:
\`\`\`
$TAIL_ERR
\`\`\`
Fix the remaining compilation, linker, or test issue. If a file outside your current list is needed (such as CMakeLists.txt or a header), ask to add it. Do not edit PLAN.md." \
            "${TASK_FILES[@]}" || true
    fi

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

    # Step 3: Deterministically mark the verified top-level task [x] in PLAN.md
    TASK="$TASK_LINE" awk '
        !done && $0 == ENVIRON["TASK"] {
            sub(/^- \[ \]/, "- [x]")
            done = 1
        }
        { print }
    ' PLAN.md > PLAN.md.tmp && mv PLAN.md.tmp PLAN.md

    # Guard 3: Sanity check that PLAN.md was actually updated before committing
    if grep -Fqx -- "$TASK_LINE" PLAN.md; then
        echo "ERROR: Failed to mark '$SHORT_TITLE' as [x] in PLAN.md. Stopping for human review."
        exit 1
    fi

    git add -A
    git commit -m "agent: $SHORT_TITLE"
done

echo "All tasks in PLAN.md completed cleanly on branch 'night-shift'!"
