# Production shrink rules
# JNI entry points are resolved by name from libpostlain_product_android.
-keepclasseswithmembernames class com.postlain.launcher.** {
    native <methods>;
}

# Android instantiates these components from the manifest.
-keep class com.postlain.launcher.PostlainActivity { *; }
-keep class com.postlain.launcher.ApkInstallReceiver { *; }

# Keep generic signatures/annotations required by AndroidX, Credential Manager,
# CameraX and ML Kit integrations while allowing unused implementation code to shrink.
-keepattributes Signature,*Annotation*,InnerClasses,EnclosingMethod

# ReleaseCatalogTrust instantiates the bundled EdDSA provider dynamically on Android
# versions whose JCA does not expose Ed25519. R8 cannot infer provider class names.
-keep class net.i2p.crypto.eddsa.** { *; }
-dontwarn net.i2p.crypto.eddsa.**

# The isolated release journey verifies the menu on the minified APK.
-keepclassmembers class com.postlain.launcher.Studio {
    android.app.AlertDialog menu;
}
-keep class com.postlain.launcher.OverlayWindowService {
    public static boolean isRunning();
}
-keep class com.postlain.launcher.OverlayCaptureService { *; }
-keep class com.postlain.launcher.PostlainNotificationListener { *; }
