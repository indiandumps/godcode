#!/usr/bin/env bash
# GODCODE Android build — manual aapt2/javac/d8/zipalign/apksigner, no Gradle.
# Required env: JAVA_HOME, ANDROID_SDK, KEYSTORE, KEYSTORE_PASS, KEY_ALIAS
# (KEY_PASS defaults to KEYSTORE_PASS). Never commit a keystore or passwords.
set -euo pipefail
cd "$(dirname "$0")"
: "${JAVA_HOME:?set JAVA_HOME to a JDK 17 install}"
: "${ANDROID_SDK:?set ANDROID_SDK to your Android SDK}"
: "${KEYSTORE:?set KEYSTORE to your signing keystore path}"
: "${KEYSTORE_PASS:?set KEYSTORE_PASS}"
: "${KEY_ALIAS:?set KEY_ALIAS}"
KEY_PASS="${KEY_PASS:-$KEYSTORE_PASS}"

export PATH="$JAVA_HOME/bin:$PATH"
BT="$ANDROID_SDK/build-tools/35.0.0"
ANDROID_JAR="$ANDROID_SDK/platforms/android-35/android.jar"
APP=app
OUT=build
mkdir -p "$OUT/classes" "$OUT/dex" dist
rm -rf "$OUT/res.zip" "$OUT/unsigned.apk" "$OUT/aligned.apk" "$OUT/classes" "$OUT/dex"
mkdir -p "$OUT/classes" "$OUT/dex"

"$BT/aapt2" compile --dir "$APP/res" -o "$OUT/res.zip"
"$BT/aapt2" link -o "$OUT/unsigned.apk" \
  -I "$ANDROID_JAR" \
  --manifest "$APP/AndroidManifest.xml" \
  -A "$APP/assets" \
  --version-code 1 --version-name 1.0 \
  "$OUT/res.zip"

javac -source 17 -target 17 -cp "$ANDROID_JAR" -d "$OUT/classes" \
  "$APP/src/com/godcode/universe/MainActivity.java"

"$BT/d8" --lib "$ANDROID_JAR" --min-api 26 --output "$OUT/dex" \
  $(find "$OUT/classes" -name '*.class')

(cd "$OUT/dex" && zip -q ../unsigned.apk classes.dex)
"$BT/zipalign" -f -p 4 "$OUT/unsigned.apk" "$OUT/aligned.apk"

"$BT/apksigner" sign --ks "$KEYSTORE" --ks-pass "pass:$KEYSTORE_PASS" \
  --key-pass "pass:$KEY_PASS" --ks-key-alias "$KEY_ALIAS" \
  --out dist/GODCODE.apk "$OUT/aligned.apk"

"$BT/apksigner" verify dist/GODCODE.apk
ls -lh dist/GODCODE.apk
