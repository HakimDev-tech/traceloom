#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
ANDROID_DIR="$ROOT/android-project"
SDL_DIR="$ANDROID_DIR/app/jni/SDL"
SDL_PIN="f00dc919ca35b9756316e86c4777392de442f9b2"
GRADLE_VERSION="8.9"
GRADLE_SHA256="d725d707bfabd4dfdc958c624003b3c80accc03f7037b5122c4b1d0ef15cecab"
GRADLE_DIR="$ROOT/.tools/gradle-$GRADLE_VERSION"

if [[ -z "${ANDROID_HOME:-}" && -z "${ANDROID_SDK_ROOT:-}" ]]; then
    echo "Set ANDROID_HOME or ANDROID_SDK_ROOT to an Android SDK installation." >&2
    exit 2
fi
SDK="${ANDROID_HOME:-$ANDROID_SDK_ROOT}"
export ANDROID_HOME="$SDK"
export ANDROID_SDK_ROOT="$SDK"

SDKMANAGER="$(find "$SDK/cmdline-tools" -maxdepth 5 -type f -name sdkmanager 2>/dev/null | sort | tail -n 1)"
if [[ -z "$SDKMANAGER" ]]; then
    echo "sdkmanager was not found under $SDK/cmdline-tools." >&2
    exit 2
fi
yes | "$SDKMANAGER" --licenses >/dev/null || true
"$SDKMANAGER" --install "platforms;android-35" "build-tools;35.0.0" "ndk;28.2.13676358" "cmake;3.31.6"

if [[ ! -d "$SDL_DIR/.git" ]]; then
    mkdir -p "$SDL_DIR"
    git -C "$SDL_DIR" init
    git -C "$SDL_DIR" remote add origin https://github.com/libsdl-org/SDL.git
fi
git -C "$SDL_DIR" fetch --depth 1 origin "$SDL_PIN"
git -C "$SDL_DIR" checkout --detach FETCH_HEAD

if [[ ! -x "$GRADLE_DIR/bin/gradle" ]]; then
    mkdir -p "$ROOT/.tools"
    archive="$ROOT/.tools/gradle-$GRADLE_VERSION-bin.zip"
    curl --fail --location --retry 3 "https://services.gradle.org/distributions/gradle-$GRADLE_VERSION-bin.zip" --output "$archive"
    echo "$GRADLE_SHA256  $archive" | sha256sum --check
    unzip -q -o "$archive" -d "$ROOT/.tools"
fi

cd "$ANDROID_DIR"
"$GRADLE_DIR/bin/gradle" --no-daemon --stacktrace assembleRelease
