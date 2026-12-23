package com.postlain.launcher;

import android.content.Context;
import android.content.SharedPreferences;
import android.net.Uri;
import androidx.media3.common.C;
import androidx.media3.common.MediaItem;
import androidx.media3.common.MimeTypes;
import androidx.media3.common.PlaybackException;
import androidx.media3.common.Player;
import androidx.media3.common.TrackSelectionOverride;
import androidx.media3.common.Tracks;
import androidx.media3.exoplayer.ExoPlayer;
import androidx.media3.session.MediaSession;
import androidx.media3.ui.PlayerView;
import java.util.ArrayList;
import java.util.Collections;
import java.util.List;

/**
 * Local SAF-only Media3/MediaCodec player for Studio (Cinema + Music).
 * Preserves playback position per URI, manages local queue, supports audio/subtitle
 * track selection and optional sidecar SRT/VTT subtitles. Never scans storage.
 */
final class StudioMediaPlayer {
    interface Listener {
        void onStateChanged(boolean playing, long positionMs, long durationMs);
        void onError(String message);
        void onTracksChanged(List<TrackEntry> audioTracks, List<TrackEntry> textTracks);
    }

    static final class TrackEntry {
        final int groupIndex;
        final int trackIndex;
        final String label;
        final boolean selected;
        TrackEntry(int groupIndex, int trackIndex, String label, boolean selected) {
            this.groupIndex = groupIndex;
            this.trackIndex = trackIndex;
            this.label = label;
            this.selected = selected;
        }
    }

    private static final String PREFS = "postlain_studio_media";
    private static final String KEY_LAST_URI = "last_uri";
    private static final String PREFIX_POS = "pos_";
    private static final long SEEK_STEP_MS = 10_000L;

    private final Context context;
    private SharedPreferences prefs;
    private final Listener listener;
    private ExoPlayer player;
    private MediaSession session;
    private final List<Uri> queue = new ArrayList<>();
    private Uri currentUri;
    private Tracks lastTracks = Tracks.EMPTY;

    StudioMediaPlayer(Context context, Listener listener) {
        this.context = context.getApplicationContext();
        this.prefs = this.context.getSharedPreferences(PREFS, Context.MODE_PRIVATE);
        this.listener = listener;
    }

    void usePreferences(SharedPreferences scopedPrefs) {
        if (scopedPrefs != null) this.prefs = scopedPrefs;
    }

    void ensureCreated() {
        if (player != null) return;
        player = new ExoPlayer.Builder(context).build();
        player.addListener(new Player.Listener() {
            @Override public void onIsPlayingChanged(boolean isPlaying) {
                if (!isPlaying) savePosition();
                notifyState();
            }
            @Override public void onPlaybackStateChanged(int playbackState) {
                if (playbackState == Player.STATE_ENDED || playbackState == Player.STATE_READY) {
                    savePosition();
                }
                notifyState();
            }
            @Override public void onMediaItemTransition(MediaItem mediaItem, int reason) {
                if (mediaItem != null && mediaItem.localConfiguration != null) {
                    currentUri = mediaItem.localConfiguration.uri;
                    prefs.edit().putString(KEY_LAST_URI, currentUri.toString()).apply();
                }
                notifyState();
            }
            @Override public void onTracksChanged(Tracks tracks) {
                lastTracks = tracks;
                dispatchTracks(tracks);
            }
            @Override public void onPlayerError(PlaybackException error) {
                if (listener != null) {
                    listener.onError(error.getErrorCodeName() + ": " + error.getMessage());
                }
            }
        });
        session = new MediaSession.Builder(context, player).setId("postlain_studio_session").build();
    }

    void attachView(PlayerView view) {
        ensureCreated();
        view.setPlayer(player);
    }

    void playUri(Uri uri, Uri optionalSubtitleUri) {
        if (uri == null) return;
        ensureCreated();
        savePosition();
        currentUri = uri;
        MediaItem.Builder itemBuilder = new MediaItem.Builder().setUri(uri);
        if (optionalSubtitleUri != null) {
            String mime = optionalSubtitleUri.toString().toLowerCase().endsWith(".vtt")
                ? MimeTypes.TEXT_VTT : MimeTypes.APPLICATION_SUBRIP;
            MediaItem.SubtitleConfiguration sub = new MediaItem.SubtitleConfiguration.Builder(optionalSubtitleUri)
                .setMimeType(mime)
                .setSelectionFlags(C.SELECTION_FLAG_DEFAULT)
                .build();
            itemBuilder.setSubtitleConfigurations(Collections.singletonList(sub));
        }
        MediaItem item = itemBuilder.build();
        player.setMediaItem(item);
        player.prepare();
        long resumeMs = savedPosition(uri);
        if (resumeMs > 2_000L) player.seekTo(resumeMs);
        prefs.edit().putString(KEY_LAST_URI, uri.toString()).apply();
        player.play();
    }

