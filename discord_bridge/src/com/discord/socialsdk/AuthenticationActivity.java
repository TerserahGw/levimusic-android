package com.discord.socialsdk;

import android.app.Activity;

/**
 * Aurelis-written inert replacement. Beta5 uses unauthenticated RPC
 * only: no OAuth/account login is ever started from Aurelis.
 */
public class AuthenticationActivity extends Activity {
    public AuthenticationActivity() {}

    public static void authorize(Activity activity, String url,
                                 AuthenticationClientCallback callback) {
        // Intentionally inert: presence-only, no account linking.
    }
}
