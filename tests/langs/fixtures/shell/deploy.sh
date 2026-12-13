#!/bin/bash
set -euo pipefail

log() {
    echo "$1"
}

function build {
    log "build"
}

function test_all() {
    log "test"
}

main() {
    build
    test_all
}

main "$@"
