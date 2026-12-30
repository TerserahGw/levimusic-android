package com.discord.socialsdk;

import android.app.Activity;
import android.app.Service;
import android.content.Intent;
import android.os.IBinder;

/**
 * Aurelis-written inert replacement. Presence-only builds never start
 * a foreground service and declare no microphone permission/component.
 */
public class ForegroundService extends Service {
    public ForegroundService() {}

    @Override public IBinder onBind(Intent intent) { return null; }
    @Override public int onStartCommand(Intent intent, int flags, int startId) {
        stopSelf();
        return START_NOT_STICKY;
    }

    public static void start(Activity activity) {}
    public static void stop(Activity activity) {}
}
