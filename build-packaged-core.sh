#!/usr/bin/env bash
set -euo pipefail
root=$(cd -- "$(dirname -- "$0")" && pwd)
target=${1:?Specify a target}
payloads="$root/payloads/$target"
exec "$root/build.sh" "$target" "$payloads/sy3" "$payloads/s35" "$payloads/sy4"
