package com.postlain.launcher;

import java.io.ByteArrayOutputStream;
import java.io.DataOutputStream;
import java.net.DatagramPacket;
import java.net.DatagramSocket;
import java.net.InetAddress;
import java.nio.charset.StandardCharsets;
import javax.crypto.Mac;
import javax.crypto.spec.SecretKeySpec;

/**
 * PT-17 Continuity LAN-first client (Android -> Windows).
 * Sends compact HMAC-SHA256-authenticated UDP packets for low-latency
 * phone-as-controller input and game/media handoff intents.
 */
final class ContinuityLanClient {
    static final int DEFAULT_PORT = 47800;
    private static final byte VERSION = 1;
    static final byte TYPE_INPUT = 1;
    static final byte TYPE_HANDOFF = 2;

    private final byte[] sessionKey;
    private final String peerHost;
    private final int peerPort;
    private int sequence = 1;

    ContinuityLanClient(byte[] sessionKey, String peerHost, int peerPort) {
        if (sessionKey == null || sessionKey.length < 16) {
            throw new IllegalArgumentException("sessionKey must be at least 16 bytes");
        }
        if (peerHost == null || peerHost.isEmpty()) {
            throw new IllegalArgumentException("peerHost required");
        }
        if (peerPort <= 0 || peerPort > 65535) {
            throw new IllegalArgumentException("invalid peerPort");
        }
        this.sessionKey = sessionKey.clone();
        this.peerHost = peerHost;
        this.peerPort = peerPort;
    }

    byte[] buildInputPacket(int buttonsMask, float lx, float ly, float rx, float ry) throws Exception {
        ByteArrayOutputStream body = new ByteArrayOutputStream(28);
        DataOutputStream dos = new DataOutputStream(body);
        dos.writeByte(VERSION);
        dos.writeByte(TYPE_INPUT);
        dos.writeInt(sequence++);
        dos.writeInt(buttonsMask);
        dos.writeShort(clampAxis(lx));
        dos.writeShort(clampAxis(ly));
        dos.writeShort(clampAxis(rx));
        dos.writeShort(clampAxis(ry));
        dos.flush();
        return signPacket(body.toByteArray());
    }

    byte[] buildHandoffPacket(String targetType, String targetId) throws Exception {
        byte[] typeBytes = safeBytes(targetType, 32);
        byte[] idBytes = safeBytes(targetId, 160);
        ByteArrayOutputStream body = new ByteArrayOutputStream(8 + typeBytes.length + idBytes.length);
        DataOutputStream dos = new DataOutputStream(body);
        dos.writeByte(VERSION);
        dos.writeByte(TYPE_HANDOFF);
        dos.writeInt(sequence++);
        dos.writeByte(typeBytes.length);
        dos.write(typeBytes);
        dos.writeShort(idBytes.length);
        dos.write(idBytes);
        dos.flush();
        return signPacket(body.toByteArray());
    }

    void sendPacket(byte[] packet) throws Exception {
        InetAddress addr = InetAddress.getByName(peerHost);
        try (DatagramSocket socket = new DatagramSocket()) {
            socket.send(new DatagramPacket(packet, packet.length, addr, peerPort));
        }
    }

    private byte[] signPacket(byte[] payload) throws Exception {
        Mac mac = Mac.getInstance("HmacSHA256");
        mac.init(new SecretKeySpec(sessionKey, "HmacSHA256"));
        byte[] tag = mac.doFinal(payload);
        byte[] out = new byte[payload.length + 16];
        System.arraycopy(payload, 0, out, 0, payload.length);
        System.arraycopy(tag, 0, out, payload.length, 16);
        return out;
    }

    private static short clampAxis(float v) {
        float c = Math.max(-1f, Math.min(1f, v));
        return (short) Math.round(c * 32767f);
    }

    private static byte[] safeBytes(String s, int maxLen) {
        byte[] raw = (s == null ? "" : s).getBytes(StandardCharsets.UTF_8);
        if (raw.length <= maxLen) return raw;
        byte[] out = new byte[maxLen];
        System.arraycopy(raw, 0, out, 0, maxLen);
        return out;
    }
}
