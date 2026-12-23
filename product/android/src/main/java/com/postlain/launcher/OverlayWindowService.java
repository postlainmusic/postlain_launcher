package com.postlain.launcher;

import android.app.ActivityManager;
import android.app.NotificationManager;
import android.app.Service;
import android.content.BroadcastReceiver;
import android.content.Context;
import android.content.Intent;
import android.content.IntentFilter;
import android.graphics.Canvas;
import android.graphics.Paint;
import android.graphics.PixelFormat;
import android.graphics.RectF;
import android.graphics.Typeface;
import android.media.AudioManager;
import android.net.Uri;
import android.os.BatteryManager;
import android.os.Build;
import android.os.Handler;
import android.os.IBinder;
import android.os.Looper;
import android.os.PowerManager;
import android.provider.Settings;
import android.util.DisplayMetrics;
import android.view.Choreographer;
import android.view.Gravity;
import android.view.MotionEvent;
import android.view.View;
import android.view.WindowManager;
import java.io.File;

/**
 * Legal TYPE_APPLICATION_OVERLAY Gaming Overlay service.
 * Never pauses the underlying game by default. Uses only public Android APIs:
 * - AudioManager for volume/mute
 * - Settings.System for brightness (when WRITE_SETTINGS granted)
 * - NotificationManager for Do Not Disturb (when ACCESS_NOTIFICATION_POLICY granted)
 * - BatteryManager, PowerManager thermal status (API 29+), ActivityManager.MemoryInfo,
 *   and Choreographer for live telemetry sampling.
 */
