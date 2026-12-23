package com.postlain.launcher;

import android.content.Context;
import android.graphics.Canvas;
import android.graphics.LinearGradient;
import android.graphics.Paint;
import android.graphics.Path;
import android.graphics.RectF;
import android.graphics.Shader;
import android.graphics.Typeface;
import android.view.KeyEvent;
import android.view.MotionEvent;
import android.view.View;
import java.util.ArrayList;
import java.util.Arrays;
import java.util.Collections;
import java.util.List;

/**
 * Organic ribbon Gaming Overlay view aligned with POSTLAIN_UX_UI_FOUNDATION.md §7
 * and UI_SEMANTIC_CONTRACT.md.
 * Geometry flows as a soft bezier ribbon while focus order and hit targets remain deterministic.
 * Opening the overlay never pauses the underlying game by default.
 */
final class OverlayRibbonView extends View {
    enum IntentAction {
        RESUME("Resume"),
        HOME("Home"),
        CLOSE_GAME("Close"),
        CAPTURE("Capture"),
        PERFORMANCE("Perf"),
        CONNECTIVITY("Net"),
        NOTIFICATION("Inbox"),
        SYSTEM_ACTION("System");

        final String label;
        IntentAction(String label) { this.label = label; }
    }

    enum QuickControl {
        DND,
        PERF_HUD,
        MUTE,
        BRIGHTNESS_DOWN,
        BRIGHTNESS_UP
    }

    static final class TelemetrySnapshot {
        final int fps;
        final int batteryPercent;
        final boolean charging;
        final int thermalStatus;
        final long availRamMb;
        final long totalRamMb;
        final boolean lowMemory;

        TelemetrySnapshot(
            int fps,
            int batteryPercent,
            boolean charging,
            int thermalStatus,
            long availRamMb,
            long totalRamMb,
            boolean lowMemory
        ) {
            this.fps = fps;
            this.batteryPercent = batteryPercent;
            this.charging = charging;
            this.thermalStatus = thermalStatus;
            this.availRamMb = availRamMb;
            this.totalRamMb = totalRamMb;
            this.lowMemory = lowMemory;
        }

        String thermalLabel() {
            switch (thermalStatus) {
                case 0: return "OK";
                case 1: return "Warm";
                case 2: return "Mod";
                case 3: return "Hot";
                case 4: return "Crit";
                case 5: return "Emerg";
                case 6: return "Shut";
                default: return "--";
            }
        }

        int thermalColor() {
            if (thermalStatus >= 3) return PostlainThemeTokens.DANGER;
            if (thermalStatus >= 2) return PostlainThemeTokens.WARNING;
            return PostlainThemeTokens.SUCCESS;
        }

        String compactSummary() {
            StringBuilder sb = new StringBuilder(64);
            sb.append(fps > 0 ? fps + " FPS" : "-- FPS");
            sb.append("  \u00B7  ").append(thermalLabel());
            if (totalRamMb > 0) {
                sb.append("  \u00B7  ").append(availRamMb).append(" MB free");
            }
            if (batteryPercent >= 0) {
                sb.append("  \u00B7  ").append(batteryPercent).append("%");
                if (charging) sb.append("+");
            }
            return sb.toString();
        }
    }

    interface Listener {
        void onAction(IntentAction action);
        void onDismiss();
    }

    interface QuickControlListener {
        void onToggleDnd();
        void onTogglePerfHud();
        void onToggleMute();
        void onStepBrightness(int deltaPercent);
        void onOpenNotifications();
    }

    private static final int ROW_QUICK = 0;
    private static final int ROW_RIBBON = 1;
    private static final int BRIGHTNESS_STEP_PERCENT = 15;

    private final List<IntentAction> actions = Arrays.asList(IntentAction.values());
    private final QuickControl[] quickControls = QuickControl.values();
    private final RectF[] hitBoxes = new RectF[IntentAction.values().length];
    private final RectF[] quickHitBoxes = new RectF[QuickControl.values().length];
    private final RectF hudRect = new RectF();
    private final RectF notifRect = new RectF();
    private final RectF ribbonBounds = new RectF();
    private final RectF brightnessReadoutRect = new RectF();