    void setQueue(List<Uri> uris, int startIndex) {
        queue.clear();
        if (uris != null) queue.addAll(uris);
        if (queue.isEmpty()) return;
        ensureCreated();
        int idx = Math.max(0, Math.min(startIndex, queue.size() - 1));
        ArrayList<MediaItem> items = new ArrayList<>();
        for (Uri u : queue) items.add(MediaItem.fromUri(u));
        currentUri = queue.get(idx);
        prefs.edit().putString(KEY_LAST_URI, currentUri.toString()).apply();
        player.setMediaItems(items, idx, savedPosition(currentUri));
        player.prepare();
        player.play();
    }

    void pause() {
        if (player == null) return;
        savePosition();
        player.pause();
    }

    void resume() {
        if (player == null) return;
        player.play();
    }

    boolean isPlaying() {
        return player != null && player.isPlaying();
    }

    Uri currentUri() {
        return currentUri;
    }

    int currentMediaItemIndex() {
        return player == null ? -1 : player.getCurrentMediaItemIndex();
    }

    long currentPositionMs() {
        return player == null ? 0L : Math.max(0L, player.getCurrentPosition());
    }

    long durationMs() {
        return player == null ? 0L : Math.max(0L, player.getDuration());
    }

    void togglePlayPause() {
        if (player == null) return;
        if (player.isPlaying()) player.pause();
        else player.play();
    }

    void seekRelative(long deltaMs) {
        if (player == null) return;
        long next = Math.max(0L, Math.min(Math.max(0L, player.getDuration()), player.getCurrentPosition() + deltaMs));
        player.seekTo(next);
        savePosition();
        notifyState();
    }

    void seekForward() { seekRelative(SEEK_STEP_MS); }
    void seekBackward() { seekRelative(-SEEK_STEP_MS); }

    void next() {
        if (player != null && player.hasNextMediaItem()) {
            savePosition();
            player.seekToNextMediaItem();
        }
    }

    void previous() {
        if (player != null && player.hasPreviousMediaItem()) {
            savePosition();
            player.seekToPreviousMediaItem();
        }
    }

    void selectTrack(int groupIndex, int trackIndex) {
        if (player == null) return;
        List<Tracks.Group> groups = lastTracks.getGroups();
        if (groupIndex < 0 || groupIndex >= groups.size()) return;
        Tracks.Group group = groups.get(groupIndex);
        TrackSelectionOverride override = new TrackSelectionOverride(group.getMediaTrackGroup(), trackIndex);
        player.setTrackSelectionParameters(
            player.getTrackSelectionParameters().buildUpon().setOverrideForType(override).build()
        );
    }

    void clearSavedPositions() {
        SharedPreferences.Editor edit = prefs.edit().remove(KEY_LAST_URI);
        for (String key : prefs.getAll().keySet()) {
            if (key.startsWith(PREFIX_POS)) edit.remove(key);
        }
        edit.apply();
    }

    void savePosition() {
        if (player == null || currentUri == null) return;
        long pos = Math.max(0L, player.getCurrentPosition());
        long dur = Math.max(0L, player.getDuration());
        if (dur > 0 && pos >= dur - 3_000L) pos = 0L;
        prefs.edit().putLong(PREFIX_POS + currentUri.toString().hashCode(), pos).apply();
    }

    long savedPosition(Uri uri) {
        if (uri == null) return 0L;
        return Math.max(0L, prefs.getLong(PREFIX_POS + uri.toString().hashCode(), 0L));
    }

    String lastUri() {
        return prefs.getString(KEY_LAST_URI, "");
    }

    void release() {
        savePosition();
        if (session != null) { session.release(); session = null; }
        if (player != null) { player.release(); player = null; }
    }

    private void notifyState() {
        if (listener == null || player == null) return;
        listener.onStateChanged(player.isPlaying(), player.getCurrentPosition(), Math.max(0L, player.getDuration()));
    }

    private void dispatchTracks(Tracks tracks) {
        if (listener == null) return;
        ArrayList<TrackEntry> audio = new ArrayList<>();
        ArrayList<TrackEntry> text = new ArrayList<>();
        List<Tracks.Group> groups = tracks.getGroups();
        for (int g = 0; g < groups.size(); g++) {
            Tracks.Group group = groups.get(g);
            int type = group.getType();
            if (type != C.TRACK_TYPE_AUDIO && type != C.TRACK_TYPE_TEXT) continue;
            for (int t = 0; t < group.length; t++) {
                String lang = group.getTrackFormat(t).language;
                String lbl = group.getTrackFormat(t).label;
                String name = (lbl != null && !lbl.isEmpty()) ? lbl : ((lang != null && !lang.isEmpty()) ? lang : ("Track " + (t + 1)));
                TrackEntry entry = new TrackEntry(g, t, name, group.isTrackSelected(t));
                if (type == C.TRACK_TYPE_AUDIO) audio.add(entry);
                else text.add(entry);
            }
        }
        listener.onTracksChanged(audio, text);
    }
}
