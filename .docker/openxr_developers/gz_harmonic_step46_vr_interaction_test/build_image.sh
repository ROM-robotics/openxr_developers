#!/usr/bin/env bash
# Build romrobotics/openxr_developers:gz_harmonic_step46_vr_interaction_test (context = repo root)
set -euo pipefail
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO_ROOT="$(cd "$HERE/../../.." && pwd)"
IMAGE="${IMAGE:-romrobotics/openxr_developers:gz_harmonic_step46_vr_interaction_test}"

DOCKER_BUILDKIT=1 docker build \
    -f "$HERE/Dockerfile" \
    --build-arg USER_UID="$(id -u)" --build-arg USER_GID="$(id -g)" \
    -t "$IMAGE" "$@" "$REPO_ROOT"
