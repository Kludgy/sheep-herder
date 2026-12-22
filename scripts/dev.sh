#!/usr/bin/env bash
set -euo pipefail

CMD="${1:-help}"

build_native() {
    cmake -B build -G Ninja
    cmake --build build -j12
}

build_web() {
    if ! command -v emcmake >/dev/null 2>&1; then
        echo "ERROR: emcmake not found. Source your emsdk_env.sh first."
        exit 1
    fi
    rm -f build-web/*.html
    emcmake cmake -B build-web -G Ninja
    cmake --build build-web -j12
}

case "$CMD" in
    test)
        build_native
        ctest --test-dir build --output-on-failure
        ./build/sheep_headless --headless-frames=60
        if command -v xvfb-run >/dev/null 2>&1; then
            xvfb-run -a ./build/sheep_herder --headless-frames=3
        fi
        ;;
    native)
        build_native
        ./build/sheep_herder
        ;;
    web)
        build_web
        HTML_FILE=$(ls build-web/*.html 2>/dev/null | head -n 1 | xargs -r basename)
        echo "Serving at: http://localhost:8000/${HTML_FILE}"
        echo "(LAN/Mobile: http://$(hostname -I | awk '{print $1}'):8000/${HTML_FILE})"
        python3 -m http.server 8000 --bind 0.0.0.0 --directory build-web
        ;;
    all)
        "$0" test
        build_web
        echo "Native tests and WebAssembly build both succeeded."
        ;;
    *)
        echo "Usage: ./scripts/dev.sh {test|native|web|all}"
        exit 1
        ;;
esac
