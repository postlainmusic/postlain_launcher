package com.postlain.launcher;

import android.app.Activity;
import android.graphics.Color;
import android.os.Bundle;
import android.view.SurfaceHolder;
import android.view.SurfaceView;
import android.widget.FrameLayout;
import android.widget.TextView;

/**
 * Native-load isolation canary. SurfaceView is known-good on KL7.
 * Loads libpostlain_product_android.so only. No JNI method is invoked.
 */
public final class PostlainActivity extends Activity implements SurfaceHolder.Callback {
    private TextView status;
    private boolean libraryLoaded;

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
        status.setText("POSTLAIN 1.0.7 • NATIVE LOAD CANARY\n\nJava + Surface alive. Native library not loaded yet.");
        root.addView(status, new FrameLayout.LayoutParams(-1, -2));
        setContentView(root);

        status.postDelayed(() -> {
            status.setText("POSTLAIN 1.0.7 • NATIVE LOAD CANARY\n\nLoading libpostlain_product_android.so...");
            try {
                System.loadLibrary("postlain_product_android");
                libraryLoaded = true;
                status.setText("POSTLAIN 1.0.7 • NATIVE LOAD CANARY\n\nNATIVE LIBRARY LOADED OK.\nNo JNI function has been called.");
            } catch (Throwable t) {
                status.setText("POSTLAIN 1.0.7 • NATIVE LOAD FAILED\n\n" +
                        t.getClass().getName() + "\n" + String.valueOf(t.getMessage()));
            }
        }, 1500L);
    }

    @Override public void surfaceCreated(SurfaceHolder holder) {}
    @Override public void surfaceChanged(SurfaceHolder holder, int format, int width, int height) {
        if (!libraryLoaded) status.setText("POSTLAIN 1.0.7 • NATIVE LOAD CANARY\n\nSurface ALIVE: " +
                width + " x " + height + "\nNative load starts after 1.5 seconds.");
    }
    @Override public void surfaceDestroyed(SurfaceHolder holder) {}
}
