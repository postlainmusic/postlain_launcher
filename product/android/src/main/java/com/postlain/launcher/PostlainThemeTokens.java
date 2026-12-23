package com.postlain.launcher;

import android.graphics.Color;
import android.view.animation.Interpolator;
import android.view.animation.PathInterpolator;

/**
 * Canonical V1 Default/Free Theme tokens for POSTLAIN Android Odyssey UI.
 * Matches product/application/design_tokens.hpp (#050509, #2358E8, #6938EF).
 * Themes consume semantic roles only; they never own navigation, state, or permissions.
 */
final class PostlainThemeTokens {
    enum MotionQuality {
        FULL,
        BALANCED,
        ESSENTIAL,
        REDUCED_MOTION
    }

    static final String THEME_ID = "postlain.theme.default.obsidian";
    static final int THEME_VERSION = 1;

    // Core approved palette (ARGB)
    static final int DEEP_BLACK = 0xFF050509;
    static final int SURFACE_BASE = 0xFF070B14;
    static final int SURFACE_GLASS = 0xCC0D1322;
    static final int SURFACE_ELEVATED = 0xE6141C32;
    static final int SURFACE_PANEL_FILL = 0xB81E2A42;
    static final int SURFACE_TILE_FILL = 0xFF1A253B;
    static final int SURFACE_ICON_CIRCLE = 0x7A111A2B;
    static final int SURFACE_GLASS_EDGE = 0x2ADCE7FF;
    static final int SURFACE_GLASS_EDGE_CONTRAST = 0xFFBAC7DD;
    static final int ELECTRIC_BLUE = 0xFF2358E8;
    static final int COSMIC_PURPLE = 0xFF6938EF;
    static final int TEXT_PRIMARY = 0xFFFAFBFF;
    static final int TEXT_SECONDARY = 0xFFC4CDE2;
    static final int TEXT_DARK = 0xFF0B1020;
    static final int FOCUS_RING_DEFAULT = 0xFFE6ECFF;
    static final int FOCUS_RING_HIGH_CONTRAST = 0xFFFFFFFF;
    static final int FOCUS_RING_GLOW_COLOR = 0x42B8C7FF;
    static final int DANGER = 0xFFFF5C70;
    static final int SUCCESS = 0xFF4BE0A8;
    static final int WARNING = 0xFFFFC178;

    // Elevation & bloom alphas (0..255)
    static final int BLOOM_ALPHA_SUBTLE = 0x26;   // ~15%
    static final int BLOOM_ALPHA_AMBIENT = 0x38;  // ~22%
    static final int BLOOM_ALPHA_FOCUS = 0x42;    // ~26%
    static final int ELEVATION_SCRIM_ALPHA = 0xB8; // ~72%

    // Focus ring geometry factors (relative to min(width, height) unit)
    static final float FOCUS_RING_WIDTH_FACTOR = 0.0042f;
    static final float FOCUS_RING_GLOW_WIDTH_FACTOR = 0.0090f;
    static final float FOCUS_RING_OUTSET_FACTOR = 0.0055f;
    static final float FOCUS_RING_INSET_FACTOR = 0.0020f;

    // Editorial letter-spacing constants (em)
    static final float LETTER_SPACING_BRAND = 0.24f;
    static final float LETTER_SPACING_KICKER = 0.16f;
    static final float LETTER_SPACING_SECTION = 0.12f;
    static final float LETTER_SPACING_HEADLINE = -0.015f;
    static final float LETTER_SPACING_BODY = 0.0f;

    // Surface blur hint & hero scrim alphas
    static final float SURFACE_BLUR_HINT_DP = 18f;
    static final float HERO_SCRIM_ALPHA = 0.72f;
    static final float HERO_SCRIM_MID_ALPHA = 0.46f;
    static final float HERO_SCRIM_BOTTOM_ALPHA = 0.90f;

    private static final int[] PALETTE_ACCENTS = new int[] {
        0xFFB8C7FF, // Obsidian / Default
        0xFF89F3DC, // Aurora
        0xFFFFC191, // Ember
        0xFFEEF2FF  // Monochrome
    };

    private static final Interpolator EASE_OUT = new PathInterpolator(0.22f, 1.0f, 0.36f, 1.0f);
    private static final Interpolator HERO_CROSSFADE = new PathInterpolator(0.20f, 0.0f, 0.0f, 1.0f);
    private static final Interpolator PRESS = new PathInterpolator(0.30f, 0.0f, 0.20f, 1.0f);

