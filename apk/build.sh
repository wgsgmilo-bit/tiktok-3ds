#!/bin/sh
# Builds TikTok3DS-cast.apk without Gradle.
# Needs: JDK 17, Android SDK build-tools 34.0.0, platform android-34.
#   export ANDROID=/path/to/sdk
#   export JAVA_HOME=/path/to/jdk
#   sh apk/build.sh
set -e
: "${ANDROID:?set ANDROID to the sdk folder}"
BT=$ANDROID/build-tools/34.0.0
PLAT=$ANDROID/platforms/android-34/android.jar
cd "$(dirname "$0")"
OUT=${OUT:-/tmp/apkbuild}
rm -rf "$OUT"
mkdir -p "$OUT/classes"

"$BT/aapt2" compile --dir res -o "$OUT/res.zip"

"$BT/aapt2" link -o "$OUT/base.apk" -I "$PLAT" \
    --manifest AndroidManifest.xml \
    --min-sdk-version 21 --target-sdk-version 34 \
    --version-code 3 --version-name 1.2 \
    "$OUT/res.zip"

javac -source 8 -target 8 -bootclasspath "$PLAT" -d "$OUT/classes" \
    src/com/wsgmilo/tiktok3dscast/MainActivity.java

# every class file, also MainActivity$1 and the other inner classes
"$BT/d8" --lib "$PLAT" --release --output "$OUT" \
    $(find "$OUT/classes" -name '*.class')

( cd "$OUT" && zip -q -j base.apk classes.dex )

"$BT/zipalign" -f 4 "$OUT/base.apk" "$OUT/aligned.apk"

if [ ! -f "$OUT/debug.keystore" ]; then
    keytool -genkeypair -keystore "$OUT/debug.keystore" -alias key \
        -storepass android -keypass android \
        -dname "CN=WSGMilo, O=TikTok3DS, C=US" \
        -keyalg RSA -keysize 2048 -validity 10000
fi

"$BT/apksigner" sign --ks "$OUT/debug.keystore" --ks-pass pass:android \
    --key-pass pass:android --out "$OUT/TikTok3DS-cast.apk" "$OUT/aligned.apk"

"$BT/apksigner" verify "$OUT/TikTok3DS-cast.apk"
echo "built $OUT/TikTok3DS-cast.apk"
