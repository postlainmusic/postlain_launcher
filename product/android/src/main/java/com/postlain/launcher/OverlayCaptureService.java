package com.postlain.launcher;

import android.app.Notification;
import android.app.NotificationChannel;
import android.app.NotificationManager;
import android.app.Service;
import android.content.Context;
import android.content.Intent;
import android.content.pm.ServiceInfo;
import android.graphics.Bitmap;
import android.graphics.PixelFormat;
import android.graphics.Rect;
import android.hardware.display.DisplayManager;
import android.hardware.display.VirtualDisplay;
import android.media.Image;
import android.media.ImageReader;
import android.media.projection.MediaProjection;
import android.media.projection.MediaProjectionManager;
import android.os.Build;
import android.os.Environment;
import android.os.Handler;
import android.os.IBinder;
import android.os.Looper;
import android.util.DisplayMetrics;
import android.view.WindowManager;
import android.view.WindowMetrics;
import java.io.File;
import java.io.FileOutputStream;
import java.nio.ByteBuffer;

/**
 * Single-shot foreground MediaProjection capture service triggered explicitly by the
 * Gaming Overlay `capture` action. Stops immediately after saving the screenshot.
 */
public final class OverlayCaptureService extends Service {
    static final String ACTION_CAPTURE = "com.postlain.launcher.ACTION_OVERLAY_CAPTURE";
    static final String ACTION_CAPTURE_SAVED = "com.postlain.launcher.ACTION_OVERLAY_CAPTURE_SAVED";
    static final String EXTRA_RESULT_CODE = "result_code";
    static final String EXTRA_RESULT_DATA = "result_data";
    static final String EXTRA_SAVED_PATH = "saved_path";
    static final String CHANNEL_ID = "postlain_capture";
    private static final int NOTIFICATION_ID = 7401;

    private final Handler handler = new Handler(Looper.getMainLooper());
    private final Runnable timeoutRunnable = this::stopCleanly;
    private MediaProjection projection;
    private MediaProjection.Callback projectionCallback;
    private VirtualDisplay virtualDisplay;
    private ImageReader reader;
    private boolean finished;

    static void startSingleShot(Context ctx, int resultCode, Intent data) {
        Intent i = new Intent(ctx, OverlayCaptureService.class);
        i.setAction(ACTION_CAPTURE);
        i.putExtra(EXTRA_RESULT_CODE, resultCode);
        i.putExtra(EXTRA_RESULT_DATA, data);
        if (Build.VERSION.SDK_INT >= 26) ctx.startForegroundService(i);
        else ctx.startService(i);
    }

    @Override public IBinder onBind(Intent intent) { return null; }

    @Override public int onStartCommand(Intent intent, int flags, int startId) {
        ensureNotificationChannel();
        Notification n = buildNotification();
        if (Build.VERSION.SDK_INT >= 29) {
            startForeground(NOTIFICATION_ID, n, ServiceInfo.FOREGROUND_SERVICE_TYPE_MEDIA_PROJECTION);
        } else {
            startForeground(NOTIFICATION_ID, n);
        }
        if (intent == null || !ACTION_CAPTURE.equals(intent.getAction())) {
            stopCleanly();
            return START_NOT_STICKY;
        }
        int code = intent.getIntExtra(EXTRA_RESULT_CODE, 0);
        Intent data = Build.VERSION.SDK_INT >= 33
            ? intent.getParcelableExtra(EXTRA_RESULT_DATA, Intent.class)
            : intent.getParcelableExtra(EXTRA_RESULT_DATA);
        MediaProjectionManager mgr = (MediaProjectionManager) getSystemService(MEDIA_PROJECTION_SERVICE);
        if (mgr == null || data == null || code == 0) {
            stopCleanly();
            return START_NOT_STICKY;
        }
        try {
            projection = mgr.getMediaProjection(code, data);
            if (projection == null) {
                stopCleanly();
                return START_NOT_STICKY;
            }
            // Android 14+ (API 34) requires registering a callback before createVirtualDisplay().
            projectionCallback = new MediaProjection.Callback() {
                @Override public void onStop() {
                    stopCleanly();
                }
            };
            projection.registerCallback(projectionCallback, handler);

            int w;
            int h;
            int densityDpi = getResources().getDisplayMetrics().densityDpi;
            WindowManager wm = (WindowManager) getSystemService(WINDOW_SERVICE);
            if (wm != null && Build.VERSION.SDK_INT >= 30) {
                WindowMetrics metrics = wm.getMaximumWindowMetrics();
                Rect bounds = metrics.getBounds();
                w = Math.max(1, bounds.width());
                h = Math.max(1, bounds.height());
            } else {
                DisplayMetrics dm = new DisplayMetrics();
                if (wm != null) wm.getDefaultDisplay().getRealMetrics(dm);
                w = Math.max(1, dm.widthPixels);
                h = Math.max(1, dm.heightPixels);
                if (dm.densityDpi > 0) densityDpi = dm.densityDpi;
            }
            reader = ImageReader.newInstance(w, h, PixelFormat.RGBA_8888, 2);
            reader.setOnImageAvailableListener(ir -> captureOnce(ir, w, h), handler);
            virtualDisplay = projection.createVirtualDisplay(
                "POSTLAIN_CAPTURE",
                w, h, Math.max(1, densityDpi),
                DisplayManager.VIRTUAL_DISPLAY_FLAG_AUTO_MIRROR,
                reader.getSurface(), null, handler
            );
            handler.postDelayed(timeoutRunnable, 2500L);
        } catch (RuntimeException ignored) {
            stopCleanly();
        }
        return START_NOT_STICKY;
    }

