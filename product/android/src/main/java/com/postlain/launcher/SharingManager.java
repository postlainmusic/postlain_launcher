package com.postlain.launcher;

import android.content.Context;
import android.content.Intent;
import android.net.Uri;
import java.security.SecureRandom;
import java.util.ArrayList;
import java.util.Collections;
import java.util.List;
import java.util.concurrent.CopyOnWriteArrayList;

/**
 * PT-18 Adaptive Sharing manager.
 * Combines Android system chooser sharing for local files/text with revocable
 * friend/guest share records synchronized via POSTLAIN backend when online.
 */
final class SharingManager {
    enum Audience {
        FRIEND("friend"),
        GUEST("guest");
        final String wire;
        Audience(String wire) { this.wire = wire; }
    }

    static final class ShareRecord {
        final String shareId;
        final Audience audience;
        final String targetType;
        final long expiresAtEpochSec;
        volatile boolean revoked;

        ShareRecord(String shareId, Audience audience, String targetType, long expiresAtEpochSec) {
            this.shareId = shareId;
            this.audience = audience;
            this.targetType = targetType;
            this.expiresAtEpochSec = expiresAtEpochSec;
        }
    }

    private static final SecureRandom RNG = new SecureRandom();
    private final CopyOnWriteArrayList<ShareRecord> localRecords = new CopyOnWriteArrayList<>();

    ShareRecord createLocalDraft(Audience audience, String targetType, long ttlSec) {
        byte[] idBytes = new byte[8];
        RNG.nextBytes(idBytes);
        StringBuilder sb = new StringBuilder(16);
        for (byte b : idBytes) sb.append(String.format("%02x", b));
        long nowSec = System.currentTimeMillis() / 1000L;
        long boundedTtl = Math.max(60L, Math.min(30L * 24L * 3600L, ttlSec));
        ShareRecord record = new ShareRecord(sb.toString(), audience, targetType, nowSec + boundedTtl);
        localRecords.add(0, record);
        return record;
    }

    boolean revokeLocal(String shareId) {
        if (shareId == null) return false;
        for (ShareRecord r : localRecords) {
            if (shareId.equals(r.shareId)) {
                r.revoked = true;
                return true;
            }
        }
        return false;
    }

    List<ShareRecord> activeRecords() {
        long nowSec = System.currentTimeMillis() / 1000L;
        ArrayList<ShareRecord> out = new ArrayList<>();
        for (ShareRecord r : localRecords) {
            if (!r.revoked && r.expiresAtEpochSec > nowSec) out.add(r);
        }
        return Collections.unmodifiableList(out);
    }

    static void shareTextViaChooser(Context ctx, String title, String text) {
        Intent i = new Intent(Intent.ACTION_SEND);
        i.setType("text/plain");
        i.putExtra(Intent.EXTRA_SUBJECT, title);
        i.putExtra(Intent.EXTRA_TEXT, text);
        ctx.startActivity(Intent.createChooser(i, title));
    }

    static void shareUriViaChooser(Context ctx, String title, Uri uri, String mimeType) {
        Intent i = new Intent(Intent.ACTION_SEND);
        i.setType(mimeType == null || mimeType.isEmpty() ? "*/*" : mimeType);
        i.putExtra(Intent.EXTRA_STREAM, uri);
        i.addFlags(Intent.FLAG_GRANT_READ_URI_PERMISSION);
        i.setClipData(android.content.ClipData.newRawUri(title, uri));
        ctx.startActivity(Intent.createChooser(i, title));
    }
}