public final class OverlayWindowService extends Service
    implements OverlayRibbonView.Listener,
               OverlayRibbonView.QuickControlListener,
               PostlainNotificationListener.Listener {

    static final String ACTION_SHOW_RIBBON = "com.postlain.launcher.ACTION_OVERLAY_SHOW";
    static final String ACTION_DISMISS_RIBBON = "com.postlain.launcher.ACTION_OVERLAY_DISMISS";
    static final String ACTION_TOGGLE_RIBBON = "com.postlain.launcher.ACTION_OVERLAY_TOGGLE";
    static final String ACTION_CAPTURE_REQUEST = "com.postlain.launcher.ACTION_OVERLAY_CAPTURE_REQUEST";

    private static final long TELEMETRY_INTERVAL_MS = 1500L;
    private static final long TELEMETRY_IDLE_INTERVAL_MS = 4000L;
    private static final long STATUS_CLEAR_MS = 2600L;
    private static final int MIN_BRIGHTNESS = 12;
    private static final int MAX_BRIGHTNESS = 255;

    private static volatile boolean running;

    private WindowManager windowManager;
    private EdgeHandleView edgeHandleView;
    private WindowManager.LayoutParams edgeParams;
    private CompactHudView compactHudView;
    private WindowManager.LayoutParams hudParams;
    private OverlayRibbonView ribbonView;
    private WindowManager.LayoutParams ribbonParams;

    private final Handler handler = new Handler(Looper.getMainLooper());
    private final Runnable telemetryTask = this::sampleAndApplyTelemetry;
    private final Runnable clearStatusTask = () -> {
        if (ribbonView != null) ribbonView.setStatusLine("");
    };

    private boolean ribbonVisible;
    private boolean perfHudEnabled;
    private boolean mutedByOverlay;
    private int lastNonZeroVolume = -1;
    private boolean reducedMotion;
    private int lastThermalStatus;
    private int lastFps;

    // Choreographer FPS sampler (active only while ribbon or compact Perf HUD is visible)
    private boolean fpsSamplingActive;
    private long fpsWindowStartNs;
    private int fpsFrameCount;
    private final Choreographer.FrameCallback fpsCallback = new Choreographer.FrameCallback() {
        @Override public void doFrame(long frameTimeNanos) {
            if (!fpsSamplingActive) return;
            if (fpsWindowStartNs == 0L) {
                fpsWindowStartNs = frameTimeNanos;
                fpsFrameCount = 0;
            } else {
                fpsFrameCount++;
                long elapsed = frameTimeNanos - fpsWindowStartNs;
                if (elapsed >= 500_000_000L) {
                    lastFps = Math.round((fpsFrameCount * 1_000_000_000f) / elapsed);
                    fpsWindowStartNs = frameTimeNanos;
                    fpsFrameCount = 0;
                }
            }
            Choreographer.getInstance().postFrameCallback(this);
        }
    };

    private final BroadcastReceiver captureSavedReceiver = new BroadcastReceiver() {
        @Override public void onReceive(Context context, Intent intent) {
            if (intent == null) return;
            String path = intent.getStringExtra(OverlayCaptureService.EXTRA_SAVED_PATH);
            String name = path == null ? "screenshot" : new File(path).getName();
            showTransientStatus("Saved " + name);
        }
    };

    public static boolean canDrawOverlays(Context context) {
        return context != null && Settings.canDrawOverlays(context);
    }

    public static boolean isRunning() {
        return running;
    }

    public static void start(Context context) {
        if (context == null || !Settings.canDrawOverlays(context)) return;
        Intent intent = new Intent(context, OverlayWindowService.class);
        context.startService(intent);
    }

    public static void stop(Context context) {
        if (context == null) return;
        Intent intent = new Intent(context, OverlayWindowService.class);
        context.stopService(intent);
    }

    @Override public IBinder onBind(Intent intent) {
        return null;
    }

    @Override public void onCreate() {
        super.onCreate();
        if (!Settings.canDrawOverlays(this)) {
            stopSelf();
            return;
        }
        windowManager = (WindowManager) getSystemService(WINDOW_SERVICE);
        if (windowManager == null) {
            stopSelf();
            return;
        }
        running = true;
        reducedMotion = isSystemReducedMotion();
        PostlainNotificationListener.addListener(this);
        registerCaptureReceiver();
        attachEdgeHandle();
        attachCompactHudIfNeeded();
        sampleAndApplyTelemetry();
    }

    @Override public int onStartCommand(Intent intent, int flags, int startId) {
        if (!Settings.canDrawOverlays(this) || windowManager == null) {
            stopSelf();
            return START_NOT_STICKY;
        }
        String action = intent == null ? null : intent.getAction();
        if (ACTION_SHOW_RIBBON.equals(action)) {
            showRibbon();
        } else if (ACTION_DISMISS_RIBBON.equals(action)) {
            hideRibbon();
        } else if (ACTION_TOGGLE_RIBBON.equals(action)) {
            if (ribbonVisible) hideRibbon();
            else showRibbon();
        }
        return START_STICKY;
    }

    @Override public void onDestroy() {
        running = false;
        stopFpsSampling();
        handler.removeCallbacksAndMessages(null);
        PostlainNotificationListener.removeListener(this);
        try {
            unregisterReceiver(captureSavedReceiver);
        } catch (IllegalArgumentException ignored) {}
        detachView(ribbonView);
        detachView(compactHudView);
        detachView(edgeHandleView);
        ribbonView = null;
        compactHudView = null;
        edgeHandleView = null;
        super.onDestroy();
    }

    @Override public void onNotificationsChanged() {
        handler.post(() -> {
            if (ribbonView != null) {
                ribbonView.refreshPriorityNotifications();
            }
        });
    }

    // ---- OverlayRibbonView.Listener ----

    @Override public void onAction(OverlayRibbonView.IntentAction action) {
        if (action == null) return;
        switch (action) {
            case RESUME:
                hideRibbon();
                break;
            case HOME:
                hideRibbon();
                launchLauncherHome();
                break;
            case CLOSE_GAME:
                // Legal Android APIs cannot force-kill another app's game process;
                // route cleanly back to POSTLAIN Home without any OS bypass.
                showTransientStatus("Returning to Home (no force-kill)");
                hideRibbon();
                launchLauncherHome();
                break;
            case CAPTURE:
                // MediaProjection requires interactive Activity consent; notify host cleanly.
                Intent req = new Intent(ACTION_CAPTURE_REQUEST);
                req.setPackage(getPackageName());
                sendBroadcast(req);
                showTransientStatus("Capture requested");
                hideRibbon();
                break;
            case PERFORMANCE:
                onTogglePerfHud();
                break;
            case CONNECTIVITY:
                openSystemSettings(Settings.ACTION_WIFI_SETTINGS, false);
                hideRibbon();
                break;
            case NOTIFICATION:
                onOpenNotifications();
                break;
            case SYSTEM_ACTION:
                openSystemSettings(Settings.ACTION_SETTINGS, false);
                hideRibbon();
                break;
        }
    }

    @Override public void onDismiss() {
        hideRibbon();
    }

    // ---- OverlayRibbonView.QuickControlListener ----

    @Override public void onToggleDnd() {
        NotificationManager nm = (NotificationManager) getSystemService(NOTIFICATION_SERVICE);
        if (nm == null) return;
        if (!nm.isNotificationPolicyAccessGranted()) {
            showTransientStatus("Grant DND access in Settings");
            openSystemSettings(Settings.ACTION_NOTIFICATION_POLICY_ACCESS_SETTINGS, false);
            return;
        }
        try {
            int current = nm.getCurrentInterruptionFilter();
            boolean enable = (current == NotificationManager.INTERRUPTION_FILTER_ALL);
            nm.setInterruptionFilter(
                enable ? NotificationManager.INTERRUPTION_FILTER_PRIORITY : NotificationManager.INTERRUPTION_FILTER_ALL
            );
            showTransientStatus(enable ? "Do Not Disturb ON" : "Do Not Disturb OFF");
            syncSystemControlsToRibbon();
        } catch (SecurityException ignored) {
            showTransientStatus("DND permission required");
        }
    }

    @Override public void onTogglePerfHud() {
        perfHudEnabled = !perfHudEnabled;
        if (perfHudEnabled) {
            attachCompactHudIfNeeded();
            updateCompactHudVisibility();
            showTransientStatus("Perf HUD pinned");
        } else {
            updateCompactHudVisibility();
            showTransientStatus("Perf HUD hidden");
        }
        updateFpsSamplingState();
        syncSystemControlsToRibbon();
    }

    @Override public void onToggleMute() {
        AudioManager am = (AudioManager) getSystemService(AUDIO_SERVICE);
        if (am == null) return;
        try {
            int max = Math.max(1, am.getStreamMaxVolume(AudioManager.STREAM_MUSIC));
            int cur = am.getStreamVolume(AudioManager.STREAM_MUSIC);
            if (cur > 0) {
                lastNonZeroVolume = cur;
                am.setStreamVolume(AudioManager.STREAM_MUSIC, 0, 0);
                mutedByOverlay = true;
                showTransientStatus("Audio muted");
            } else {
                int restore = lastNonZeroVolume > 0 ? Math.min(lastNonZeroVolume, max) : Math.max(1, max / 2);
                am.setStreamVolume(AudioManager.STREAM_MUSIC, restore, 0);
                mutedByOverlay = false;
                showTransientStatus("Volume " + Math.round((restore * 100f) / max) + "%");
            }
            syncSystemControlsToRibbon();
        } catch (SecurityException ignored) {
            showTransientStatus("Audio control unavailable");
        }
    }

    @Override public void onStepBrightness(int deltaPercent) {
        if (!Settings.System.canWrite(this)) {
            showTransientStatus("Allow Modify System Settings");
            openWriteSettingsPermission();
            return;
        }
        try {
            int current = Settings.System.getInt(getContentResolver(), Settings.System.SCREEN_BRIGHTNESS, 128);
            int deltaRaw = Math.round((deltaPercent / 100f) * (MAX_BRIGHTNESS - MIN_BRIGHTNESS));
            int next = Math.max(MIN_BRIGHTNESS, Math.min(MAX_BRIGHTNESS, current + deltaRaw));
            Settings.System.putInt(
                getContentResolver(),
                Settings.System.SCREEN_BRIGHTNESS_MODE,
                Settings.System.SCREEN_BRIGHTNESS_MODE_MANUAL
            );
            Settings.System.putInt(getContentResolver(), Settings.System.SCREEN_BRIGHTNESS, next);
            int pct = Math.round((next * 100f) / MAX_BRIGHTNESS);
            showTransientStatus("Brightness " + pct + "%");
            syncSystemControlsToRibbon();
        } catch (SecurityException | IllegalArgumentException ignored) {
            showTransientStatus("Brightness write denied");
        }
    }

    @Override public void onOpenNotifications() {
        if (!PostlainNotificationListener.isConnected()) {
            showTransientStatus("Enable Notification Access");
            openSystemSettings(Settings.ACTION_NOTIFICATION_LISTENER_SETTINGS, false);
            return;
        }
        int count = PostlainNotificationListener.priorityCount();
        if (ribbonView != null) ribbonView.refreshPriorityNotifications();
        showTransientStatus(count == 0 ? "No priority alerts" : (count + " priority alert" + (count == 1 ? "" : "s")));
    }

    // ---- Window Management ----

    private int overlayWindowType() {
        return Build.VERSION.SDK_INT >= 26
            ? WindowManager.LayoutParams.TYPE_APPLICATION_OVERLAY
            : WindowManager.LayoutParams.TYPE_PHONE;
    }

    private void attachEdgeHandle() {
        if (edgeHandleView != null || windowManager == null) return;
        DisplayMetrics dm = getResources().getDisplayMetrics();
        int widthPx = Math.round(18 * dm.density);
        int heightPx = Math.round(76 * dm.density);
        edgeParams = new WindowManager.LayoutParams(
            widthPx,
            heightPx,
            overlayWindowType(),
            WindowManager.LayoutParams.FLAG_NOT_FOCUSABLE
                | WindowManager.LayoutParams.FLAG_NOT_TOUCH_MODAL
                | WindowManager.LayoutParams.FLAG_LAYOUT_IN_SCREEN,
            PixelFormat.TRANSLUCENT
        );
        edgeParams.gravity = Gravity.END | Gravity.CENTER_VERTICAL;
        edgeParams.x = 0;
        edgeParams.y = 0;

        edgeHandleView = new EdgeHandleView(this);
        try {
            windowManager.addView(edgeHandleView, edgeParams);
        } catch (RuntimeException ignored) {
            edgeHandleView = null;
        }
    }

    private void attachCompactHudIfNeeded() {
        if (compactHudView != null || windowManager == null) return;
        DisplayMetrics dm = getResources().getDisplayMetrics();
        hudParams = new WindowManager.LayoutParams(
            WindowManager.LayoutParams.WRAP_CONTENT,
            WindowManager.LayoutParams.WRAP_CONTENT,
            overlayWindowType(),
            WindowManager.LayoutParams.FLAG_NOT_FOCUSABLE
                | WindowManager.LayoutParams.FLAG_NOT_TOUCHABLE
                | WindowManager.LayoutParams.FLAG_LAYOUT_IN_SCREEN,
            PixelFormat.TRANSLUCENT
        );
        hudParams.gravity = Gravity.TOP | Gravity.START;
        hudParams.x = Math.round(14 * dm.density);
        hudParams.y = Math.round(14 * dm.density);

        compactHudView = new CompactHudView(this);
        compactHudView.setVisibility(View.GONE);
        try {
            windowManager.addView(compactHudView, hudParams);
        } catch (RuntimeException ignored) {
            compactHudView = null;
        }
    }

    private void updateCompactHudVisibility() {
        if (compactHudView == null) return;
        boolean show = perfHudEnabled && !ribbonVisible;
        compactHudView.setVisibility(show ? View.VISIBLE : View.GONE);
    }

    private void showRibbon() {
        if (ribbonVisible || windowManager == null || !Settings.canDrawOverlays(this)) return;
        ribbonView = new OverlayRibbonView(this, this);
        ribbonView.setQuickControlListener(this);
        ribbonView.setMotionQuality(PostlainThemeTokens.resolveMotionQuality(reducedMotion, lastThermalStatus));
        ribbonView.refreshPriorityNotifications();

        ribbonParams = new WindowManager.LayoutParams(
            WindowManager.LayoutParams.MATCH_PARENT,
            WindowManager.LayoutParams.MATCH_PARENT,
            overlayWindowType(),
            WindowManager.LayoutParams.FLAG_NOT_TOUCH_MODAL
                | WindowManager.LayoutParams.FLAG_LAYOUT_IN_SCREEN,
            PixelFormat.TRANSLUCENT
        );
        ribbonParams.gravity = Gravity.BOTTOM | Gravity.CENTER_HORIZONTAL;

        try {
            windowManager.addView(ribbonView, ribbonParams);
            ribbonVisible = true;
            if (edgeHandleView != null) edgeHandleView.setVisibility(View.GONE);
            updateCompactHudVisibility();
            syncSystemControlsToRibbon();
            updateFpsSamplingState();
            sampleAndApplyTelemetry();
            ribbonView.requestFocus();
        } catch (RuntimeException ignored) {
            ribbonView = null;
            ribbonVisible = false;
        }
    }

    private void hideRibbon() {
        if (!ribbonVisible) return;
        detachView(ribbonView);
        ribbonView = null;
        ribbonVisible = false;
        if (edgeHandleView != null) edgeHandleView.setVisibility(View.VISIBLE);
        updateCompactHudVisibility();
        updateFpsSamplingState();
    }

    private void detachView(View view) {
        if (view != null && windowManager != null) {
            try {
                windowManager.removeView(view);
            } catch (IllegalArgumentException ignored) {}
        }
    }

    // ---- Telemetry & System Sync ----

    private void updateFpsSamplingState() {
        boolean needFps = ribbonVisible || perfHudEnabled;
        if (needFps && !fpsSamplingActive) {
            fpsSamplingActive = true;
            fpsWindowStartNs = 0L;
            fpsFrameCount = 0;
            Choreographer.getInstance().postFrameCallback(fpsCallback);
        } else if (!needFps && fpsSamplingActive) {
            stopFpsSampling();
        }
    }

    private void stopFpsSampling() {
        fpsSamplingActive = false;
        Choreographer.getInstance().removeFrameCallback(fpsCallback);
    }

    private void sampleAndApplyTelemetry() {
        handler.removeCallbacks(telemetryTask);
        if (!running) return;

        int batteryPct = -1;
        boolean charging = false;
        try {
            Intent bat = registerReceiver(null, new IntentFilter(Intent.ACTION_BATTERY_CHANGED));
            if (bat != null) {
                int level = bat.getIntExtra(BatteryManager.EXTRA_LEVEL, -1);
                int scale = bat.getIntExtra(BatteryManager.EXTRA_SCALE, -1);
                if (level >= 0 && scale > 0) {
                    batteryPct = Math.round((level * 100f) / scale);
                }
                int status = bat.getIntExtra(BatteryManager.EXTRA_STATUS, -1);
                charging = (status == BatteryManager.BATTERY_STATUS_CHARGING
                    || status == BatteryManager.BATTERY_STATUS_FULL);
            }
        } catch (RuntimeException ignored) {}

        int thermalStatus = 0;
        if (Build.VERSION.SDK_INT >= 29) {
            PowerManager pm = (PowerManager) getSystemService(POWER_SERVICE);
            if (pm != null) {
                try {
                    thermalStatus = pm.getCurrentThermalStatus();
                } catch (RuntimeException ignored) {}
            }
        }
        lastThermalStatus = thermalStatus;

        long availRamMb = 0L;
        long totalRamMb = 0L;
        boolean lowMemory = false;
        ActivityManager am = (ActivityManager) getSystemService(ACTIVITY_SERVICE);
        if (am != null) {
            ActivityManager.MemoryInfo mi = new ActivityManager.MemoryInfo();
            am.getMemoryInfo(mi);
            availRamMb = mi.availMem / (1024L * 1024L);
            totalRamMb = mi.totalMem / (1024L * 1024L);
            lowMemory = mi.lowMemory;
        }

        OverlayRibbonView.TelemetrySnapshot snapshot = new OverlayRibbonView.TelemetrySnapshot(
            lastFps,
            batteryPct,
            charging,
            thermalStatus,
            availRamMb,
            totalRamMb,
            lowMemory
        );

        PostlainThemeTokens.MotionQuality quality =
            PostlainThemeTokens.resolveMotionQuality(reducedMotion, thermalStatus);

        if (ribbonView != null) {
            ribbonView.setTelemetry(snapshot);
            ribbonView.setMotionQuality(quality);
            syncSystemControlsToRibbon();
        }
        if (compactHudView != null) {
            compactHudView.setTelemetry(snapshot);
        }

        long delay = (ribbonVisible || perfHudEnabled) ? TELEMETRY_INTERVAL_MS : TELEMETRY_IDLE_INTERVAL_MS;
        handler.postDelayed(telemetryTask, delay);
    }

    private void syncSystemControlsToRibbon() {
        if (ribbonView == null) return;

        boolean dndPermitted = false;
        boolean dndOn = false;
        NotificationManager nm = (NotificationManager) getSystemService(NOTIFICATION_SERVICE);
        if (nm != null) {
            dndPermitted = nm.isNotificationPolicyAccessGranted();
            if (dndPermitted) {
                int filter = nm.getCurrentInterruptionFilter();
                dndOn = (filter != NotificationManager.INTERRUPTION_FILTER_ALL
                    && filter != NotificationManager.INTERRUPTION_FILTER_UNKNOWN);
            }
        }

        boolean muted = mutedByOverlay;
        int volumePct = -1;
        AudioManager am = (AudioManager) getSystemService(AUDIO_SERVICE);
        if (am != null) {
            int max = Math.max(1, am.getStreamMaxVolume(AudioManager.STREAM_MUSIC));
            int cur = am.getStreamVolume(AudioManager.STREAM_MUSIC);
            volumePct = Math.round((cur * 100f) / max);
            muted = (cur == 0);
        }

        boolean canWrite = Settings.System.canWrite(this);
        int briPct = -1;
        try {
            int raw = Settings.System.getInt(getContentResolver(), Settings.System.SCREEN_BRIGHTNESS, -1);
            if (raw >= 0) briPct = Math.round((raw * 100f) / MAX_BRIGHTNESS);
        } catch (RuntimeException ignored) {}

        ribbonView.setToggleState(dndOn, dndPermitted, perfHudEnabled, muted);
        ribbonView.setVolumePercent(volumePct);
        ribbonView.setBrightnessState(briPct, canWrite);
    }

    private void showTransientStatus(String msg) {
        handler.removeCallbacks(clearStatusTask);
        if (ribbonView != null) {
            ribbonView.setStatusLine(msg);
            handler.postDelayed(clearStatusTask, STATUS_CLEAR_MS);
        }
    }

    private boolean isSystemReducedMotion() {
        try {
            float scale = Settings.Global.getFloat(
                getContentResolver(),
                Settings.Global.ANIMATOR_DURATION_SCALE,
                1f
            );
            return scale <= 0.01f;
        } catch (RuntimeException ignored) {
            return false;
        }
    }

    private void launchLauncherHome() {
        Intent home = new Intent(this, PostlainActivity.class);
        home.addFlags(Intent.FLAG_ACTIVITY_NEW_TASK | Intent.FLAG_ACTIVITY_SINGLE_TOP);
        try {
            startActivity(home);
        } catch (RuntimeException ignored) {}
    }

    private void openSystemSettings(String action, boolean addPackageData) {
        Intent i = new Intent(action);
        if (addPackageData) i.setData(Uri.parse("package:" + getPackageName()));
        i.addFlags(Intent.FLAG_ACTIVITY_NEW_TASK);
        try {
            startActivity(i);
        } catch (RuntimeException ignored) {}
    }

    private void openWriteSettingsPermission() {
        openSystemSettings(Settings.ACTION_MANAGE_WRITE_SETTINGS, true);
    }

    private void registerCaptureReceiver() {
        IntentFilter filter = new IntentFilter(OverlayCaptureService.ACTION_CAPTURE_SAVED);
        if (Build.VERSION.SDK_INT >= 33) {
            registerReceiver(captureSavedReceiver, filter, Context.RECEIVER_NOT_EXPORTED);
        } else {
            registerReceiver(captureSavedReceiver, filter);
        }
    }

    // ---- Subtle Floating Edge Handle ----

    private final class EdgeHandleView extends View {
        private final Paint bgPaint = new Paint(Paint.ANTI_ALIAS_FLAG);
        private final Paint barPaint = new Paint(Paint.ANTI_ALIAS_FLAG);
        private final RectF pill = new RectF();
        private float downRawY;
        private int startParamY;
        private boolean dragged;

        EdgeHandleView(Context context) {
            super(context);
            bgPaint.setColor(0x990D1322);
            barPaint.setColor(0xCCE6ECFF);
        }

        @Override protected void onDraw(Canvas c) {
            float w = getWidth();
            float h = getHeight();
            pill.set(0f, 0f, w + 12f, h);
            c.drawRoundRect(pill, w * 0.5f, w * 0.5f, bgPaint);
            float barW = Math.max(4f, w * 0.24f);
            float bx = (w - barW) * 0.5f;
            float by = h * 0.22f;
            c.drawRoundRect(bx, by, bx + barW, h - by, barW * 0.5f, barW * 0.5f, barPaint);
        }

        @Override public boolean onTouchEvent(MotionEvent event) {
            if (edgeParams == null || windowManager == null) return false;
            switch (event.getActionMasked()) {
                case MotionEvent.ACTION_DOWN:
                    downRawY = event.getRawY();
                    startParamY = edgeParams.y;
                    dragged = false;
                    return true;
                case MotionEvent.ACTION_MOVE:
                    float dy = event.getRawY() - downRawY;
                    if (Math.abs(dy) > 12f) dragged = true;
                    if (dragged) {
                        edgeParams.y = startParamY + Math.round(dy);
                        try {
                            windowManager.updateViewLayout(this, edgeParams);
                        } catch (IllegalArgumentException ignored) {}
                    }
                    return true;
                case MotionEvent.ACTION_UP:
                    if (!dragged) {
                        showRibbon();
                    }
                    return true;
                default:
                    return super.onTouchEvent(event);
            }
        }
    }

    // ---- Compact Pinned Corner Telemetry HUD Pill ----

    private final class CompactHudView extends View {
        private final Paint bgPaint = new Paint(Paint.ANTI_ALIAS_FLAG);
        private final Paint strokePaint = new Paint(Paint.ANTI_ALIAS_FLAG);
        private final Paint dotPaint = new Paint(Paint.ANTI_ALIAS_FLAG);
        private final Paint textPaint = new Paint(Paint.ANTI_ALIAS_FLAG);
        private final RectF rect = new RectF();
        private OverlayRibbonView.TelemetrySnapshot snapshot =
            new OverlayRibbonView.TelemetrySnapshot(0, -1, false, 0, 0, 0, false);

        CompactHudView(Context context) {
            super(context);
            float density = getResources().getDisplayMetrics().density;
            bgPaint.setColor(0xD90A101E);
            strokePaint.setStyle(Paint.Style.STROKE);
            strokePaint.setStrokeWidth(Math.max(1f, density));
            strokePaint.setColor(0x55B8C7FF);
            textPaint.setColor(PostlainThemeTokens.TEXT_PRIMARY);
            textPaint.setTextSize(11f * density);
            textPaint.setTypeface(Typeface.create("sans-serif-medium", Typeface.NORMAL));
        }

        void setTelemetry(OverlayRibbonView.TelemetrySnapshot snapshot) {
            if (snapshot == null) return;
            this.snapshot = snapshot;
            requestLayout();
            invalidate();
        }

        @Override protected void onMeasure(int widthMeasureSpec, int heightMeasureSpec) {
            float density = getResources().getDisplayMetrics().density;
            String label = snapshot.compactSummary();
            int w = Math.round(textPaint.measureText(label) + 34f * density);
            int h = Math.round(28f * density);
            setMeasuredDimension(w, h);
        }

        @Override protected void onDraw(Canvas c) {
            float density = getResources().getDisplayMetrics().density;
            float w = getWidth();
            float h = getHeight();
            rect.set(1f, 1f, w - 1f, h - 1f);
            float r = h * 0.5f;
            c.drawRoundRect(rect, r, r, bgPaint);
            c.drawRoundRect(rect, r, r, strokePaint);
            dotPaint.setColor(snapshot.lowMemory ? PostlainThemeTokens.WARNING : snapshot.thermalColor());
            c.drawCircle(12f * density, h * 0.5f, 3.5f * density, dotPaint);
            float ty = h * 0.5f - (textPaint.ascent() + textPaint.descent()) * 0.5f;
            c.drawText(snapshot.compactSummary(), 21f * density, ty, textPaint);
        }
    }
}
