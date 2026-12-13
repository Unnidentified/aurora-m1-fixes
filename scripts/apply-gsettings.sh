#!/usr/bin/env bash
# Run every module's apply-gsettings.sh fragment, in module order.
# Each fragment is optional on its own; run a module fragment directly
# to skip the others. Fragments live in modules/<name>/apply-gsettings.sh.
set -euo pipefail

repo_dir="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"

find "$repo_dir/modules" -name "apply-gsettings.sh" -type f | sort | while read -r fragment; do
  echo "==> $fragment"
  bash "$fragment"
done

echo "Applied gsettings."