    private final Paint ribbonPaint = new Paint(Paint.ANTI_ALIAS_FLAG);
    private final Paint pillBgPaint = new Paint(Paint.ANTI_ALIAS_FLAG);
    private final Paint chipBgPaint = new Paint(Paint.ANTI_ALIAS_FLAG);
    private final Paint chipActivePaint = new Paint(Paint.ANTI_ALIAS_FLAG);
    private final Paint strokePaint = new Paint(Paint.ANTI_ALIAS_FLAG);
    private final Paint focusStrokePaint = new Paint(Paint.ANTI_ALIAS_FLAG);
    private final Paint focusPaint = new Paint(Paint.ANTI_ALIAS_FLAG);
    private final Paint glowPaint = new Paint(Paint.ANTI_ALIAS_FLAG);
    private final Paint dotPaint = new Paint(Paint.ANTI_ALIAS_FLAG);
    private final Paint textPaint = new Paint(Paint.ANTI_ALIAS_FLAG);
    private final Paint chipTextPaint = new Paint(Paint.ANTI_ALIAS_FLAG);
    private final Paint hudTextPaint = new Paint(Paint.ANTI_ALIAS_FLAG);
    private final Paint metaPaint = new Paint(Paint.ANTI_ALIAS_FLAG);
    private final Paint notifTextPaint = new Paint(Paint.ANTI_ALIAS_FLAG);
    private final Path ribbonPath = new Path();
    private final Listener listener;

    private QuickControlListener quickListener;
    private int focusRow = ROW_RIBBON;
    private int focusIndex = 0;
    private int quickFocusIndex = 0;
    private float phase = 0f;
    private PostlainThemeTokens.MotionQuality motionQuality = PostlainThemeTokens.MotionQuality.FULL;
    private String statusLine = "";

    private TelemetrySnapshot telemetry = new TelemetrySnapshot(0, -1, false, 0, 0, 0, false);
    private boolean dndEnabled;
    private boolean dndPermitted;
    private boolean perfHudEnabled;
    private boolean muted;
    private int brightnessPercent = -1;
    private boolean canWriteSettings;
    private int volumePercent = -1;
    private List<PostlainNotificationListener.Item> priorityNotifications = Collections.emptyList();

    private float cachedShaderW = -1f;
    private float cachedShaderH = -1f;
    private float cachedRibbonCy = -1f;
    private LinearGradient cachedRibbonShader;

    OverlayRibbonView(Context context, Listener listener) {
        super(context);
        this.listener = listener;
        for (int i = 0; i < hitBoxes.length; i++) hitBoxes[i] = new RectF();
        for (int i = 0; i < quickHitBoxes.length; i++) quickHitBoxes[i] = new RectF();

        pillBgPaint.setStyle(Paint.Style.FILL);
        pillBgPaint.setColor(0xE60B1222);

        chipBgPaint.setStyle(Paint.Style.FILL);
        chipBgPaint.setColor(0xD9121B31);

        chipActivePaint.setStyle(Paint.Style.FILL);
        chipActivePaint.setColor(PostlainThemeTokens.COSMIC_PURPLE);

        strokePaint.setStyle(Paint.Style.STROKE);
        strokePaint.setStrokeWidth(2f);
        strokePaint.setColor(0x66B8C7FF);

        focusStrokePaint.setStyle(Paint.Style.STROKE);
        focusStrokePaint.setStrokeWidth(3f);
        focusStrokePaint.setColor(PostlainThemeTokens.FOCUS_RING_DEFAULT);

        focusPaint.setStyle(Paint.Style.FILL);
        focusPaint.setColor(PostlainThemeTokens.ELECTRIC_BLUE);

        glowPaint.setStyle(Paint.Style.FILL);
        glowPaint.setColor(0x442358E8);

        dotPaint.setStyle(Paint.Style.FILL);
        dotPaint.setColor(PostlainThemeTokens.SUCCESS);

        Typeface medium = Typeface.create("sans-serif-medium", Typeface.NORMAL);
        textPaint.setColor(PostlainThemeTokens.TEXT_PRIMARY);
        textPaint.setTextAlign(Paint.Align.CENTER);
        textPaint.setTypeface(medium);

        chipTextPaint.setColor(PostlainThemeTokens.TEXT_PRIMARY);
        chipTextPaint.setTextAlign(Paint.Align.CENTER);
        chipTextPaint.setTypeface(medium);

        hudTextPaint.setColor(PostlainThemeTokens.TEXT_PRIMARY);
        hudTextPaint.setTextAlign(Paint.Align.LEFT);
        hudTextPaint.setTypeface(medium);

        metaPaint.setColor(PostlainThemeTokens.TEXT_SECONDARY);
        metaPaint.setTextAlign(Paint.Align.CENTER);

        notifTextPaint.setColor(PostlainThemeTokens.TEXT_PRIMARY);
        notifTextPaint.setTextAlign(Paint.Align.LEFT);

        setFocusable(true);
        setFocusableInTouchMode(true);
        setClickable(true);
        refreshPriorityNotifications();
    }

