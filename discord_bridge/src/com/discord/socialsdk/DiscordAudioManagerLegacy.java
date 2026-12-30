package com.discord.socialsdk;

import android.content.Context;
import android.media.AudioDeviceInfo;

/** Aurelis-written no-op legacy variant; see DiscordAudioManager. Presence only. */
public class DiscordAudioManagerLegacy extends DiscordAudioManagerInterface {
    private static DiscordAudioManagerLegacy instance;

    public static synchronized DiscordAudioManagerLegacy getInstance(Context context) {
        if (instance == null) instance = new DiscordAudioManagerLegacy(context);
        return instance;
    }

    private DiscordAudioManagerLegacy(Context context) {
        super(context);
    }

    @Override protected boolean setActiveDevice(AudioDeviceInfo device) { return false; }
    @Override protected AudioDeviceInfo[] androidGetAudioDevices() {
        return new AudioDeviceInfo[0];
    }
    @Override public void setActiveCall(boolean active) {}
}
