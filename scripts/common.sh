# Sourced by the other scripts. Loads .env and resolves paths.
# shellcheck shell=bash

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"

# GAME given on the command line wins over the one in .env.
GAME_FROM_CALLER="${GAME:-}"
if [[ -f "$ROOT/.env" ]]; then
    # shellcheck source=/dev/null
    source "$ROOT/.env"
fi

# Which copy of the game the scripts work on: "gog" (Heroic, the testing copy)
# or "steam" (the playing copy). Set GAME in .env, or per command:
#   GAME=steam scripts/deploy.sh
# A copy's own *_FOLDER / *_PREFIX in .env override the defaults below.
GAME="${GAME_FROM_CALLER:-${GAME:-gog}}"
case "$GAME" in
    gog)
        SKYRIM_FOLDER="${GOG_SKYRIM_FOLDER:-$HOME/Games/Heroic/Skyrim Anniversary Edition}"
        SKYRIM_PREFIX="${GOG_SKYRIM_PREFIX:-$HOME/Games/Heroic/Prefixes/default/The Elder Scrolls V Skyrim Special Edition}"
        DOCUMENTS_NAME="Skyrim Special Edition GOG"
        ;;
    steam)
        SKYRIM_FOLDER="${STEAM_SKYRIM_FOLDER:-${SKYRIM_FOLDER:-}}"
        SKYRIM_PREFIX="${STEAM_SKYRIM_PREFIX:-${SKYRIM_PREFIX:-}}"
        if [[ -z "$SKYRIM_PREFIX" && -n "$SKYRIM_FOLDER" ]]; then
            # <library>/steamapps/common/<game>  ->  <library>/steamapps/compatdata/489830/pfx
            SKYRIM_PREFIX="$(dirname "$(dirname "$SKYRIM_FOLDER")")/compatdata/489830/pfx"
        fi
        DOCUMENTS_NAME="Skyrim Special Edition"
        ;;
    *)
        echo "GAME must be gog or steam (is: $GAME)" >&2
        exit 1
        ;;
esac
DEPLOY_DIR="${DEPLOY_DIR:-}"

SKSE_LOG_DIR="$SKYRIM_PREFIX/drive_c/users/steamuser/Documents/My Games/$DOCUMENTS_NAME/SKSE"

require_game() {
    if [[ -z "$SKYRIM_FOLDER" ]]; then
        echo "SKYRIM_FOLDER is not set. Copy .env.example to .env and fill it in." >&2
        exit 1
    fi
    if [[ ! -f "$SKYRIM_FOLDER/SkyrimSE.exe" ]]; then
        echo "No SkyrimSE.exe in: $SKYRIM_FOLDER (GAME=$GAME; is the drive mounted?)" >&2
        exit 1
    fi
}
