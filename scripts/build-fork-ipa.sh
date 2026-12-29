#!/usr/bin/env bash
# Local equivalent of the device steps in padmint.json for a fork checkout.
set -euo pipefail
cd "$(dirname "$0")/.."
output="${1:-$HOME/Downloads/GalaxyPad-QoL-$(git rev-parse --short HEAD).ipa}"
if [[ $# -gt 1 || "$output" != /*.ipa || -e "$output" ]]; then
  echo "Pass an unused absolute output path ending in .ipa" >&2
  exit 2
fi
export GALAXYPAD_IOS_SDK=iphoneos GALAXYPAD_BUILD_JOBS="${GALAXYPAD_BUILD_JOBS:-8}"
bash scripts/bootstrap-dependencies.sh
bash scripts/build-ios-simulator-core.sh
bash scripts/build-ios-engine.sh
bash scripts/build-ios-simulator-app.sh
bash scripts/package-padmint-ipa.sh "$output"
