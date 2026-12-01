#!/usr/bin/env bash
set -euo pipefail
root=$(mktemp -d)
trap 'rm -rf "$root"' EXIT
mkdir -p "$root/fixture/original" "$root/outside/nested"
touch "$root/fixture/LAB_ONLY"
src="$root/fixture/original/connectivity.json"
awk 'BEGIN{for(i=1;i<216;i++)print "";print "  \"enableIap\": false,"}' > "$src"
pin=$(sha256sum "$src" | awk '{print $1}')
script=integration/mu1005_vehicle_stage/config_transaction.sh
case "$1" in
 ancestor-escape)
  ln -s "$root/outside" "$root/fixture/stage-link"
  if sh "$script" host-fixture "$src" "$root/fixture/stage-link/nested/target" "$root/fixture" "$pin"; then exit 1; fi
  test -z "$(find "$root/outside" -type f -print -quit)"
  ;;
 legitimate)
  sh "$script" host-fixture "$src" "$root/fixture/stage-good" "$root/fixture" "$pin"
  cmp "$src" "$root/fixture/stage-good/original.json"
  grep -F '"enableIap": true,' "$root/fixture/stage-good/candidate.json"
  ;;
 *) exit 2;;
esac
echo "R608_SD_BOUNDARY_PASS $1"