    void setQuickControlListener(QuickControlListener quickListener) {
        this.quickListener = quickListener;
    }

    void setMotionQuality(PostlainThemeTokens.MotionQuality quality) {
        this.motionQuality = quality == null ? PostlainThemeTokens.MotionQuality.FULL : quality;
        invalidate();
    }

    void setStatusLine(String statusLine) {
        this.statusLine = statusLine == null ? "" : statusLine;
        invalidate();
    }

    void setTelemetry(TelemetrySnapshot snapshot) {
        if (snapshot != null) {
            this.telemetry = snapshot;
            invalidate();
        }
    }

    void setToggleState(boolean dndEnabled, boolean dndPermitted, boolean perfHudEnabled, boolean muted) {
        this.dndEnabled = dndEnabled;
        this.dndPermitted = dndPermitted;
        this.perfHudEnabled = perfHudEnabled;
        this.muted = muted;
        invalidate();
    }

    void setBrightnessState(int brightnessPercent, boolean canWriteSettings) {
        this.brightnessPercent = brightnessPercent;
        this.canWriteSettings = canWriteSettings;
        invalidate();
    }

    void setVolumePercent(int volumePercent) {
        this.volumePercent = volumePercent;
        invalidate();
    }

    void setPriorityNotifications(List<PostlainNotificationListener.Item> items) {
        if (items == null || items.isEmpty()) {
            this.priorityNotifications = Collections.emptyList();
        } else {
            this.priorityNotifications = new ArrayList<>(items);
        }
        invalidate();
    }

    void refreshPriorityNotifications() {
        setPriorityNotifications(PostlainNotificationListener.snapshot(true));
    }

    void setFocusIndex(int index) {
        int count = actions.size();
        focusRow = ROW_RIBBON;
        focusIndex = ((index % count) + count) % count;
        invalidate();
    }

    private float waveAmplitude() {
        switch (motionQuality) {
            case REDUCED_MOTION: return 0f;
            case ESSENTIAL: return 4f;
            case BALANCED: return 9f;
            case FULL:
            default: return 14f;
        }
    }

    private float phaseStep() {
        switch (motionQuality) {
            case REDUCED_MOTION: return 0f;
            case ESSENTIAL: return 0.020f;
            case BALANCED: return 0.032f;
            case FULL:
            default: return 0.045f;
        }
    }

