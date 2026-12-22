#!/usr/bin/env bash
# Create a separate checkout for reviewing a future system3-sdl2 update.
set -euo pipefail
root=$(cd "$(dirname "$0")" && pwd)
upstream=${1:?provide local system3-sdl2 Git repository}
revision=${2:?provide upstream commit}
output=${3:?provide a new output directory}
if [[ -e "$output" ]]; then
    echo "Output already exists: $output" >&2
    exit 1
fi
git clone --no-hardlinks --no-checkout "$upstream" "$output"
git -C "$output" checkout --detach "$revision"
for patch in "$root"/patches/0*.patch; do
    if ! git -C "$output" apply --3way --index "$patch"; then
        echo "Resolve conflicts in $output before continuing with the next patch." >&2
        exit 1
    fi
done
echo "Review staged changes in $output. Build and test before importing src/."
