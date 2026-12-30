package com.discord.socialsdk;

import android.content.Context;
import android.media.AudioDeviceInfo;

/**
 * Aurelis-written no-op replacement for the SDK voice audio manager.
 * Rich Presence never opens a call, so every operation is inert; the
 * class exists only so NativeCalls can verify/load without voice code.
 */
public class DiscordAudioManager extends DiscordAudioManagerInterface {
    private static DiscordAudioManager instance;

    public static synchronized DiscordAudioManager getInstance(Context context) {
        if (instance == null) instance = new DiscordAudioManager(context);
        return instance;
    }

    private DiscordAudioManager(Context context) {
        super(context);
    }

    @Override protected boolean setActiveDevice(AudioDeviceInfo device) { return false; }
    @Override protected AudioDeviceInfo[] androidGetAudioDevices() {
        return new AudioDeviceInfo[0];
    }
    @Override public void setActiveCall(boolean active) {}
}