    @Override protected void onDraw(Canvas c) {
        float w = getWidth();
        float h = getHeight();
        if (w <= 0 || h <= 0) return;

        float ribbonH = Math.max(88f, Math.min(132f, h * 0.17f));
        float cy = h - ribbonH * 0.62f;
        float padX = Math.max(20f, w * 0.035f);
        float left = padX;
        float right = w - padX;
        float spanW = Math.max(1f, right - left);
        float wave = waveAmplitude();
        float activeCol = focusRow == ROW_RIBBON ? focusIndex : (quickFocusIndex * 1.6f);
        float shift = (float) Math.sin(phase + activeCol * 0.55f) * wave;

        // 1. Organic dual-bezier ribbon body
        float ribbonTop = cy - ribbonH * 0.42f;
        float ribbonBottom = cy + ribbonH * 0.42f;
        ribbonBounds.set(left, ribbonTop - wave, right, ribbonBottom + wave);

        ribbonPath.reset();
        ribbonPath.moveTo(left, ribbonTop);
        ribbonPath.cubicTo(
            left + spanW * 0.28f, cy - ribbonH * 0.56f + shift,
            left + spanW * 0.72f, cy - ribbonH * 0.28f - shift,
            right, ribbonTop
        );
        ribbonPath.lineTo(right, ribbonBottom);
        ribbonPath.cubicTo(
            left + spanW * 0.72f, cy + ribbonH * 0.54f + shift,
            left + spanW * 0.28f, cy + ribbonH * 0.30f - shift,
            left, ribbonBottom
        );
        ribbonPath.close();

        if (cachedRibbonShader == null || cachedShaderW != w || cachedShaderH != h || cachedRibbonCy != cy) {
            cachedRibbonShader = new LinearGradient(
                left, cy - ribbonH * 0.5f, right, cy + ribbonH * 0.5f,
                new int[] { PostlainThemeTokens.SURFACE_ELEVATED, 0xE6101B38, PostlainThemeTokens.SURFACE_GLASS },
                new float[] { 0f, 0.55f, 1f },
                Shader.TileMode.CLAMP
            );
            cachedShaderW = w;
            cachedShaderH = h;
            cachedRibbonCy = cy;
        }
        ribbonPaint.setShader(cachedRibbonShader);
        c.drawPath(ribbonPath, ribbonPaint);
        ribbonPaint.setShader(null);
        strokePaint.setStrokeWidth(2.2f);
        c.drawPath(ribbonPath, strokePaint);

        // 2. Main ribbon intent action slots (deterministic left-to-right hit targets)
        int n = actions.size();
        float innerSpan = spanW - 32f;
        float slot = innerSpan / n;
        float rH = ribbonH * 0.54f;
        textPaint.setTextSize(Math.max(20f, Math.min(32f, slot * 0.21f)));

        for (int i = 0; i < n; i++) {
            float x0 = left + 16f + i * slot;
            float x1 = x0 + slot;
            hitBoxes[i].set(x0 + 6f, cy - rH * 0.5f, x1 - 6f, cy + rH * 0.5f);
            boolean focused = (focusRow == ROW_RIBBON && i == focusIndex);
            if (focused) {
                float radius = rH * 0.5f;
                if (motionQuality == PostlainThemeTokens.MotionQuality.FULL || motionQuality == PostlainThemeTokens.MotionQuality.BALANCED) {
                    RectF glow = new RectF(
                        hitBoxes[i].left - 6f, hitBoxes[i].top - 6f,
                        hitBoxes[i].right + 6f, hitBoxes[i].bottom + 6f
                    );
                    c.drawRoundRect(glow, radius + 6f, radius + 6f, glowPaint);
                }
                c.drawRoundRect(hitBoxes[i], radius, radius, focusPaint);
                c.drawRoundRect(hitBoxes[i], radius, radius, focusStrokePaint);
            }
            float tx = hitBoxes[i].centerX();
            float ty = hitBoxes[i].centerY() - (textPaint.ascent() + textPaint.descent()) * 0.5f;
            textPaint.setColor(focused ? PostlainThemeTokens.TEXT_PRIMARY : PostlainThemeTokens.TEXT_SECONDARY);
            c.drawText(actions.get(i).label, tx, ty, textPaint);
        }

        // 3. Quick control bar (DND / Perf HUD / Mute / Brightness quick step)
        float quickH = Math.max(46f, Math.min(62f, ribbonH * 0.48f));
        float quickBottom = ribbonTop - Math.max(16f, ribbonH * 0.16f) - wave * 0.35f;
        float quickTop = quickBottom - quickH;
        drawQuickControlsRow(c, left, right, quickTop, quickBottom, quickH);

        // 4. Priority notification preview strip (if connected and items present, or status hint)
        float cursorBottom = quickTop - 12f;
        cursorBottom = drawNotificationStrip(c, w, left, right, cursorBottom, quickH);

        // 5. Status line (transient action feedback)
        if (!statusLine.isEmpty()) {
            metaPaint.setTextSize(Math.max(18f, Math.min(24f, quickH * 0.40f)));
            c.drawText(statusLine, w * 0.5f, cursorBottom - 8f, metaPaint);
            cursorBottom -= Math.max(28f, quickH * 0.55f);
        }

        // 6. Live Telemetry HUD Pill (FPS / thermal / RAM / battery)
        drawTelemetryPill(c, w, left, right, cursorBottom, quickH);

        if (motionQuality != PostlainThemeTokens.MotionQuality.REDUCED_MOTION) {
            phase += phaseStep();
            postInvalidateOnAnimation();
        }
    }

