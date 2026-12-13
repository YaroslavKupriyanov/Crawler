#!/bin/zsh
# Builds the crawler from scratch, signs it with the Developer ID, notarizes the archive and prints its checksum.
# Notarization uses NOTARY_PROFILE when it is set, otherwise the App Store Connect API key from
# ~/.appstoreconnect, otherwise the crawler-notary keychain profile.
set -euo pipefail

ROOT=${0:A:h:h}
IDENTITY=${SIGN_IDENTITY:-"Developer ID Application: Yaroslav Kupriyanov (62XGY8QWW9)"}
DEFAULT_PROFILE=crawler-notary
ASC_DIR="$HOME/.appstoreconnect"
ASC_CONFIG="$ASC_DIR/config.json"
BUILD="$ROOT/build-release"
OUT="$BUILD/dist"
ARCHIVE="$OUT/crawler-macos-arm64.zip"
# The oldest macOS on Apple Silicon, so the binary runs on every M-series Mac, not only on the build machine's macOS.
MIN_MACOS=11.0
typeset -a NOTARY_AUTH_ARGS

fill_api_key_args() {
    local key_id issuer key_path
    key_id=$(plutil -extract key_id raw -o - "$ASC_CONFIG")
    issuer=$(plutil -extract issuer_id raw -o - "$ASC_CONFIG")
    key_path="$ASC_DIR/private_keys/AuthKey_$key_id.p8"

    if [[ -z "$key_id" || -z "$issuer" || ! -f "$key_path" ]]; then
        print -u2 "No usable App Store Connect API key in $ASC_DIR"

        exit 1
    fi

    NOTARY_AUTH_ARGS=(--key "$key_path" --key-id "$key_id" --issuer "$issuer")
}

fill_notary_auth_args() {
    if [[ -n "${NOTARY_PROFILE:-}" ]]; then
        NOTARY_AUTH_ARGS=(--keychain-profile "$NOTARY_PROFILE")
    elif [[ -f "$ASC_CONFIG" ]]; then
        fill_api_key_args
    else
        NOTARY_AUTH_ARGS=(--keychain-profile "$DEFAULT_PROFILE")
    fi
}

fill_notary_auth_args

rm -rf "$BUILD"
cmake -S "$ROOT" -B "$BUILD" \
    -DCMAKE_BUILD_TYPE=Release \
    -DCRAWLER_PORTABLE_ARM64=ON \
    -DCMAKE_OSX_DEPLOYMENT_TARGET="$MIN_MACOS"
cmake --build "$BUILD" -j
ctest --test-dir "$BUILD" --output-on-failure

mkdir -p "$OUT"
cp "$BUILD/crawler" "$OUT/crawler"
xattr -c "$OUT/crawler"
codesign --force --options runtime --timestamp --sign "$IDENTITY" "$OUT/crawler"
codesign --verify --strict --verbose=2 "$OUT/crawler"

ditto -c -k --norsrc --noextattr --noacl "$OUT/crawler" "$ARCHIVE"
xcrun notarytool submit "$ARCHIVE" "${NOTARY_AUTH_ARGS[@]}" --wait

shasum -a 256 "$ARCHIVE"
