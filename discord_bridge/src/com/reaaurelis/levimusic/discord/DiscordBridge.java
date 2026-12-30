package com.reaaurelis.levimusic.discord;

import android.app.Activity;
import java.lang.reflect.Field;
import java.lang.reflect.Method;
import java.util.Map;

/**
 * Aurelis' own presence-only bridge. Compiled locally into discord.dex together with the selected
 * Discord RPC classes and embedded inside liblevimusic.so (the
 * .levipack importer allows exactly one .so entry); public/CI builds
 * embed an empty payload instead. No OAuth, no account login, no voice.
 */
public final class DiscordBridge {
    private static volatile int state = 0; // 0 pending, 1 ready, -1 failed
    private static volatile boolean posted = false;
    private static volatile long lastAttemptMs = 0;
    private static volatile boolean nativeLoaded = false;
    private static volatile String lastError = "";

    private static String describe(Throwable t) {
        String message = t.getMessage();
        String out = t.getClass().getSimpleName()
                + (message == null || message.isEmpty() ? "" : ": " + message);
        return out.length() > 120 ? out.substring(0, 120) : out;
    }

    /** Last load/init failure, for the Settings status line. */
    public static String lastError() {
        return lastError;
    }

    /**
     * Loads the extracted SDK library through Java so its JNI_OnLoad
     * runs with this dex classloader (a bare native dlopen would not).
     * The path is always inside validated app-private cache, chosen by
     * native code; returns 0 on success, -1 on failure.
     */
    public static int loadNative(String path) {
        if (nativeLoaded) return 0;
        try {
            System.load(path);
            nativeLoaded = true;
            return 0;
        } catch (Throwable t) {
            lastError = describe(t);
            return -1;
        }
    }

    private DiscordBridge() {}

    /**
     * Returns 1 ready, 0 pending, -1 unavailable. Beta7: runs
     * synchronously on the dedicated Discord thread, never posted to
     * the main looper — Beta6 posted setEngineActivity to the main
     * thread during Minecraft launch (toggle carried over ON) and
     * Ana stuck on a black screen. getApplicationContext and the
     * SDK nativeSetContext do not need the UI thread, and a hang
     * here now stalls only the Discord thread.
     */
    public static int initialize() {
        if (state == 1) return 1;
        if (posted) {
            // Retry a failed attempt (e.g. Discord/activity not ready
            // yet) at most every 15s instead of sticking unavailable.
            if (state == -1 && System.currentTimeMillis() - lastAttemptMs > 15000) {
                posted = false;
                state = 0;
            } else {
                return state;
            }
        }
        final Activity activity = currentActivity();
        if (activity == null) return 0; // pending: poll again next tick
        posted = true;
        lastAttemptMs = System.currentTimeMillis();
        try {
            Class<?> init = Class.forName(
                    "com.discord.socialsdk.DiscordSocialSdkInit", true,
                    DiscordBridge.class.getClassLoader());
            Method set = init.getMethod("setEngineActivity", Activity.class);
            set.invoke(null, activity);
            state = 1;
        } catch (Throwable t) {
            lastError = describe(t);
            state = -1;
        }
        return state;
    }

    private static Activity currentActivity() {
        try {
            Class<?> thread = Class.forName("android.app.ActivityThread");
            Method current = thread.getMethod("currentActivityThread");
            Object at = current.invoke(null);
            Field activitiesField = thread.getDeclaredField("mActivities");
            activitiesField.setAccessible(true);
            Map<?, ?> activities = (Map<?, ?>) activitiesField.get(at);
            if (activities == null) return null;
            Activity fallback = null;
            for (Object record : activities.values()) {
                if (record == null) continue;
                Class<?> rc = record.getClass();
                Field activityField = rc.getDeclaredField("activity");
                activityField.setAccessible(true);
                Object value = activityField.get(record);
                if (!(value instanceof Activity)) continue;
                fallback = (Activity) value;
                try {
                    Field pausedField = rc.getDeclaredField("paused");
                    pausedField.setAccessible(true);
                    if (!pausedField.getBoolean(record)) return fallback;
                } catch (Throwable ignored) {
                    return fallback;
                }
            }
            return fallback;
        } catch (Throwable t) {
            return null;
        }
    }

    // Implemented in liblevimusic.so; calling through this class keeps
    // JNI class resolution on the Discord dex classloader.
    public static native int nativeStart(long applicationId, String libraryDir);
    public static native int nativeUpdate(int type, String details, String state,
                                          String cover, String largeText,
                                          long startSec, long endSec);
    public static native void nativeClear();
    public static native void nativePump();
    public static native void nativeStop();
}
