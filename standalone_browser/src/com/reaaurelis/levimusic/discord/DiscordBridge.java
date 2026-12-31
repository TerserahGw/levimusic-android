package com.reaaurelis.levimusic.discord;

import android.app.Activity;
import android.content.ComponentName;
import android.content.Context;
import android.content.Intent;
import android.content.ServiceConnection;
import android.os.Binder;
import android.os.Build;
import android.os.Handler;
import android.os.HandlerThread;
import android.os.IBinder;
import android.os.Parcel;
import android.os.RemoteException;
import java.lang.reflect.Field;
import java.util.ArrayDeque;
import java.util.Map;
import java.util.concurrent.Executor;

/**
 * Aurelis-written Discord Rich Presence transport (1.9.10 Beta10;
 * bridge introduced in Beta8).
 *
 * Beta5-Beta7 carried the proprietary Discord Social SDK native library
 * inside the mod. Loading that second copy inside LeviLauncher - which
 * already runs its own copy of the same-SONAME library - crashed the
 * game when the toggle was turned on, so the SDK is gone entirely.
 *
 * This bridge talks to the Discord app's RPC service directly over
 * Binder. The interface descriptors and transaction codes below are
 * interop facts verified by inspecting the SDK archive Ana supplied
 * (javap on the extracted jar, kept local only); every stub here is
 * hand-written Aurelis code, no proprietary code is copied or shipped.
 *
 *   IDiscordRpcService.connect(long appId, String version,
 *       IDiscordRpcCallback callback) -> IDiscordRpcConnection  (txn 1)
 *   IDiscordRpcConnection.sendFrame(String json)                 (txn 1)
 *   IDiscordRpcConnection.disconnect()                           (txn 2)
 *   IDiscordRpcCallback.onFrame(String json)                     (txn 1)
 *   IDiscordRpcCallback.onClose(int code, String reason)         (txn 2)
 *
 * Frames are Discord RPC JSON (SET_ACTIVITY / DISPATCH READY / ERROR),
 * built and parsed natively; this class only moves strings. No account
 * login, no OAuth, no user token: the Discord app already installed and
 * logged in on the device owns the session, exactly like the SDK's
 * unauthenticated Android RPC mode.
 *
 * Threading: native calls start/send/stop from the dedicated Discord
 * thread. ServiceConnection callbacks run on our own HandlerThread
 * (Executor overload on API 30+), never the main thread where the
 * platform allows it. Every failure is a catchable Java exception
 * reported through state()/lastError()/closeCode(); nothing here can
 * abort the process the way JNI_OnLoad of a second SDK copy did.
 */
public final class DiscordBridge {
    private DiscordBridge() {}

    private static final String SERVICE_ACTION =
            "com.discord.socialsdk.rpc.IDiscordRpcService";
    private static final String DISCORD_PACKAGE = "com.discord";
    private static final String DESCRIPTOR_SERVICE =
            "com.discord.socialsdk.rpc.IDiscordRpcService";
    private static final String DESCRIPTOR_CONNECTION =
            "com.discord.socialsdk.rpc.IDiscordRpcConnection";
    private static final String DESCRIPTOR_CALLBACK =
            "com.discord.socialsdk.rpc.IDiscordRpcCallback";
    private static final String RPC_VERSION = "1";

    // State codes polled by native code.
    public static final int STATE_IDLE = 0;
    public static final int STATE_BINDING = 1;
    public static final int STATE_CONNECTED = 2; // handshake done, pre-READY
    public static final int STATE_READY = 3;     // first frame seen
    public static final int STATE_CLOSED = 4;    // error / onClose / died

    private static final Object LOCK = new Object();
    private static int state = STATE_IDLE;
    private static int generation;
    private static Context appContext;
    private static HandlerThread callbackThread;
    private static Handler callbackHandler;
    private static ServiceConnection serviceConnection;
    private static IBinder serviceBinder;
    private static IBinder connectionBinder;
    // Incoming frames ring queue: READY and a SET_ACTIVITY reply can
    // arrive back to back, so native drains every queued frame each
    // poll instead of reading only the latest.  Oldest drops past 16.
    static final int FRAME_QUEUE_CAP = 16;
    private static final ArrayDeque<String> frameQueue =
            new ArrayDeque<String>();
    private static boolean bound;
    private static int frameSeq;
    private static String lastFrame = "";
    private static int closeCode;
    private static String closeReason = "";
    private static String lastError = "";