    private PostlainThemeTokens() {}

    static int accentForPalette(int paletteIndex) {
        return PALETTE_ACCENTS[paletteIndex & 3];
    }

    static int mutedText(boolean highContrast) {
        return highContrast ? TEXT_PRIMARY : TEXT_SECONDARY;
    }

    static int withAlpha(int argb, int alpha) {
        int a = Math.max(0, Math.min(255, alpha));
        return (a << 24) | (argb & 0x00FFFFFF);
    }

    static int heroScrimColor(int baseRgb, float alpha) {
        int a = Math.round(Math.max(0f, Math.min(1f, alpha)) * 255f);
        return withAlpha(baseRgb, a);
    }

    static int focusRingColor(boolean highContrast, int accent) {
        return highContrast ? FOCUS_RING_HIGH_CONTRAST : FOCUS_RING_DEFAULT;
    }

    static int focusGlowColor(boolean highContrast, int accent) {
        if (highContrast) return 0;
        return withAlpha(accent != 0 ? accent : FOCUS_RING_GLOW_COLOR, BLOOM_ALPHA_FOCUS);
    }

    static int mix(int a, int b, float t) {
        float clamped = Math.max(0f, Math.min(1f, t));
        float inv = 1f - clamped;
        int r = Math.round(Color.red(a) * inv + Color.red(b) * clamped);
        int g = Math.round(Color.green(a) * inv + Color.green(b) * clamped);
        int bl = Math.round(Color.blue(a) * inv + Color.blue(b) * clamped);
        return Color.argb(255, r, g, bl);
    }

    static int heroBackdropColor(int dominantArtworkColor) {
        if (dominantArtworkColor == 0) {
            return mix(DEEP_BLACK, ELECTRIC_BLUE, 0.16f);
        }
        return mix(DEEP_BLACK, dominantArtworkColor | 0xFF000000, 0.28f);
    }

    static MotionQuality resolveMotionQuality(boolean reducedMotion, int thermalSeverity) {
        if (reducedMotion) return MotionQuality.REDUCED_MOTION;
        if (thermalSeverity >= 3) return MotionQuality.ESSENTIAL;
        if (thermalSeverity >= 2) return MotionQuality.BALANCED;
        return MotionQuality.FULL;
    }

    static float surfaceBlurHint(MotionQuality quality) {
        switch (quality) {
            case REDUCED_MOTION: return 0f;
            case ESSENTIAL: return SURFACE_BLUR_HINT_DP * 0.35f;
            case BALANCED: return SURFACE_BLUR_HINT_DP * 0.65f;
            case FULL:
            default: return SURFACE_BLUR_HINT_DP;
        }
    }

    static long enterDurationMs(MotionQuality quality) {
        switch (quality) {
            case REDUCED_MOTION: return 0L;
            case ESSENTIAL: return 100L;
            case BALANCED: return 160L;
            case FULL:
            default: return 220L;
        }
    }

    static long heroDurationMs(MotionQuality quality) {
        switch (quality) {
            case REDUCED_MOTION: return 0L;
            case ESSENTIAL: return 100L;
            case BALANCED: return 160L;
            case FULL:
            default: return 220L;
        }
    }

    static long pressDownDurationMs(MotionQuality quality) {
        return quality == MotionQuality.REDUCED_MOTION ? 0L : 65L;
    }

    static long pressUpDurationMs(MotionQuality quality) {
        switch (quality) {
            case REDUCED_MOTION: return 0L;
            case ESSENTIAL: return 90L;
            case BALANCED: return 120L;
            case FULL:
            default: return 140L;
        }
    }

    static Interpolator easeOutInterpolator() {
        return EASE_OUT;
    }

    static Interpolator heroCrossfadeInterpolator() {
        return HERO_CROSSFADE;
    }

    static Interpolator pressInterpolator() {
        return PRESS;
    }

    /** Pure ease-out cubic approximation of (0.22, 1.0, 0.36, 1.0) for non-Android math/tests. */
    static float easeOutCubicBezier(float t) {
        float x = Math.max(0f, Math.min(1f, t));
        float inv = 1f - x;
        return 1f - inv * inv * inv;
    }
}
