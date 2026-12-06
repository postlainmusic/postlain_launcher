package com.postlain.launcher;

import android.app.Activity;
import android.graphics.Color;
import android.os.Bundle;
import android.view.Gravity;
import android.widget.TextView;

/**
 * nativeCreate isolation canary. Native library load is already proven good.
 * No Surface attach, render, font, foreground, input, or shutdown call.
 */
public final class PostlainActivity extends Activity {
    private TextView status;
    private native long nativeCreate(int width, int height, boolean firstRun, int[] error);

    @Override protected void onCreate(Bundle state) {
        super.onCreate(state);
        status = new TextView(this);
        status.setBackgroundColor(Color.rgb(5, 7, 11));
        status.setTextColor(Color.WHITE);
        status.setTextSize(18f);
        status.setGravity(Gravity.CENTER);
        status.setPadding(32, 32, 32, 32);
        status.setText("POSTLAIN 1.0.8 • nativeCreate CANARY\n\nJava host alive. Loading library...");
        setContentView(status);

        status.postDelayed(() -> {
            try {
                System.loadLibrary("postlain_product_android");
                status.setText("POSTLAIN 1.0.8 • nativeCreate CANARY\n\nLibrary loaded. Calling nativeCreate...");
                status.postDelayed(() -> {
                    int[] error = new int[2];
                    long handle = nativeCreate(640, 360, true, error);
                    if (handle != 0) {
                        status.setText("POSTLAIN 1.0.8 • nativeCreate PASS\n\nAll bootstrap stages 1–7 completed.\nHandle created. Surface/render NOT started.");
                    } else {
                        status.setText("POSTLAIN 1.0.8 • nativeCreate RETURNED FAILURE\n\nStage: " +
                                error[0] + "\nStatus: " + error[1]);
                    }
                }, 1000L);
            } catch (Throwable t) {
                status.setText("POSTLAIN 1.0.8 • JAVA/JNI EXCEPTION\n\n" +
                        t.getClass().getName() + "\n" + String.valueOf(t.getMessage()));
            }
        }, 1000L);
    }
}
