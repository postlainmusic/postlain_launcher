package com.postlain.launcher;

import android.app.Notification;
import android.service.notification.NotificationListenerService;
import android.service.notification.StatusBarNotification;
import java.util.ArrayDeque;
import java.util.ArrayList;
import java.util.Collections;
import java.util.HashSet;
import java.util.List;
import java.util.Set;
import java.util.concurrent.CopyOnWriteArraySet;

/**
 * Consent-bound notification listener for the Gaming Overlay.
 * Active only when the user manually enables Notification Access in Android Settings.
 * Keeps a bounded in-memory ring; cleared immediately on logout or revoke.
 */
public final class PostlainNotificationListener extends NotificationListenerService {
    interface Listener {
        void onNotificationsChanged();
    }

    static final class Item {
        final String key;
        final String pkg;
        final String title;
        final String text;
        final long postedAt;
        Item(String key, String pkg, String title, String text, long postedAt) {
            this.key = key;
            this.pkg = pkg;
            this.title = title;
            this.text = text;
            this.postedAt = postedAt;
        }
    }

    private static final int MAX_ITEMS = 24;
    private static final int MAX_TITLE_LEN = 64;
    private static final int MAX_TEXT_LEN = 120;
    private static final ArrayDeque<Item> RING = new ArrayDeque<>();
    private static final Set<String> PRIORITY_PACKAGES = new HashSet<>();
    private static final CopyOnWriteArraySet<Listener> LISTENERS = new CopyOnWriteArraySet<>();
    private static volatile boolean connected;

    static boolean isConnected() { return connected; }

    static void addListener(Listener listener) {
        if (listener != null) LISTENERS.add(listener);
    }

    static void removeListener(Listener listener) {
        if (listener != null) LISTENERS.remove(listener);
    }

    static void setPriorityPackages(Set<String> pkgs) {
        synchronized (PRIORITY_PACKAGES) {
            PRIORITY_PACKAGES.clear();
            if (pkgs != null) PRIORITY_PACKAGES.addAll(pkgs);
        }
        notifyListeners();
    }

    static List<Item> snapshot(boolean priorityOnly) {
        synchronized (RING) {
            if (!priorityOnly) return new ArrayList<>(RING);
            ArrayList<Item> out = new ArrayList<>();
            synchronized (PRIORITY_PACKAGES) {
                for (Item item : RING) {
                    if (PRIORITY_PACKAGES.contains(item.pkg)) out.add(item);
                }
            }
            return Collections.unmodifiableList(out);
        }
    }

    static int priorityCount() {
        return snapshot(true).size();
    }

    static void clearAll() {
        synchronized (RING) {
            RING.clear();
        }
        notifyListeners();
    }

    private static void notifyListeners() {
        for (Listener listener : LISTENERS) {
            try {
                listener.onNotificationsChanged();
            } catch (RuntimeException ignored) {}
        }
    }

    private static String truncate(String value, int maxLen) {
        if (value == null) return "";
        String trimmed = value.trim();
        if (trimmed.length() <= maxLen) return trimmed;
        return trimmed.substring(0, Math.max(0, maxLen - 1)) + "\u2026";
    }

    @Override public void onListenerConnected() {
        connected = true;
        notifyListeners();
    }

    @Override public void onListenerDisconnected() {
        connected = false;
        clearAll();
    }

    @Override public void onNotificationPosted(StatusBarNotification sbn) {
        if (sbn == null || sbn.isOngoing()) return;
        String pkg = sbn.getPackageName();
        if (getPackageName().equals(pkg)) return;
        Notification n = sbn.getNotification();
        if (n == null || n.extras == null) return;
        CharSequence t = n.extras.getCharSequence(Notification.EXTRA_TITLE);
        CharSequence b = n.extras.getCharSequence(Notification.EXTRA_TEXT);
        if (b == null || b.toString().trim().isEmpty()) {
            b = n.extras.getCharSequence(Notification.EXTRA_BIG_TEXT);
        }
        String title = truncate(t == null ? "" : t.toString(), MAX_TITLE_LEN);
        String text = truncate(b == null ? "" : b.toString(), MAX_TEXT_LEN);
        if (title.isEmpty() && text.isEmpty()) return;
        Item item = new Item(sbn.getKey(), pkg, title, text, sbn.getPostTime());
        synchronized (RING) {
            RING.removeIf(existing -> existing.key.equals(item.key));
            RING.addFirst(item);
            while (RING.size() > MAX_ITEMS) RING.removeLast();
        }
        notifyListeners();
    }

    @Override public void onNotificationRemoved(StatusBarNotification sbn) {
        if (sbn == null) return;
        String key = sbn.getKey();
        boolean removed;
        synchronized (RING) {
            removed = RING.removeIf(existing -> existing.key.equals(key));
        }
        if (removed) notifyListeners();
    }
}