    // ------------------------------------------------------------------
    // Callback stub handed to the Discord service. Hand-written Binder:
    // onFrame is transaction 1, onClose transaction 2.
    // ------------------------------------------------------------------
    private static final class CallbackStub extends Binder {
        private final int gen;

        CallbackStub(int gen) {
            this.gen = gen;
            attachInterface(null, DESCRIPTOR_CALLBACK);
        }

        @Override
        protected boolean onTransact(int code, Parcel data, Parcel reply,
                                     int flags) throws RemoteException {
            if (code == IBinder.INTERFACE_TRANSACTION) {
                reply.writeString(DESCRIPTOR_CALLBACK);
                return true;
            }
            if (code == 1) { // onFrame(String)
                data.enforceInterface(DESCRIPTOR_CALLBACK);
                String frame = data.readString();
                synchronized (LOCK) {
                    if (gen == generation) {
                        lastFrame = frame == null ? "" : frame;
                        if (frameQueue.size() >= FRAME_QUEUE_CAP) {
                            frameQueue.pollFirst();
                        }
                        frameQueue.addLast(lastFrame);
                        frameSeq++;
                        if (state == STATE_CONNECTED) state = STATE_READY;
                    }
                }
                reply.writeNoException();
                return true;
            }
            if (code == 2) { // onClose(int, String)
                data.enforceInterface(DESCRIPTOR_CALLBACK);
                int close = data.readInt();
                String reason = data.readString();
                synchronized (LOCK) {
                    if (gen == generation) {
                        closeCode = close;
                        closeReason = reason == null ? "" : reason;
                        state = STATE_CLOSED;
                    }
                }
                reply.writeNoException();
                return true;
            }
            return super.onTransact(code, data, reply, flags);
        }
    }

    // ------------------------------------------------------------------
    // Hand-written proxy transactions.
    // ------------------------------------------------------------------
    private static IBinder serviceConnect(IBinder service, long appId,
                                          IBinder callback)
            throws RemoteException {
        Parcel data = Parcel.obtain();
        Parcel reply = Parcel.obtain();
        try {
            data.writeInterfaceToken(DESCRIPTOR_SERVICE);
            data.writeLong(appId);
            data.writeString(RPC_VERSION);
            data.writeStrongBinder(callback);
            if (!service.transact(1, data, reply, 0)) {
                throw new RemoteException("connect transact refused");
            }
            reply.readException();
            return reply.readStrongBinder();
        } finally {
            data.recycle();
            reply.recycle();
        }
    }

    private static void connectionSend(IBinder connection, String frame)
            throws RemoteException {
        Parcel data = Parcel.obtain();
        Parcel reply = Parcel.obtain();
        try {
            data.writeInterfaceToken(DESCRIPTOR_CONNECTION);
            data.writeString(frame);
            if (!connection.transact(1, data, reply, 0)) {
                throw new RemoteException("sendFrame transact refused");
            }
            reply.readException();
        } finally {
            data.recycle();
            reply.recycle();
        }
    }

    private static void connectionDisconnect(IBinder connection) {
        if (connection == null) return;
        Parcel data = Parcel.obtain();
        Parcel reply = Parcel.obtain();
        try {
            data.writeInterfaceToken(DESCRIPTOR_CONNECTION);
            connection.transact(2, data, reply, 0);
            reply.readException();
        } catch (Throwable ignored) {
            // Best-effort goodbye; unbind below is the real teardown.
        } finally {
            data.recycle();
            reply.recycle();
        }
    }

    // ------------------------------------------------------------------
    // Native-facing API. All methods are safe from any thread.
    // ------------------------------------------------------------------

