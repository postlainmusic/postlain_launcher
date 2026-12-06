package com.postlain.launcher;

import android.app.Activity;
import android.graphics.Color;
import android.os.Bundle;
import android.view.SurfaceHolder;
import android.view.SurfaceView;
import android.widget.FrameLayout;
import android.widget.TextView;

/**
 * Surface isolation canary. No JNI/native library, no Choreographer,
 * no fullscreen/insets manipulation, no HOME role.
 */
public final class PostlainActivity extends Activity implements SurfaceHolder.Callback {
    private TextView status;

    @Override protected void onCreate(Bundle state) {
        super.onCreate(state);
        FrameLayout root = new FrameLayout(this);
        root.setBackgroundColor(Color.rgb(5, 7, 11));

        SurfaceView surface = new SurfaceView(this);
        surface.setBackgroundColor(Color.BLACK);
        surface.getHolder().addCallback(this);
        root.addView(surface, new FrameLayout.LayoutParams(-1, -1));

        status = new TextView(this);
        status.setTextColor(Color.WHITE);
        status.setBackgroundColor(0xCC10141C);
        status.setTextSize(18f);
        status.setPadding(32, 32, 32, 32);
        status.setText("POSTLAIN 1.0.6 • SURFACE CANARY\n\nActivity alive. Waiting for Surface...");
        root.addView(status, new FrameLayout.LayoutParams(-1, -2));
        setContentView(root);
    }

    @Override public void surfaceCreated(SurfaceHolder holder) {
        status.setText("POSTLAIN 1.0.6 • SURFACE CANARY\n\nSurfaceView CREATED and app is alive.\nNative engine is still disabled.");
    }

    @Override public void surfaceChanged(SurfaceHolder holder, int format, int width, int height) {
        status.setText("POSTLAIN 1.0.6 • SURFACE CANARY\n\nSurfaceView ALIVE: " + width + " x " + height +
                "\nNative engine is still disabled.");
    }

    @Override public void surfaceDestroyed(SurfaceHolder holder) {
        if (status != null) status.setText("POSTLAIN 1.0.6 • Surface destroyed");
    }
}
