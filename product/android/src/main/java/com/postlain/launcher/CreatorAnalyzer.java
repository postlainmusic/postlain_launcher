package com.postlain.launcher;

import android.content.Context;
import android.media.MediaExtractor;
import android.media.MediaFormat;
import android.media.MediaMetadataRetriever;
import android.net.Uri;
import java.io.ByteArrayOutputStream;
import java.io.InputStream;
import org.json.JSONObject;

/**
 * PT-19 Creator Intelligence Android analyzer (non-destructive, SAF-only).
 * Probes video/audio metadata and basic signal metrics without modifying source files.
 */
final class CreatorAnalyzer {
    private static final int MAX_WAV_BYTES = 32 * 1024 * 1024;

    private CreatorAnalyzer() {}

    static native String nativeAnalyzeWavBytes(byte[] wavBytes);

    static JSONObject analyzeWavBytes(byte[] wavBytes) {
        if (wavBytes == null || wavBytes.length <= 12) {
            try { return new JSONObject().put("error", "truncated_wav"); }
            catch (Exception ignored) { return new JSONObject(); }
        }
        try {
            String raw = nativeAnalyzeWavBytes(wavBytes);
            return raw == null || raw.isEmpty()
                ? new JSONObject().put("error", "empty_native_result")
                : new JSONObject(raw);
        } catch (UnsatisfiedLinkError e) {
            try { return new JSONObject().put("error", "native_unavailable"); }
            catch (Exception ignored) { return new JSONObject(); }
        } catch (Exception e) {
            try { return new JSONObject().put("error", e.getMessage() == null ? "parse_error" : e.getMessage()); }
            catch (Exception ignored) { return new JSONObject(); }
        }
    }

    static JSONObject analyzeUri(Context context, Uri uri) throws Exception {
        JSONObject report = new JSONObject();
        report.put("uri", uri.toString());
        report.put("nonDestructive", true);

        String detectedMime = "";
        MediaMetadataRetriever mmr = new MediaMetadataRetriever();
        try {
            mmr.setDataSource(context, uri);
            detectedMime = orEmpty(mmr.extractMetadata(MediaMetadataRetriever.METADATA_KEY_MIMETYPE));
            report.put("mimeType", detectedMime);
            report.put("durationMs", parseLong(mmr.extractMetadata(MediaMetadataRetriever.METADATA_KEY_DURATION)));
            report.put("bitrateBps", parseLong(mmr.extractMetadata(MediaMetadataRetriever.METADATA_KEY_BITRATE)));
            report.put("width", parseInt(mmr.extractMetadata(MediaMetadataRetriever.METADATA_KEY_VIDEO_WIDTH)));
            report.put("height", parseInt(mmr.extractMetadata(MediaMetadataRetriever.METADATA_KEY_VIDEO_HEIGHT)));
            report.put("rotationDeg", parseInt(mmr.extractMetadata(MediaMetadataRetriever.METADATA_KEY_VIDEO_ROTATION)));
            report.put("hasVideo", "yes".equalsIgnoreCase(mmr.extractMetadata(MediaMetadataRetriever.METADATA_KEY_HAS_VIDEO)));
            report.put("hasAudio", "yes".equalsIgnoreCase(mmr.extractMetadata(MediaMetadataRetriever.METADATA_KEY_HAS_AUDIO)));
        } finally {
            mmr.release();
        }

        MediaExtractor extractor = new MediaExtractor();
        try {
            extractor.setDataSource(context, uri, null);
            int tracks = extractor.getTrackCount();
            report.put("trackCount", tracks);
            for (int i = 0; i < tracks; i++) {
                MediaFormat fmt = extractor.getTrackFormat(i);
                String mime = fmt.getString(MediaFormat.KEY_MIME);
                if (mime == null) continue;
                if (mime.startsWith("video/")) {
                    report.put("videoCodec", mime);
                    if (fmt.containsKey(MediaFormat.KEY_FRAME_RATE)) {
                        report.put("videoFps", fmt.getInteger(MediaFormat.KEY_FRAME_RATE));
                    }
                } else if (mime.startsWith("audio/")) {
                    report.put("audioCodec", mime);
                    if (fmt.containsKey(MediaFormat.KEY_SAMPLE_RATE)) {
                        report.put("audioSampleRateHz", fmt.getInteger(MediaFormat.KEY_SAMPLE_RATE));
                    }
                    if (fmt.containsKey(MediaFormat.KEY_CHANNEL_COUNT)) {
                        report.put("audioChannels", fmt.getInteger(MediaFormat.KEY_CHANNEL_COUNT));
                    }
                }
            }
        } finally {
            extractor.release();
        }

        String lowerMime = detectedMime.toLowerCase();
        String lowerUri = uri.toString().toLowerCase();
        if (lowerMime.contains("wav") || lowerUri.endsWith(".wav")) {
            byte[] wav = readBoundedBytes(context, uri, MAX_WAV_BYTES);
            if (wav != null && wav.length > 12) {
                report.put("wavAnalysis", analyzeWavBytes(wav));
            }
        }
        return report;
    }

    private static byte[] readBoundedBytes(Context context, Uri uri, int maxBytes) {
        try (InputStream in = context.getContentResolver().openInputStream(uri)) {
            if (in == null) return null;
            ByteArrayOutputStream out = new ByteArrayOutputStream(Math.min(64 * 1024, maxBytes));
            byte[] buf = new byte[16 * 1024];
            int total = 0;
            int n;
            while ((n = in.read(buf)) > 0) {
                if (total + n > maxBytes) {
                    return null;
                }
                out.write(buf, 0, n);
                total += n;
            }
            return out.toByteArray();
        } catch (Exception ignored) {
            return null;
        }
    }

    private static String orEmpty(String s) { return s == null ? "" : s; }
    private static long parseLong(String s) {
        if (s == null) return 0L;
        try { return Long.parseLong(s.trim()); } catch (NumberFormatException e) { return 0L; }
    }
    private static int parseInt(String s) {
        if (s == null) return 0;
        try { return Integer.parseInt(s.trim()); } catch (NumberFormatException e) { return 0; }
    }
}
