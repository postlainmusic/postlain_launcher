package com.postlain.launcher;

import android.app.Activity;
import android.graphics.Color;
import android.os.Bundle;
import android.view.Gravity;
import android.widget.TextView;

/**
 * Pure Android host canary. No SurfaceView, JNI, native library, Choreographer,
 * fullscreen/insets manipulation, persistence, controller or framework code.
 */
public final class PostlainActivity extends Activity {
    @Override protected void onCreate(Bundle state) {
        super.onCreate(state);
        TextView view = new TextView(this);
        view.setBackgroundColor(Color.rgb(5, 7, 11));
        view.setTextColor(Color.WHITE);
        view.setTextSize(18f);
        view.setGravity(Gravity.CENTER);
        view.setPadding(32, 32, 32, 32);
        view.setText("POSTLAIN 1.0.5 • PURE ANDROID CANARY\n\n" +
                "Activity is alive on this device.\n" +
                "No native code. No SurfaceView. No launcher HOME role.");
        setContentView(view);
    }
}
