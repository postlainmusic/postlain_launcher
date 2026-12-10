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