    private void captureOnce(ImageReader ir, int w, int h) {
        if (finished) return;
        try (Image img = ir.acquireLatestImage()) {
            if (img == null) return;
            finished = true;
            Image.Plane plane = img.getPlanes()[0];
            ByteBuffer buffer = plane.getBuffer();
            int pixelStride = plane.getPixelStride();
            int rowStride = plane.getRowStride();
            if (pixelStride <= 0) {
                stopCleanly();
                return;
            }
            int rowPadding = rowStride - pixelStride * w;
            int paddedWidth = w + Math.max(0, rowPadding / pixelStride);
            Bitmap raw = Bitmap.createBitmap(paddedWidth, h, Bitmap.Config.ARGB_8888);
            raw.copyPixelsFromBuffer(buffer);
            Bitmap cropped = Bitmap.createBitmap(raw, 0, 0, w, h);
            raw.recycle();
            File saved = saveBitmap(cropped);
            cropped.recycle();
            if (saved != null) {
                Intent done = new Intent(ACTION_CAPTURE_SAVED);
                done.setPackage(getPackageName());
                done.putExtra(EXTRA_SAVED_PATH, saved.getAbsolutePath());
                sendBroadcast(done);
            }
            stopCleanly();
        } catch (RuntimeException ignored) {
            stopCleanly();
        }
    }

    private File saveBitmap(Bitmap bmp) {
        File root = new File(Environment.getExternalStorageDirectory(), "POSTLAIN_LAUNCHER/launcherdata/Screenshots");
        if (!root.exists() && !root.mkdirs()) {
            root = new File(getFilesDir(), "screenshots");
            root.mkdirs();
        }
        File out = new File(root, "postlain_" + System.currentTimeMillis() + ".png");
        try (FileOutputStream fos = new FileOutputStream(out)) {
            bmp.compress(Bitmap.CompressFormat.PNG, 95, fos);
            return out;
        } catch (Exception ignored) {
            return null;
        }
    }

    private synchronized void stopCleanly() {
        finished = true;
        handler.removeCallbacks(timeoutRunnable);
        if (virtualDisplay != null) { virtualDisplay.release(); virtualDisplay = null; }
        if (reader != null) { reader.close(); reader = null; }
        if (projection != null) {
            if (projectionCallback != null) {
                try { projection.unregisterCallback(projectionCallback); } catch (RuntimeException ignored) {}
                projectionCallback = null;
            }
            try { projection.stop(); } catch (RuntimeException ignored) {}
            projection = null;
        }
        stopForeground(STOP_FOREGROUND_REMOVE);
        stopSelf();
    }

    private void ensureNotificationChannel() {
        if (Build.VERSION.SDK_INT < 26) return;
        NotificationManager nm = (NotificationManager) getSystemService(NOTIFICATION_SERVICE);
        if (nm == null) return;
        NotificationChannel ch = new NotificationChannel(CHANNEL_ID, "POSTLAIN Capture", NotificationManager.IMPORTANCE_LOW);
        nm.createNotificationChannel(ch);
    }

    private Notification buildNotification() {
        Notification.Builder b = Build.VERSION.SDK_INT >= 26
            ? new Notification.Builder(this, CHANNEL_ID)
            : new Notification.Builder(this);
        return b.setContentTitle("POSTLAIN").setContentText("Capturing screen")
            .setSmallIcon(R.drawable.postlain_appicon).setOngoing(true).build();
    }

    @Override public void onDestroy() {
        stopCleanly();
        super.onDestroy();
    }
}
