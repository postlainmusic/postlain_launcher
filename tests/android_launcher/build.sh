#!/usr/bin/env bash
set -eu
root="$(cd "$(dirname "$0")" && pwd)"
bt="$1/build-tools/35.0.0"
api="$1/platforms/android-35/android.jar"
out="$(mktemp -d)"
cd "$out"
mkdir classes
javac -source 8 -target 8 -classpath "$api" -d classes "$root/LauncherJourney.java"
"$bt/d8" --min-api 26 --lib "$api" --output . classes/com/postlain/qualification/*.class
"$bt/aapt2" link -I "$api" --manifest "$root/AndroidManifest.xml" -o probe.apk
zip -q probe.apk classes.dex
"$bt/zipalign" -f 4 probe.apk aligned.apk
"$bt/apksigner" sign --ks /tmp/foundation-test.jks --ks-key-alias foundation --ks-pass pass:postlain --key-pass pass:postlain --out /tmp/journey.apk aligned.apk