    private void drawQuickControlsRow(Canvas c, float left, float right, float top, float bottom, float chipH) {
        float gap = 10f;
        float maxBarW = Math.min(right - left, 920f);
        float startX = (left + right - maxBarW) * 0.5f;
        // 5 interactive chips + 1 center brightness readout pill
        float readoutW = Math.max(76f, maxBarW * 0.11f);
        float chipW = (maxBarW - readoutW - gap * 5f) / 5f;
        float r = chipH * 0.45f;
        chipTextPaint.setTextSize(Math.max(16f, Math.min(22f, chipH * 0.38f)));

        float x = startX;
        for (int i = 0; i < quickControls.length; i++) {
            QuickControl qc = quickControls[i];
            if (qc == QuickControl.BRIGHTNESS_UP) {
                brightnessReadoutRect.set(x, top, x + readoutW, bottom);
                c.drawRoundRect(brightnessReadoutRect, r, r, pillBgPaint);
                strokePaint.setStrokeWidth(1.5f);
                c.drawRoundRect(brightnessReadoutRect, r, r, strokePaint);
                String briLabel = brightnessPercent >= 0
                    ? (canWriteSettings ? ("Bri " + brightnessPercent + "%") : (brightnessPercent + "%*"))
                    : (canWriteSettings ? "Bri --" : "Bri Lock");
                float rty = brightnessReadoutRect.centerY() - (chipTextPaint.ascent() + chipTextPaint.descent()) * 0.5f;
                chipTextPaint.setColor(canWriteSettings ? PostlainThemeTokens.TEXT_PRIMARY : PostlainThemeTokens.WARNING);
                c.drawText(briLabel, brightnessReadoutRect.centerX(), rty, chipTextPaint);
                x += readoutW + gap;
            }

            RectF box = quickHitBoxes[i];
            box.set(x, top, x + chipW, bottom);
            boolean focused = (focusRow == ROW_QUICK && i == quickFocusIndex);
            boolean active = isQuickControlActive(qc);
            Paint bg = focused ? focusPaint : (active ? chipActivePaint : chipBgPaint);
            c.drawRoundRect(box, r, r, bg);
            if (focused) {
                c.drawRoundRect(box, r, r, focusStrokePaint);
            } else {
                strokePaint.setStrokeWidth(1.5f);
                c.drawRoundRect(box, r, r, strokePaint);
            }
            String label = quickControlLabel(qc);
            float ty = box.centerY() - (chipTextPaint.ascent() + chipTextPaint.descent()) * 0.5f;
            boolean dimmed = (qc == QuickControl.BRIGHTNESS_DOWN || qc == QuickControl.BRIGHTNESS_UP) && !canWriteSettings;
            chipTextPaint.setColor(dimmed ? PostlainThemeTokens.TEXT_SECONDARY : PostlainThemeTokens.TEXT_PRIMARY);
            c.drawText(label, box.centerX(), ty, chipTextPaint);
            x += chipW + gap;
        }
    }

    private boolean isQuickControlActive(QuickControl qc) {
        switch (qc) {
            case DND: return dndEnabled;
            case PERF_HUD: return perfHudEnabled;
            case MUTE: return muted;
            default: return false;
        }
    }

    private String quickControlLabel(QuickControl qc) {
        switch (qc) {
            case DND: return dndEnabled ? "DND ON" : (dndPermitted ? "DND" : "DND*");
            case PERF_HUD: return perfHudEnabled ? "HUD ON" : "HUD";
            case MUTE:
                if (muted) return "Muted";
                return volumePercent >= 0 ? ("Vol " + volumePercent + "%") : "Audio";
            case BRIGHTNESS_DOWN: return "\u2212 Dim";
            case BRIGHTNESS_UP: return "+ Bri";
            default: return "";
        }
    }

