#!/usr/bin/env bash
set -euo pipefail
trap 'echo -e "\nInterrupted by user (Ctrl+C). Stopping overnight.sh."; exit 130' INT

if [ -f .env ]; then
    set -a
    source .env
    set +a
fi

if [ -z "${OPENROUTER_API_KEY:-}" ]; then
    echo "ERROR: OPENROUTER_API_KEY is not set in environment or .env."
    exit 1
fi

if git show-ref --verify --quiet refs/heads/night-shift; then
    git checkout night-shift
else
    git checkout -b night-shift
fi

WORKER_MODEL="${WORKER_MODEL:-openrouter/mistralai/mistral-5-flash}"

SIM_VERIFY_CMD="cmake -B build -G Ninja && cmake --build build -j12 && ctest --test-dir build --output-on-failure"
FULL_VERIFY_CMD="$SIM_VERIFY_CMD && (test ! -x ./build/sheep_headless || ./build/sheep_headless --headless-frames=3) && xvfb-run -a ./build/sheep_herder --headless-frames=3"

while grep -q "^- \[ \]" PLAN.md; do
    TASK_LINE=$(grep -m 1 "^- \[ \]" PLAN.md)
    NEXT_TASK="${TASK_LINE#- \[ \] }"
    SHORT_TITLE=$(echo "$NEXT_TASK" | sed -E 's/[[:space:]]*\(files?:.*//; s/:.*//')

    TASK_BLOCK=$(awk '
        /^- \[ \]/ && !found { found=1; print; next }
        found && (/^- / || /^#/) { exit }
        found { print }
    ' PLAN.md)

    echo "=========================================="
    echo "Starting Task: $SHORT_TITLE"
    echo "=========================================="

    FILES_STR=$(echo "$NEXT_TASK" | sed -nE 's/.*\(files?:[[:space:]]*([^)]*)\).*/\1/p' | tr ',' ' ')
    read -ra TASK_FILES <<< "$FILES_STR"

    if [ "${#TASK_FILES[@]}" -eq 0 ]; then
        echo "ERROR: No target files found in '(files: ...)' for '$SHORT_TITLE'. Stopping for human review."
        exit 1
    fi

    for f in "${TASK_FILES[@]}"; do
        if [ ! -f "$f" ]; then
            echo "WARNING: Target file '$f' does not exist yet (Aider will create it if needed)."
        fi
    done

    VERIFY_CMD="$SIM_VERIFY_CMD"
    for f in "${TASK_FILES[@]}"; do
        if [[ "$f" == src/view_raylib/* || "$f" == src/render/* || "$f" == src/main*.cpp || "$f" == "CMakeLists.txt" ]]; then
            VERIFY_CMD="$FULL_VERIFY_CMD"
            break
        fi
    done

    for f in "${TASK_FILES[@]}"; do
        if [[ "$f" == src/view_web/* || "$f" == "src/main_web.cpp" || "$f" == "CMakeLists.txt" ]]; then
            if ! command -v emcmake >/dev/null 2>&1; then
                echo "ERROR: '$f' requires Emscripten verification, but emcmake is not on PATH. Source emsdk_env.sh first."
                exit 1
            fi
            VERIFY_CMD="$VERIFY_CMD && (test -f build-web/build.ninja || emcmake cmake -B build-web -G Ninja) && cmake --build build-web -j12"
            break
        fi
    done

    READ_ARGS=(--read AGENTS.md)
    READ_CANDIDATES=()
    for f in "${TASK_FILES[@]}"; do
        if [[ "$f" == src/view_raylib/* ]]; then
            READ_CANDIDATES+=(src/view_raylib/*.hpp src/view_raylib/*.cpp src/sim/ui_contract.hpp src/sim/tuning.hpp)
        elif [[ "$f" == src/view_web/* || "$f" == "src/main_web.cpp" ]]; then
            READ_CANDIDATES+=(src/view_web/*.cpp src/view_web/*.html src/sim/ui_contract.hpp src/sim/tuning.hpp)
        else
            READ_CANDIDATES+=(src/sim/*.hpp src/sim/*.cpp)
        fi
    done

    for src_file in "${READ_CANDIDATES[@]}"; do
        if [ -f "$src_file" ] && [[ " ${TASK_FILES[*]} " != *" $src_file "* ]] && [[ " ${READ_ARGS[*]} " != *" $src_file "* ]]; then
            READ_ARGS+=(--read "$src_file")
        fi
    done

    RC=0
    timeout --foreground 60s aider --edit-format diff \
        --model "$WORKER_MODEL" \
        --reasoning-effort low \
        --no-detect-urls \
        --yes \
        --no-auto-commits \
        --no-restore-chat-history \
        --map-tokens 1024 \
        "${READ_ARGS[@]}" \
        --message "Read AGENTS.md and the read-only headers. Implement ONLY this single task and all of its sub-bullets:

$TASK_BLOCK

Keep every file under 250 lines. Write real code/tests (never header-only stubs) and keep src/sim/ free of raylib headers. Do not edit PLAN.md." \
        "${TASK_FILES[@]}" || RC=$?

    if [ "$RC" -eq 130 ] || [ "$RC" -eq 143 ]; then
        echo "Interrupted during task. Exiting immediately."
        exit "$RC"
    fi

    # Retry once if the model returned prose with zero file edits
    if [ -z "$(git status --porcelain)" ]; then
        echo "No edits applied on first pass for '$SHORT_TITLE'. Nudging worker to emit diff block..."
        RC=0
        timeout --foreground 60s aider --edit-format diff \
            --model "$WORKER_MODEL" \
            --reasoning-effort low \
            --no-detect-urls \
            --yes \
            --no-auto-commits \
            --no-restore-chat-history \
            --map-tokens 512 \
            "${READ_ARGS[@]}" \
            --message "You described the changes in prose without emitting a SEARCH/REPLACE block. Output the exact SEARCH/REPLACE diff blocks now to implement:

$TASK_BLOCK

Do not edit PLAN.md." \
            "${TASK_FILES[@]}" || RC=$?

        if [ "$RC" -eq 130 ] || [ "$RC" -eq 143 ]; then
            echo "Interrupted during nudge pass. Exiting immediately."
            exit "$RC"
        fi
    fi

    # Guard 1: Reject empty/no-op runs
    if [ -z "$(git status --porcelain)" ]; then
        echo "ERROR: Agent made zero changes for '$SHORT_TITLE'. Stopping for human review."
        exit 1
    fi

    # Guard 1b: Reject empty (0-byte) target files from interrupted streams
    for f in "${TASK_FILES[@]}"; do
        if [ -f "$f" ] && [ ! -s "$f" ]; then
            echo "ERROR: Target file '$f' is empty (0 bytes). Reverting and stopping."
            git checkout -- .
            git clean -fd
            exit 1
        fi
    done

    # Guard 2: Hard build + test (+ headless render) verification gate
    if ! ERR_LOG=$(eval "$VERIFY_CMD" 2>&1); then
        echo "$ERR_LOG" | tail -n 50
        echo "ERROR: Task '$SHORT_TITLE' failed verification. Reverting working tree and stopping."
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

    if grep -Fqx -- "$TASK_LINE" PLAN.md; then
        echo "ERROR: Failed to mark '$SHORT_TITLE' as [x] in PLAN.md. Stopping for human review."
        exit 1
    fi

    git add -A
    git commit -m "agent: $SHORT_TITLE"
done

echo "All tasks in PLAN.md completed cleanly on branch 'night-shift'!"
