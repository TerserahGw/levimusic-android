package com.discord.org.webrtc;

import android.content.Context;

/**
 * Minimal Aurelis-written compatibility shim so the presence-only SDK
 * classes can initialise without the WebRTC/voice library. Stores only
 * the application context; no audio, video or microphone code.
 */
public final class ContextUtils {
    private static volatile Context applicationContext;

    private ContextUtils() {}

    public static void initialize(Context context) {
        if (context != null) applicationContext = context.getApplicationContext();
    }

    public static Context getApplicationContext() {
        return applicationContext;
    }
}