    private float drawNotificationStrip(Canvas c, float w, float left, float right, float bottom, float baseH) {
        boolean hasItems = !priorityNotifications.isEmpty();
        if (!hasItems && !PostlainNotificationListener.isConnected()) {
            notifRect.setEmpty();
            return bottom;
        }
        float stripH = Math.max(40f, Math.min(54f, baseH * 0.88f));
        float stripW = Math.min(right - left, 860f);
        float sx = (w - stripW) * 0.5f;
        notifRect.set(sx, bottom - stripH, sx + stripW, bottom);
        float r = stripH * 0.42f;
        c.drawRoundRect(notifRect, r, r, pillBgPaint);
        strokePaint.setStrokeWidth(1.5f);
        c.drawRoundRect(notifRect, r, r, strokePaint);

        dotPaint.setColor(hasItems ? PostlainThemeTokens.ELECTRIC_BLUE : PostlainThemeTokens.SUCCESS);
        float dotR = Math.max(5f, stripH * 0.12f);
        c.drawCircle(notifRect.left + 20f, notifRect.centerY(), dotR, dotPaint);

        notifTextPaint.setTextSize(Math.max(16f, Math.min(22f, stripH * 0.40f)));
        String line;
        if (!hasItems) {
            line = "Priority Inbox  \u00B7  No alerts";
            notifTextPaint.setColor(PostlainThemeTokens.TEXT_SECONDARY);
        } else {
            PostlainNotificationListener.Item first = priorityNotifications.get(0);
            String title = first.title.isEmpty() ? first.pkg : first.title;
            String body = first.text.isEmpty() ? "" : (": " + first.text);
            int extra = priorityNotifications.size() - 1;
            String suffix = extra > 0 ? ("  (+" + extra + ")") : "";
            line = ellipsize(title + body + suffix, 68);
            notifTextPaint.setColor(PostlainThemeTokens.TEXT_PRIMARY);
        }
        float ty = notifRect.centerY() - (notifTextPaint.ascent() + notifTextPaint.descent()) * 0.5f;
        c.drawText(line, notifRect.left + 38f, ty, notifTextPaint);
        return notifRect.top - 10f;
    }

    private void drawTelemetryPill(Canvas c, float w, float left, float right, float bottom, float baseH) {
        float pillH = Math.max(38f, Math.min(50f, baseH * 0.80f));
        String fpsText = telemetry.fps > 0 ? (telemetry.fps + " FPS") : "-- FPS";
        String thermalText = telemetry.thermalLabel();
        String ramText = telemetry.totalRamMb > 0 ? (telemetry.availRamMb + " MB") : "-- MB";
        String batText = telemetry.batteryPercent >= 0
            ? (telemetry.batteryPercent + "%" + (telemetry.charging ? "+" : ""))
            : "--%";
        String full = fpsText + "  \u00B7  " + thermalText + "  \u00B7  RAM " + ramText + "  \u00B7  BAT " + batText;

        hudTextPaint.setTextSize(Math.max(15f, Math.min(21f, pillH * 0.42f)));
        float measured = hudTextPaint.measureText(full);
        float pillW = Math.min(right - left, measured + 56f);
        float px = (w - pillW) * 0.5f;
        float top = Math.max(20f, bottom - pillH);
        hudRect.set(px, top, px + pillW, top + pillH);

        float r = pillH * 0.5f;
        c.drawRoundRect(hudRect, r, r, pillBgPaint);
        strokePaint.setStrokeWidth(1.5f);
        c.drawRoundRect(hudRect, r, r, strokePaint);

        dotPaint.setColor(telemetry.lowMemory ? PostlainThemeTokens.WARNING : telemetry.thermalColor());
        float dotR = Math.max(5f, pillH * 0.13f);
        c.drawCircle(hudRect.left + 18f, hudRect.centerY(), dotR, dotPaint);

        float ty = hudRect.centerY() - (hudTextPaint.ascent() + hudTextPaint.descent()) * 0.5f;
        hudTextPaint.setColor(PostlainThemeTokens.TEXT_PRIMARY);
        c.drawText(full, hudRect.left + 34f, ty, hudTextPaint);
    }

    private static String ellipsize(String s, int maxChars) {
        if (s == null) return "";
        if (s.length() <= maxChars) return s;
        return s.substring(0, Math.max(0, maxChars - 1)) + "\u2026";
    }

