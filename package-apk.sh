#!/bin/sh
# Wraps a built libsurvivor.so in a debug-signed APK.
# usage: tools/package-apk.sh path/to/libsurvivor.so out.apk
# Needs aapt2, zipalign, apksigner, keytool, zip, and ANDROID_JAR.
set -eu
lib=$1
out=$2
root=$(cd "$(dirname "$0")/.." && pwd)
: "${ANDROID_JAR:?set ANDROID_JAR to a platform android.jar}"
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
mkdir -p "$work/lib/arm64-v8a"
cp "$lib" "$work/lib/arm64-v8a/libsurvivor.so"
aapt2 link -o "$work/base.apk" -I "$ANDROID_JAR" --manifest "$root/android/AndroidManifest.xml"
(cd "$work" && zip -q -r base.apk lib)
zipalign -f -p 4 "$work/base.apk" "$work/aligned.apk"
key=${KEYSTORE:-"$root/android/debug.keystore"}
[ -f "$key" ] || keytool -genkeypair -keystore "$key" -storepass android -keypass android \
    -alias debug -keyalg RSA -keysize 2048 -validity 10000 -dname "CN=Android Debug"
apksigner sign --ks "$key" --ks-pass pass:android --out "$out" "$work/aligned.apk"
apksigner verify "$out"
