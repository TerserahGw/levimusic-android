package com.discord.org.webrtc;

import android.content.Context;

/**
 * Aurelis-written compatibility shim referenced by the SDK native
 * library. Returns only the application context stored by
 * ContextUtils; no WebRTC/audio/video code.
 */
public final class ApplicationContextProvider {
    private ApplicationContextProvider() {}

    public static Context getApplicationContext() {
        return ContextUtils.getApplicationContext();
    }
}