    private void dispatchQuickControl(QuickControl qc) {
        if (quickListener == null) return;
        switch (qc) {
            case DND:
                quickListener.onToggleDnd();
                break;
            case PERF_HUD:
                quickListener.onTogglePerfHud();
                break;
            case MUTE:
                quickListener.onToggleMute();
                break;
            case BRIGHTNESS_DOWN:
                quickListener.onStepBrightness(-BRIGHTNESS_STEP_PERCENT);
                break;
            case BRIGHTNESS_UP:
                quickListener.onStepBrightness(BRIGHTNESS_STEP_PERCENT);
                break;
        }
    }

    @Override public boolean onTouchEvent(MotionEvent event) {
        if (event.getAction() == MotionEvent.ACTION_UP) {
            float x = event.getX();
            float y = event.getY();
            for (int i = 0; i < hitBoxes.length; i++) {
                if (hitBoxes[i].contains(x, y)) {
                    focusRow = ROW_RIBBON;
                    focusIndex = i;
                    invalidate();
                    if (listener != null) listener.onAction(actions.get(i));
                    return true;
                }
            }
            for (int i = 0; i < quickHitBoxes.length; i++) {
                if (quickHitBoxes[i].contains(x, y)) {
                    focusRow = ROW_QUICK;
                    quickFocusIndex = i;
                    invalidate();
                    dispatchQuickControl(quickControls[i]);
                    return true;
                }
            }
            if (!notifRect.isEmpty() && notifRect.contains(x, y)) {
                if (quickListener != null) {
                    quickListener.onOpenNotifications();
                } else if (listener != null) {
                    listener.onAction(IntentAction.NOTIFICATION);
                }
                return true;
            }
            if (hudRect.contains(x, y)) {
                // Tapping telemetry pill toggles pinned corner Perf HUD without dismissing
                if (quickListener != null) quickListener.onTogglePerfHud();
                return true;
            }
            if (listener != null) listener.onDismiss();
            return true;
        }
        return true;
    }

    @Override public boolean onKeyDown(int keyCode, KeyEvent event) {
        switch (keyCode) {
            case KeyEvent.KEYCODE_DPAD_LEFT:
                if (focusRow == ROW_QUICK) {
                    int count = quickControls.length;
                    quickFocusIndex = (quickFocusIndex - 1 + count) % count;
                    invalidate();
                } else {
                    setFocusIndex(focusIndex - 1);
                }
                return true;
            case KeyEvent.KEYCODE_DPAD_RIGHT:
                if (focusRow == ROW_QUICK) {
                    int count = quickControls.length;
                    quickFocusIndex = (quickFocusIndex + 1) % count;
                    invalidate();
                } else {
                    setFocusIndex(focusIndex + 1);
                }
                return true;
            case KeyEvent.KEYCODE_DPAD_UP:
                if (focusRow == ROW_RIBBON) {
                    focusRow = ROW_QUICK;
                    quickFocusIndex = Math.round(
                        (focusIndex / (float) Math.max(1, actions.size() - 1)) * (quickControls.length - 1)
                    );
                    invalidate();
                }
                return true;
            case KeyEvent.KEYCODE_DPAD_DOWN:
                if (focusRow == ROW_QUICK) {
                    focusRow = ROW_RIBBON;
                    focusIndex = Math.round(
                        (quickFocusIndex / (float) Math.max(1, quickControls.length - 1)) * (actions.size() - 1)
                    );
                    invalidate();
                }
                return true;
            case KeyEvent.KEYCODE_DPAD_CENTER:
            case KeyEvent.KEYCODE_ENTER:
            case KeyEvent.KEYCODE_BUTTON_A:
                if (focusRow == ROW_QUICK) {
                    dispatchQuickControl(quickControls[quickFocusIndex]);
                } else if (listener != null) {
                    listener.onAction(actions.get(focusIndex));
                }
                return true;
            case KeyEvent.KEYCODE_BACK:
            case KeyEvent.KEYCODE_BUTTON_B:
                if (listener != null) listener.onDismiss();
                return true;
            default:
                return super.onKeyDown(keyCode, event);
        }
    }
}