    /**
     * Begin binding to the Discord RPC service.
     * Returns 1 when binding started, 0 when already active,
     * -1 when no Activity is available yet (retry shortly),
     * -2 when the Discord service cannot be resolved (app missing),
     * -3 when bindService refused or was denied.
     */
    public static int start(long appId) {
        synchronized (LOCK) {
            if (state == STATE_BINDING || state == STATE_CONNECTED
                    || state == STATE_READY) {
                return 0;
            }
        }
        Activity activity = currentActivity();
        if (activity == null) {
            synchronized (LOCK) { lastError = "activity unavailable"; }
            return -1;
        }
        Context context = activity.getApplicationContext();
        Intent intent = new Intent(SERVICE_ACTION);
        intent.setPackage(DISCORD_PACKAGE);
        try {
            if (context.getPackageManager().resolveService(intent, 0) == null) {
                synchronized (LOCK) {
                    state = STATE_CLOSED;
                    closeCode = 4000;
                    closeReason = "Discord client not installed";
                    lastError = closeReason;
                }
                return -2;
            }
        } catch (Throwable t) {
            synchronized (LOCK) {
                state = STATE_CLOSED;
                closeCode = 1006;
                closeReason = "resolveService failed";
                lastError = describe(t);
            }
            return -2;
        }

        final int gen;
        final ServiceConnection conn;
        synchronized (LOCK) {
            generation++;
            gen = generation;
            state = STATE_BINDING;
            closeCode = 0;
            closeReason = "";
            lastError = "";
            connectionBinder = null;
            serviceBinder = null;
            frameQueue.clear();
            appContext = context;
            if (callbackThread == null) {
                callbackThread = new HandlerThread("AurelisDiscordRpc");
                callbackThread.start();
                callbackHandler = new Handler(callbackThread.getLooper());
            }
            conn = new ServiceConnection() {
                @Override
                public void onServiceConnected(ComponentName name,
                                               IBinder service) {
                    IBinder connection = null;
                    String failure = null;
                    try {
                        connection = serviceConnect(service, appId,
                                                    new CallbackStub(gen));
                        if (connection == null) failure = "handshake rejected";
                    } catch (Throwable t) {
                        failure = "handshake failed: " + describe(t);
                    }
                    synchronized (LOCK) {
                        if (gen != generation) {
                            connectionDisconnect(connection);
                            return;
                        }
                        if (failure != null) {
                            state = STATE_CLOSED;
                            closeCode = 1006;
                            closeReason = failure;
                            lastError = failure;
                        } else {
                            connectionBinder = connection;
                            serviceBinder = service;
                            state = STATE_CONNECTED;
                        }
                    }
                }

                @Override
                public void onServiceDisconnected(ComponentName name) {
                    fail(gen, 1006, "service disconnected");
                }

                @Override
                public void onBindingDied(ComponentName name) {
                    fail(gen, 1006, "binding died");
                }

                @Override
                public void onNullBinding(ComponentName name) {
                    fail(gen, 1006, "null binding");
                }
            };
            serviceConnection = conn;
            bound = false;
        }

        boolean ok;
        try {
            if (Build.VERSION.SDK_INT >= 30) {
                final Handler handler = callbackHandler;
                Executor executor = new Executor() {
                    @Override public void execute(Runnable r) { handler.post(r); }
                };
                ok = context.bindService(intent, Context.BIND_AUTO_CREATE,
                                         executor, conn);
            } else {
                ok = context.bindService(intent, conn,
                                         Context.BIND_AUTO_CREATE);
            }
        } catch (SecurityException se) {
            synchronized (LOCK) {
                if (gen == generation) {
                    state = STATE_CLOSED;
                    closeCode = 1006;
                    closeReason = "bindService denied";
                    lastError = describe(se);
                }
            }
            return -3;
        } catch (Throwable t) {
            synchronized (LOCK) {
                if (gen == generation) {
                    state = STATE_CLOSED;
                    closeCode = 1006;
                    closeReason = "bindService failed";
                    lastError = describe(t);
                }
            }
            return -3;
        }
        synchronized (LOCK) {
            if (gen == generation) {
                bound = ok;
                if (!ok) {
                    state = STATE_CLOSED;
                    closeCode = 1006;
                    closeReason = "bindService returned false";
                    lastError = closeReason;
                }
            }
        }
        return ok ? 1 : -3;
    }

    private static void fail(int gen, int code, String reason) {
        synchronized (LOCK) {
            if (gen != generation) return;
            connectionBinder = null;
            serviceBinder = null;
            state = STATE_CLOSED;
            closeCode = code;
            closeReason = reason;
            lastError = reason;
        }
    }

