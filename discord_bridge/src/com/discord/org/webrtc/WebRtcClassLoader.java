package com.discord.org.webrtc;

/**
 * Aurelis-written compatibility shim referenced by the SDK native
 * library. Returns the Discord dex classloader so JNI class
 * resolution stays on the presence-only classes.
 */
public final class WebRtcClassLoader {
    private WebRtcClassLoader() {}

    public static ClassLoader getClassLoader() {
        return WebRtcClassLoader.class.getClassLoader();
    }
}
