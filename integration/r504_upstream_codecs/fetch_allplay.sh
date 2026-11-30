#!/usr/bin/env bash
set -euo pipefail
git init upstream-allplay
git -C upstream-allplay remote add origin https://github.com/UnmetDecade/AllPlay.git
git -C upstream-allplay sparse-checkout init --no-cone
printf '%s\n' '/LICENSE' '/core/projection/carplay/iap2/wire.cpp' '/core/projection/carplay/iap2/wire.h' | git -C upstream-allplay sparse-checkout set --no-cone --stdin
git -C upstream-allplay fetch --depth 1 --filter=blob:none origin 9086b0d52c22e3cde3ff8e80872d9fba4590fb71
git -C upstream-allplay checkout --detach FETCH_HEAD
test "$(git -C upstream-allplay rev-parse HEAD)" = 9086b0d52c22e3cde3ff8e80872d9fba4590fb71