    /** Send one RPC JSON frame. 0 ok, -1 not connected, -2 send failed. */
    public static int send(String frame) {
        IBinder connection;
        int gen;
        synchronized (LOCK) {
            connection = connectionBinder;
            gen = generation;
        }
        if (connection == null) return -1;
        try {
            connectionSend(connection, frame);
            return 0;
        } catch (Throwable t) {
            synchronized (LOCK) {
                if (gen == generation) {
                    state = STATE_CLOSED;
                    closeCode = 1006;
                    closeReason = "sendFrame failed";
                    lastError = describe(t);
                }
            }
            return -2;
        }
    }

    /** Disconnect + unbind. Safe to call repeatedly. */
    public static void stop() {
        IBinder connection;
        Context context;
        ServiceConnection conn;
        boolean wasBound;
        synchronized (LOCK) {
            generation++;
            connection = connectionBinder;
            connectionBinder = null;
            serviceBinder = null;
            frameQueue.clear();
            context = appContext;
            conn = serviceConnection;
            serviceConnection = null;
            wasBound = bound;
            bound = false;
            state = STATE_IDLE;
            closeCode = 0;
            closeReason = "";
        }
        connectionDisconnect(connection);
        if (context != null && conn != null && wasBound) {
            try {
                context.unbindService(conn);
            } catch (Throwable ignored) {
                // Already unbound by the system; nothing else to do.
            }
        }
    }

    public static int state() {
        synchronized (LOCK) { return state; }
    }

    public static int frameSeq() {
        synchronized (LOCK) { return frameSeq; }
    }

    public static String lastFrame() {
        synchronized (LOCK) { return lastFrame; }
    }

    /** Oldest queued incoming frame, or "" when the queue is empty.
     *  Native drains this until empty on every poll. */
    public static String pollFrame() {
        synchronized (LOCK) {
            String frame = frameQueue.pollFirst();
            return frame == null ? "" : frame;
        }
    }

    /** Local binder liveness probe (no frame is sent).  False when
     *  there is no connection or either binder has died. */
    public static boolean isBinderAlive() {
        IBinder connection;
        IBinder service;
        synchronized (LOCK) {
            connection = connectionBinder;
            service = serviceBinder;
        }
        if (connection == null) return false;
        try {
            if (!connection.isBinderAlive()) return false;
            return service == null || service.isBinderAlive();
        } catch (Throwable t) {
            return false;
        }
    }

    public static int closeCode() {
        synchronized (LOCK) { return closeCode; }
    }

    public static String closeReason() {
        synchronized (LOCK) { return closeReason; }
    }

    public static String lastError() {
        synchronized (LOCK) { return lastError; }
    }

    private static String describe(Throwable t) {
        String message = t.getMessage();
        String name = t.getClass().getSimpleName();
        return message == null || message.isEmpty()
                ? name : name + ": " + message;
    }

    /**
     * The mod runs inside LeviLauncher's process without its own
     * Activity; find the host's current Activity only to obtain the
     * application Context for binding. Same proven reflection the
     * WebUI bridge uses. Returns null before launch completes.
     */
    private static Activity currentActivity() {
        try {
            Class<?> activityThread =
                    Class.forName("android.app.ActivityThread");
            Object thread = activityThread
                    .getMethod("currentActivityThread").invoke(null);
            if (thread == null) return null;
            Field activitiesField =
                    activityThread.getDeclaredField("mActivities");
            activitiesField.setAccessible(true);
            Map<?, ?> activities = (Map<?, ?>) activitiesField.get(thread);
            if (activities == null) return null;
            Activity fallback = null;
            for (Object record : activities.values()) {
                if (record == null) continue;
                Field activityField =
                        record.getClass().getDeclaredField("activity");
                activityField.setAccessible(true);
                Object value = activityField.get(record);
                if (!(value instanceof Activity)) continue;
                Activity activity = (Activity) value;
                if (activity.isFinishing() || activity.isDestroyed()) continue;
                if (fallback == null) fallback = activity;
                Field pausedField =
                        record.getClass().getDeclaredField("paused");
                pausedField.setAccessible(true);
                if (!pausedField.getBoolean(record)) return activity;
            }
            return fallback;
        } catch (Throwable ignored) {
            return null;
        }
    }
}
