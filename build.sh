#!/usr/bin/env bash
set -euo pipefail

# Always run relative to the repository root where this script lives
REPO_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
cd "$REPO_DIR"

RUNTIME_ID="osx-arm64"
CONFIGURATION="${1:-Release}"

echo "=== Building Rocksmith2014.NET ($CONFIGURATION / $RUNTIME_ID) ==="

if ! command -v dotnet >/dev/null 2>&1; then
  echo "Error: 'dotnet' is not installed or not in PATH."
  echo "Install it via Homebrew: brew install --cask dotnet-sdk"
  exit 1
fi

echo "Using .NET SDK: $(dotnet --version)"

# Locate the solution file
SLN_FILE="$(find . -maxdepth 2 \( -name "*.sln" -o -name "*.slnx" \) | head -n 1 || true)"

echo "Restoring NuGet packages..."
if [[ -n "$SLN_FILE" ]]; then
  dotnet restore "$SLN_FILE" -r "$RUNTIME_ID"
  echo "Building solution ($SLN_FILE)..."
  dotnet build "$SLN_FILE" -c "$CONFIGURATION" --no-restore
else
  dotnet restore -r "$RUNTIME_ID"
  echo "Building repository..."
  dotnet build -c "$CONFIGURATION" --no-restore
fi

# Publish DLCBuilder if present
DLC_BUILDER_PROJ="$(find ./samples \( -name "DLCBuilder*.fsproj" -o -name "DLCBuilder*.csproj" \) 2>/dev/null | head -n 1 || true)"

if [[ -n "$DLC_BUILDER_PROJ" ]]; then
  OUT_DIR="$REPO_DIR/artifacts/$RUNTIME_ID"
  echo "Publishing $DLC_BUILDER_PROJ to $OUT_DIR..."
  dotnet publish "$DLC_BUILDER_PROJ" \
    -c "$CONFIGURATION" \
    -r "$RUNTIME_ID" \
    --self-contained false \
    --no-restore \
    -o "$OUT_DIR"
  echo "Done. Output available at: $OUT_DIR"
else
  echo "Done."
fi

# [BEGIN Gemini4Hydrogen&catara | 2026-12-05 23:38 CET] Launch built app when --run is passed
for arg in "$@"; do
  if [ "$arg" = "--run" ]; then
    echo "Launching built app (--run)..."
    killall -9 eof 2>/dev/null || true; open "$HOME/Desktop/EOF-Cocoa.app" 2>/dev/null || "$HOME/editor-on-fire/bin/eof" &
  fi
done
# [END Gemini4Hydrogen&catara | 2026-12-05 23:38 CET]
