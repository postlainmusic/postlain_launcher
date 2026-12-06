package com.postlain.launcher;

import android.app.Activity;
import android.graphics.Color;
import android.os.Bundle;
import android.view.Surface;
import android.view.SurfaceHolder;
import android.view.SurfaceView;
import android.widget.FrameLayout;
import android.widget.TextView;

/**
 * Post-bootstrap isolation canary.
 * nativeCreate is proven good on KL7. Tests Surface attach + foreground only.
 * No font upload, no frame/render loop, no input, no native destroy.
 */
public final class PostlainActivity extends Activity implements SurfaceHolder.Callback {
    private TextView status;
    private SurfaceView surface;
    private long handle;
    private boolean loaded, tested;
    private native long nativeCreate(int width, int height, boolean firstRun, int[] error);
    private native int nativeSurface(long handle, Surface surface, int width, int height, long generation);
    private native int nativeForeground(long handle);

    @Override protected void onCreate(Bundle state) {
        super.onCreate(state);
        FrameLayout root = new FrameLayout(this);
        root.setBackgroundColor(Color.BLACK);
        surface = new SurfaceView(this);
        surface.setBackgroundColor(Color.BLACK);
        surface.getHolder().addCallback(this);
        root.addView(surface, new FrameLayout.LayoutParams(-1, -1));
        status = new TextView(this);
        status.setTextColor(Color.WHITE);
        status.setBackgroundColor(0xE010141C);
        status.setTextSize(18f);
        status.setPadding(32,32,32,32);
        status.setText("POSTLAIN 1.0.9 • POST-BOOT CANARY\n\nWaiting for Surface...");
        root.addView(status, new FrameLayout.LayoutParams(-1,-2));
        setContentView(root);
        status.postDelayed(() -> {
            try {
                System.loadLibrary("postlain_product_android");
                loaded = true;
                status.setText("1/4 native library PASS\nWaiting for Surface...");
                runStagesIfReady();
            } catch (Throwable t) {
                status.setText("Native load exception: " + t);
            }
        }, 700L);
    }

    private void runStagesIfReady() {
        if (!loaded || tested || surface == null) return;
        Surface s = surface.getHolder().getSurface();
        int w = surface.getWidth(), h = surface.getHeight();
        if (s == null || !s.isValid() || w <= 0 || h <= 0) return;
        tested = true;
        status.setText("1/4 native library PASS\nCalling nativeCreate...");
        status.postDelayed(() -> {
            int[] error = new int[2];
            handle = nativeCreate(640, 360, true, error);
            if (handle == 0) {
                status.setText("nativeCreate returned failure: stage " + error[0] + " status " + error[1]);
                return;
            }
            status.setText("2/4 nativeCreate PASS\nCalling nativeSurface...");
            status.postDelayed(() -> {
                int st = nativeSurface(handle, s, 640, 360, 1L);
                if (st != 0) {
                    status.setText("nativeSurface returned status " + st);
                    return;
                }
                status.setText("3/4 nativeSurface PASS\nCalling nativeForeground...");
                status.postDelayed(() -> {
                    int fg = nativeForeground(handle);
                    if (fg != 0) {
                        status.setText("nativeForeground returned status " + fg);
                        return;
                    }
                    status.setText("POSTLAIN 1.0.9 • PASS\n\n4/4 nativeForeground PASS\nSurface attached. NO FRAME RENDERED.");
                }, 800L);
            }, 800L);
        }, 800L);
    }

    @Override public void surfaceCreated(SurfaceHolder holder) { runStagesIfReady(); }
    @Override public void surfaceChanged(SurfaceHolder holder,int format,int w,int h) { runStagesIfReady(); }
    @Override public void surfaceDestroyed(SurfaceHolder holder) {}
}
