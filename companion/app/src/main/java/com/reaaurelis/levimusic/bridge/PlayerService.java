package com.reaaurelis.levimusic.bridge;

import android.app.Notification;
import android.app.NotificationChannel;
import android.app.NotificationManager;
import android.app.PendingIntent;
import android.app.Service;
import android.content.Context;
import android.content.Intent;
import android.media.AudioManager;
import android.media.audiofx.Visualizer;
import android.media.audiofx.Equalizer;
import android.media.audiofx.EnvironmentalReverb;
import android.Manifest;
import android.content.pm.PackageManager;
import android.net.Uri;
import android.os.Build;
import android.os.Handler;
import android.os.Looper;
import android.os.SystemClock;
import android.util.Log;

import androidx.media3.common.AudioAttributes;
import androidx.media3.common.AuxEffectInfo;
import androidx.media3.common.C;
import androidx.media3.common.MediaItem;
import androidx.media3.common.MediaMetadata;
import androidx.media3.common.PlaybackException;
import androidx.media3.common.Player;
import androidx.media3.common.audio.AudioProcessor;
import androidx.media3.common.util.UnstableApi;
import androidx.media3.exoplayer.DefaultRenderersFactory;
import androidx.media3.exoplayer.ExoPlayer;
import androidx.media3.exoplayer.audio.AudioSink;
import androidx.media3.exoplayer.audio.DefaultAudioSink;
import androidx.media3.session.MediaSession;
import androidx.media3.session.MediaSessionService;
import org.json.JSONObject;

import java.util.concurrent.ExecutorService;
import java.util.ArrayDeque;
import java.util.ArrayList;
import java.util.List;
import java.util.concurrent.Executors;

@UnstableApi
public final class PlayerService extends MediaSessionService {
    private static final String TAG="LeviMusicPlayer";
    private static final String CHANNEL="levimusic_player";
    private static final int NOTIFICATION_ID=1030;
    public static final String ACTION_PLAY="com.reaaurelis.levimusic.PLAY";
    public static final String ACTION_READY="com.reaaurelis.levimusic.READY";
    private static volatile PlayerService active;
    private static volatile String requestedImmersiveEnvironment="open";
    private final Handler handler=new Handler(Looper.getMainLooper());
    private final ExecutorService resolver=Executors.newSingleThreadExecutor();
    private final ExecutorService radioWorker=Executors.newSingleThreadExecutor();
    private ExoPlayer player;
    private final ImmersiveAudioProcessor immersiveProcessor=new ImmersiveAudioProcessor();
    private Visualizer beatVisualizer;
    private int beatSession=-1;
    private volatile float beatValue=0f;
    private volatile float beatRaw=0f;
    private volatile long beatCount=0L;
    private long lastBeatPulseAt=0L;
    private float beatAverage=.04f;
    private float bassAverage=.04f;
    private volatile boolean beatCaptured=false;
    private long beatRetryAt=0;
    private volatile boolean beatEnabled=false;
    private MediaSession session;
    private volatile MusicCatalog.Song song;
    private volatile boolean spotifyMode=false,spotifyAd=false;
    private volatile String spotifyFailure="";
    private long spotifyStartedAt;
    private String spotifyExpected="";
    private volatile long positionMs=0L,durationMs=0L;
    private volatile boolean playing=false,loading=false;
    private volatile String statusMessage="Choose a song";
    private final ArrayDeque<String> recentSongs=new ArrayDeque<>();
    private volatile boolean autoplay=true;
    private volatile String repeatMode="all";
    private volatile String immersiveEnvironment="open";
    private volatile long minecraftHeartbeat;
    private volatile boolean minecraftConnected,stoppingFromGame;
    private Equalizer immersiveEq;
    private EnvironmentalReverb immersiveReverb;
    private int immersiveSession=-1;
    private String appliedImmersiveEnvironment="open";
    private volatile int navigationGeneration=0;
    private boolean endQueued=false;
    private boolean radioFilling=false, pendingNext=false;

    public static boolean isActive(){return active!=null;}
    public static void setEnvironment(String value){
        String safe="underwater".equals(value)?"underwater":"cave".equals(value)?"cave":"open";
        requestedImmersiveEnvironment=safe;
        PlayerService current=active;
        if(current==null){Log.i(TAG,"Immersive environment queued: "+safe);return;}
        current.immersiveProcessor.setEnvironment(safe);
        current.handler.post(()->{
            if(!safe.equals(current.immersiveEnvironment))
                Log.i(TAG,"Immersive environment applied: "+safe);
            current.immersiveEnvironment=safe;
            current.applyImmersiveSound();
        });
    }
    private void releaseImmersiveSound(){
        if(immersiveEq!=null){try{immersiveEq.release();}catch(RuntimeException ignored){}immersiveEq=null;}
        if(immersiveReverb!=null){try{immersiveReverb.release();}catch(RuntimeException ignored){}immersiveReverb=null;}
        immersiveSession=-1;
        appliedImmersiveEnvironment="open";
        if(player!=null)try{player.setAuxEffectInfo(new AuxEffectInfo(0,0f));}catch(RuntimeException ignored){}
    }
    private static short clampBandLevel(int value,short[] range){
        return (short)Math.max(range[0],Math.min(range[1],value));
    }
    private void configureEnvironmentReverb(boolean underwater){
        if(immersiveReverb==null||player==null)return;
        if(underwater){
            immersiveReverb.setRoomLevel((short)-2200);
            immersiveReverb.setRoomHFLevel((short)-6500);
            immersiveReverb.setDecayTime(650);
            immersiveReverb.setDecayHFRatio((short)250);
            immersiveReverb.setReflectionsLevel((short)-2400);
            immersiveReverb.setReflectionsDelay(12);
            immersiveReverb.setReverbLevel((short)-1800);
            immersiveReverb.setReverbDelay(18);
            immersiveReverb.setDiffusion((short)650);
            immersiveReverb.setDensity((short)700);
            player.setAuxEffectInfo(new AuxEffectInfo(immersiveReverb.getId(),.16f));
        }else{
            immersiveReverb.setRoomLevel((short)-450);
            immersiveReverb.setRoomHFLevel((short)-1450);
            immersiveReverb.setDecayTime(2850);
            immersiveReverb.setDecayHFRatio((short)720);
            immersiveReverb.setReflectionsLevel((short)-260);
            immersiveReverb.setReflectionsDelay(34);
            immersiveReverb.setReverbLevel((short)-180);
            immersiveReverb.setReverbDelay(56);
            immersiveReverb.setDiffusion((short)900);
            immersiveReverb.setDensity((short)920);
            player.setAuxEffectInfo(new AuxEffectInfo(immersiveReverb.getId(),.62f));
        }
        immersiveReverb.setEnabled(true);
    }
    private void applyImmersiveSound(){
        if(player==null)return;
        if("open".equals(immersiveEnvironment)){releaseImmersiveSound();return;}
        int session=player.getAudioSessionId();if(session<=0)return;
        if(session!=immersiveSession){
            releaseImmersiveSound();
            try{
                immersiveEq=new Equalizer(0,session);immersiveEq.setEnabled(true);
                immersiveReverb=new EnvironmentalReverb(0,0);
                immersiveSession=session;
            }catch(RuntimeException error){releaseImmersiveSound();Log.w(TAG,"Immersive audio unavailable",error);return;}
        }
        boolean changed=!immersiveEnvironment.equals(appliedImmersiveEnvironment);
        boolean underwater="underwater".equals(immersiveEnvironment);
        if(changed)try{configureEnvironmentReverb(underwater);}
        catch(RuntimeException error){Log.w(TAG,"Immersive reverb update failed",error);}
        if(immersiveEq!=null)try{
            short bands=immersiveEq.getNumberOfBands();
            short[] range=immersiveEq.getBandLevelRange();
            for(short band=0;band<bands;band++){
                int hz=immersiveEq.getCenterFreq(band)/1000;
                int requested;
                if(underwater){
                    if(hz<250)requested=600;
                    else if(hz<800)requested=250;
                    else if(hz<2000)requested=-350;
                    else if(hz<4000)requested=-1250;
                    else requested=-2300;
                }else{
                    requested=hz<250?220:hz<1000?100:hz>6000?-280:0;
                }
                immersiveEq.setBandLevel(band,clampBandLevel(requested,range));
            }
            immersiveEq.setEnabled(true);
            appliedImmersiveEnvironment=immersiveEnvironment;
        }catch(RuntimeException error){Log.w(TAG,"Immersive equalizer update failed",error);}
    }
    public static void setBeatEnabled(boolean enabled){
        PlayerService current=active;
        if(current!=null&&current.beatEnabled==enabled)return;
        if(current!=null)current.handler.post(()->{
            current.beatEnabled=enabled;
            if(!enabled)current.releaseBeat();
        });
    }
    public static JSONObject getBeatStatus(Context context){
        PlayerService current=active;
        boolean permitted=context.checkSelfPermission(Manifest.permission.RECORD_AUDIO)==PackageManager.PERMISSION_GRANTED;
        JSONObject result=new JSONObject();
        try{result.put("enabled",current!=null&&current.beatEnabled)
            .put("available",current!=null&&current.beatCaptured&&current.playing&&permitted)
            .put("permissionRequired",!permitted)
            .put("strength",current==null?0:current.beatValue)
            .put("beatCount",current==null?0:current.beatCount)
            .put("rawLevel",current==null?0:current.beatRaw)
            .put("reason",!permitted?"grant RECORD_AUDIO in LeviMusic Settings":
                current==null?"open LeviMusic player":
                !current.playing?"play a song in LeviMusic":
                !current.beatCaptured?"waiting for audio capture":"audio connected");}
        catch(Exception ignored){}
        return result;
    }
    private void releaseBeat(){
        beatValue=0f;beatRaw=0f;beatCaptured=false;beatSession=-1;
        if(beatVisualizer!=null){
            try{beatVisualizer.setEnabled(false);beatVisualizer.release();}catch(RuntimeException ignored){}
            beatVisualizer=null;
        }
    }
    private void captureBeat(){
        if(!beatEnabled||player==null||!player.isPlaying()
            ||checkSelfPermission(Manifest.permission.RECORD_AUDIO)!=PackageManager.PERMISSION_GRANTED){
            beatValue=0f;beatCaptured=false;return;
        }
        if(SystemClock.uptimeMillis()<beatRetryAt)return;
        int session=player.getAudioSessionId();
        if(session<=0){beatValue=0f;return;}
        if(beatVisualizer==null||beatSession!=session){
            releaseBeat();
            try{
                beatVisualizer=new Visualizer(session);
                beatVisualizer.setCaptureSize(Visualizer.getCaptureSizeRange()[0]);
                beatVisualizer.setEnabled(true);beatSession=session;
            }catch(RuntimeException ex){
                releaseBeat();beatRetryAt=SystemClock.uptimeMillis()+3000;
                Log.w(TAG,"Audio visualizer unavailable",ex);return;
            }
        }
        try{
            byte[] wave=new byte[beatVisualizer.getCaptureSize()];
            if(beatVisualizer.getWaveForm(wave)!=Visualizer.SUCCESS)return;
            // Waveform amplitude is real audio data from this player's session.
            // Smooth the release so short transients remain visible for a frame.
            double sum=0;
            for(byte sample:wave){int centered=(sample&255)-128;sum+=centered*centered;}
            float rms=(float)Math.sqrt(sum/wave.length)/55f;
            beatRaw=rms;beatCaptured=true;
            byte[] fft=new byte[wave.length];
            float bass=0f;
            if(beatVisualizer.getFft(fft)==Visualizer.SUCCESS){
                int bins=Math.min(10,fft.length/2-1);
                for(int i=1;i<=bins;i++){
                    int real=fft[i*2],imag=fft[i*2+1];
                    bass+=(float)Math.sqrt(real*real+imag*imag);
                }
                bass=bins>0?bass/(bins*80f):0f;
            }
            // Adapt to quiet and loud tracks: a fixed RMS divisor made the
            // previous release almost invisible on normalized streams.
            beatAverage=beatAverage*.965f+rms*.035f;
            bassAverage=bassAverage*.94f+bass*.06f;
            float onset=Math.max(0f,(rms-beatAverage)/(beatAverage+.025f));
            float bassHit=Math.max(0f,(bass-bassAverage)/(bassAverage+.025f));
            long tick=SystemClock.uptimeMillis();
            if((onset>.34f||bassHit>.36f)&&tick-lastBeatPulseAt>220){
                ++beatCount;lastBeatPulseAt=tick;
            }
            float visible=Math.min(1f,Math.max(onset*1.8f,bassHit*1.4f)
                +Math.min(.38f,rms*1.3f));
            beatValue=Math.max(visible,beatValue*.77f);
        }catch(RuntimeException ex){
            releaseBeat();beatRetryAt=SystemClock.uptimeMillis()+3000;
            Log.w(TAG,"Audio capture interrupted",ex);
        }
    }
    public static JSONObject getStatus() {
        PlayerService current=active;
        if(current==null || current.song==null)return null;
        return current.makeStatus();
    }
    /** Read on the main thread for frame-accurate lyric highlighting between status snapshots. */
    public static long getAccuratePosition() {
        PlayerService current=active;
        if(current==null)return 0;
        if(current.spotifyMode)return current.spotifyAd||current.loading?0:SpotifyWebEngine.position(SpotifyWebEngine.state());
        try{return current.player==null?current.positionMs:
            Math.max(0,current.player.getCurrentPosition());}
        catch(RuntimeException ignored){return current.positionMs;}
    }
    public static boolean play(Context ctx,MusicCatalog.Song s) {
        if(s==null)return false;
        if(SpotifyWebEngine.isSpotify(s.id)&&!SpotifyWebEngine.ready())return false;
        PlayerService instance=active;
        if(instance!=null){
            instance.handler.post(()->instance.startTrack(s));
            return true;
        }
        Intent intent=new Intent(ctx,PlayerService.class);
        intent.setAction(ACTION_PLAY);
        intent.putExtra("track_id",s.id);
        try{
            if(Build.VERSION.SDK_INT>=26)ctx.startForegroundService(intent);
            else ctx.startService(intent);
            return true;
        }catch(Exception e){
            Log.e(TAG,"Cannot start playback from background",e);
            return false;
        }
    }
    public static boolean command(String action,long seek) {
        PlayerService instance=active;
        if(instance==null||instance.player==null)return false;
        instance.handler.post(()->{
            try{
                if(instance.spotifyMode){instance.spotifyControl(action,seek);return;}
                switch(action){
                    case "play": instance.player.play();break;
                    case "pause": instance.player.pause();break;
                    case "seek": instance.player.seekTo(Math.max(0,seek));break;
                    case "next": instance.advance(1,false);break;
                    case "autoplay_on": instance.autoplay=true;break;
                    case "autoplay_off": instance.autoplay=false;break;
                    case "previous": instance.advance(-1,false);break;
                    case "repeat_cycle":
                        instance.repeatMode="all".equals(instance.repeatMode)?"one":
                                "one".equals(instance.repeatMode)?"off":"all";break;
                    case "shuffle_toggle": {
                        String id=instance.song==null?"":instance.song.id;
                        MusicCatalog.setShuffle(!MusicCatalog.isShuffle(),id);break;
                    }
                    default:break;
                }
            }catch(RuntimeException e){Log.w(TAG,"Media control error",e);}
        });
        return true;
    }
    public static void stopFromGame(){
        PlayerService instance=active;
        if(instance==null||instance.stoppingFromGame)return;
        instance.stoppingFromGame=true;
        instance.handler.postDelayed(()->{
            try{
                if(instance.spotifyMode)SpotifyWebEngine.command("player.pause",new JSONObject());
                if(instance.player!=null){instance.player.pause();instance.player.stop();}
                instance.playing=false;instance.loading=false;
                instance.statusMessage="Minecraft closed";
                instance.stopForeground(STOP_FOREGROUND_REMOVE);
                instance.stopSelf();
            }catch(RuntimeException error){Log.w(TAG,"Unable to stop after game exit",error);}
        },150);
    }
    public static void minecraftHeartbeat(){
        PlayerService instance=active;
        if(instance!=null){
            instance.minecraftConnected=true;
            instance.minecraftHeartbeat=SystemClock.uptimeMillis();
        }
    }
    public static void requestRadioRefill(){
        PlayerService instance=active;
        if(instance!=null)instance.handler.post(instance::fillRadio);
    }
    private void advance(int direction,boolean automatic){
        MusicCatalog.Song current=song;
        if(current==null)return;
        if(automatic&&"one".equals(repeatMode)){startTrack(current);return;}
        boolean wrap=MusicCatalog.isPlaylistQueue()||"all".equals(repeatMode);
        MusicCatalog.Song next=MusicCatalog.neighbor(current.id,direction,wrap);
        if(next!=null){startTrack(next);return;}
        if(direction<0 || MusicCatalog.isPlaylistQueue()){
            statusMessage="No previous or next playlist track";
            return;
        }
        pendingNext=true;
        statusMessage="Finding a recommended song...";
        fillRadio();
    }
    /**
     * Keep the current song + exactly three visible upcoming radio suggestions.
     * The displayed queue is independent of search-result order.
     */
    private void fillRadio(){
        MusicCatalog.Song current=song;
        if(current==null || SpotifyWebEngine.isSpotify(current.id) || MusicCatalog.isPlaylistQueue() || radioFilling)return;
        int required=3-MusicCatalog.upcomingCount(current.id);
        if(required<=0){
            if(pendingNext){pendingNext=false;advance(1,false);}
            return;
        }
        radioFilling=true;
        final int generation=navigationGeneration;
        final List<String> excluded=MusicCatalog.excludedIds(new ArrayList<>(recentSongs));
        radioWorker.execute(()->{
            List<MusicCatalog.Song> suggestions=List.of();
            try{suggestions=MusicCatalog.recommendMany(current,excluded,required);}
            catch(Exception e){Log.w(TAG,"Recommendation batch failed",e);}
            final List<MusicCatalog.Song> batch=suggestions;
            handler.post(()->{
                radioFilling=false;
                if(player==null || song!=current || navigationGeneration!=generation) {
                    // An old batch must never overwrite an entirely new radio.
                    if(song!=null && !MusicCatalog.isPlaylistQueue())fillRadio();
                    return;
                }
                for(MusicCatalog.Song suggestion:batch)MusicCatalog.appendRecommendation(suggestion);
                if(pendingNext){
                    pendingNext=false;
                    MusicCatalog.Song next=MusicCatalog.neighbor(current.id,1);
                    if(next!=null){startTrack(next);return;}
                    statusMessage="Recommendations unavailable. Choose a new song.";
                }
                // Do not loop forever when upstream returned fewer than requested.
            });
        });
    }
    @Override public void onCreate(){
        super.onCreate();
        active=this;
        immersiveEnvironment=requestedImmersiveEnvironment;
        immersiveProcessor.setEnvironment(immersiveEnvironment);
        BridgeApi.ensureStarted(getApplicationContext());
        NotificationManager notifications=(NotificationManager)getSystemService(NOTIFICATION_SERVICE);
        if(notifications!=null && Build.VERSION.SDK_INT>=26){
            NotificationChannel chan=new NotificationChannel(CHANNEL,"LeviMusic Playback",NotificationManager.IMPORTANCE_LOW);
            chan.setDescription("Playback controller while playing music");
            notifications.createNotificationChannel(chan);
        }
        AudioAttributes audio=new AudioAttributes.Builder()
                .setUsage(C.USAGE_MEDIA).setContentType(C.AUDIO_CONTENT_TYPE_MUSIC).build();
        DefaultRenderersFactory renderers=new DefaultRenderersFactory(this){
            @Override protected AudioSink buildAudioSink(Context context,boolean floatOutput,
                                                          boolean playbackParams){
                return new DefaultAudioSink.Builder(context)
                        .setEnableFloatOutput(false)
                        .setEnableAudioTrackPlaybackParams(playbackParams)
                        .setAudioProcessors(new AudioProcessor[]{immersiveProcessor})
                        .build();
            }
        };
        player=new ExoPlayer.Builder(this,renderers).build();
        player.setAudioAttributes(audio,true);
        player.setHandleAudioBecomingNoisy(true);
        player.addListener(new Player.Listener(){
            @Override public void onIsPlayingChanged(boolean value){playing=value;}
            @Override public void onPlaybackStateChanged(int state){
                if(state==Player.STATE_READY)loading=false;
                if(state==Player.STATE_ENDED){
                    playing=false;loading=false;
                    if(autoplay && !endQueued){
                        endQueued=true;
                        handler.post(()->{
                            endQueued=false;
                            if(player!=null && player.getPlaybackState()==Player.STATE_ENDED)
                                advance(1,true);
                        });
                    }
                }
            }
            @Override public void onPlayerError(PlaybackException error){
                loading=false;playing=false;
                statusMessage="Playback failed; try another track";
                Log.e(TAG,"ExoPlayer failed",error);
            }
        });
        session=new MediaSession.Builder(this,player).setId("levimusic").build();
        handler.post(snapshot);
    }
    private final Runnable snapshot=new Runnable(){
        @Override public void run(){
            if(player!=null){
                try{
                    if(spotifyMode){refreshSpotify();if(minecraftConnected&&SystemClock.uptimeMillis()-minecraftHeartbeat>12000){stopFromGame();return;}handler.postDelayed(this,400);return;}
                    positionMs=Math.max(0,player.getCurrentPosition());
                    durationMs=Math.max(0,player.getDuration());
                    playing=player.isPlaying();
                    captureBeat();
                    applyImmersiveSound();
                    if(minecraftConnected&&SystemClock.uptimeMillis()-minecraftHeartbeat>12000){
                        stopFromGame();return;
                    }
                }catch(RuntimeException ignored){}
                handler.postDelayed(this,beatEnabled?90:400);
            }
        }
    };
    @Override public int onStartCommand(Intent intent,int flags,int startId){
        int original=super.onStartCommand(intent,flags,startId);
        if(intent!=null&&ACTION_READY.equals(intent.getAction())) {
            try{startForeground(NOTIFICATION_ID,makeNotification("Connected to Minecraft"));
            }catch(Exception e){Log.w(TAG,"Idle player foreground service unavailable",e);}
            return START_STICKY;
        }
        if(intent!=null&&ACTION_PLAY.equals(intent.getAction())){
            try{startForeground(NOTIFICATION_ID,makeNotification("Connecting to music..."));}
            catch(Exception e){Log.e(TAG,"Cannot begin foreground media service",e);}
            MusicCatalog.Song selected=MusicCatalog.find(intent.getStringExtra("track_id"));
            if(selected!=null)startTrack(selected);
            return START_STICKY;
        }
        return original;
    }
    private Notification makeNotification(String caption){
        Intent open=new Intent(this,MainActivity.class);
        PendingIntent pending=PendingIntent.getActivity(this,0,open,
                PendingIntent.FLAG_IMMUTABLE|PendingIntent.FLAG_UPDATE_CURRENT);
        return new Notification.Builder(this,CHANNEL)
                .setSmallIcon(R.drawable.ic_notification)
                .setContentTitle("LeviMusic")
                .setContentText(caption)
                .setContentIntent(pending)
                .setOngoing(true)
                .build();
    }
    private void startTrack(MusicCatalog.Song selected){
        if(selected==null||player==null)return;
        navigationGeneration++;
        if(SpotifyWebEngine.isSpotify(selected.id)){startSpotify(selected);return;}
        if(spotifyMode){SpotifyWebEngine.command("player.pause",new JSONObject());spotifyMode=false;spotifyAd=false;}
        if(recentSongs.isEmpty() || !selected.id.equals(recentSongs.peekLast())){
            recentSongs.addLast(selected.id);
            while(recentSongs.size()>16)recentSongs.removeFirst();
        }
        song=selected;
        pendingNext=false;
        loading=true;playing=false;positionMs=0L;durationMs=selected.durationMs;
        if(!MusicCatalog.isPlaylistQueue())fillRadio();
        statusMessage="Resolving stream...";
        player.stop();
        resolver.execute(()->{
            try{
                java.io.File offline=OfflineLibrary.file(this,selected.id);
                String source=offline!=null&&offline.isFile()&&offline.length()>0
                    ?Uri.fromFile(offline).toString():MusicCatalog.resolveAudio(selected);
                handler.post(()->{
                    if(player==null||song!=selected)return;
                    MediaMetadata.Builder meta=new MediaMetadata.Builder()
                            .setTitle(selected.title).setArtist(selected.artist);
                    if(selected.art!=null && selected.art.startsWith("https://")){
                        meta.setArtworkUri(Uri.parse(selected.art));
                    }
                    MediaItem item=new MediaItem.Builder()
                            .setMediaId(selected.id)
                            .setUri(Uri.parse(source))
                            .setMediaMetadata(meta.build()).build();
                    player.setMediaItem(item);
                    player.prepare();
                    player.play();
                    statusMessage=source.startsWith("file:")?"Playing offline":"Streaming";
                });
            }catch(Exception error){
                Log.w(TAG,"Stream unavailable",error);
                handler.post(()->{
                    if(song==selected){
                        loading=false;playing=false;
                        statusMessage="Stream unavailable: "+(error.getMessage()==null?"try another song":error.getMessage());
                    }
                });
            }
        });
    }
    private void startSpotify(MusicCatalog.Song selected){
        spotifyMode=true;spotifyAd=false;spotifyFailure="";song=selected;pendingNext=false;loading=true;playing=false;
        positionMs=0;durationMs=selected.durationMs;spotifyStartedAt=SystemClock.uptimeMillis();
        spotifyExpected=selected.id;statusMessage="Starting Spotify Web Player...";
        player.stop();releaseBeat();releaseImmersiveSound();
        final int generation=navigationGeneration;
        resolver.execute(()->{
            try{
                if(!spotifyMode||navigationGeneration!=generation)return;
                JSONObject args=new JSONObject().put("contextUri",SpotifyWebEngine.uri(selected.id));
                if(MusicCatalog.isPlaylistQueue()){
                    List<MusicCatalog.Song> queued=MusicCatalog.queueSnapshot();
                    org.json.JSONArray order=new org.json.JSONArray();
                    boolean spotifyOnly=true;
                    for(MusicCatalog.Song entry:queued){
                        if(!SpotifyWebEngine.isSpotify(entry.id)){spotifyOnly=false;break;}
                        order.put(SpotifyWebEngine.uri(entry.id));
                    }
                    if(spotifyOnly&&order.length()>1)args.put("order",order).put("trackUri",SpotifyWebEngine.uri(selected.id));
                }
                SpotifyWebEngine.call("player.play",args,18);
                if(!spotifyMode)SpotifyWebEngine.command("player.pause",new JSONObject());
                handler.post(()->{if(spotifyMode&&navigationGeneration==generation)statusMessage="Waiting for Spotify playback";});
            }catch(Exception e){
                handler.post(()->{if(spotifyMode&&navigationGeneration==generation){loading=false;playing=false;spotifyFailure="Spotify: "+e.getMessage();statusMessage=spotifyFailure;}});
            }
        });
    }
    private void spotifyControl(String action,long seek){
        try{
            JSONObject args=new JSONObject();String method="";
            switch(action){
                case "play":method="player.resume";break;
                case "pause":method="player.pause";break;
                case "seek":method="player.seek";args.put("positionMs",Math.max(0,seek));break;
                case "next":case "previous":
                    if(MusicCatalog.isPlaylistQueue()&&song!=null){
                        MusicCatalog.Song next=MusicCatalog.neighbor(song.id,"next".equals(action)?1:-1,true);
                        if(next!=null){startTrack(next);return;}
                    }
                    method="next".equals(action)?"player.next":"player.previous";break;
                case "repeat_cycle":
                    repeatMode="all".equals(repeatMode)?"one":"one".equals(repeatMode)?"off":"all";
                    method="player.setRepeat";args.put("mode","one".equals(repeatMode)?2:"all".equals(repeatMode)?1:0);break;
                case "shuffle_toggle":
                    boolean sh=!MusicCatalog.isShuffle();MusicCatalog.setShuffle(sh,song==null?"":song.id);
                    method="player.setShuffle";args.put("on",sh);break;
                case "autoplay_on":autoplay=true;return;
                case "autoplay_off":autoplay=false;return;
                default:return;
            }
            final String request=method;
            final int generation=navigationGeneration;
            resolver.execute(()->{try{if(spotifyMode&&navigationGeneration==generation)SpotifyWebEngine.call(request,args,10);}catch(Exception e){handler.post(()->{if(spotifyMode&&navigationGeneration==generation)statusMessage="Spotify control: "+e.getMessage();});}});
        }catch(Exception e){statusMessage="Spotify control unavailable";}
    }
    private void refreshSpotify(){
        JSONObject s=SpotifyWebEngine.state(),item=s==null?null:s.optJSONObject("track");
        if(!SpotifyWebEngine.ready()){loading=false;playing=false;statusMessage=SpotifyWebEngine.message();return;}
        if(item==null){playing=false;if(SystemClock.uptimeMillis()-spotifyStartedAt>18000){loading=false;statusMessage=spotifyFailure.isEmpty()?"Spotify did not start; open Web Player and try again":spotifyFailure;}return;}
        SpotifyLink link=SpotifyLink.parse(item.optString("uri"));
        if("ad".equals(item.optString("kind"))){
            spotifyAd=true;playing=!s.optBoolean("isPaused",true);loading=false;positionMs=0;durationMs=0;
            statusMessage="Spotify advertisement";return;
        }
        spotifyAd=false;
        if(link==null||link.isPlaylist())return;
        String id=link.trackKey();
        if(!spotifyExpected.isEmpty()&&!spotifyExpected.equals(id)){
            if(SystemClock.uptimeMillis()-spotifyStartedAt<18000)return;
            if(!spotifyFailure.isEmpty()){loading=false;playing=false;statusMessage=spotifyFailure;return;}
            spotifyExpected="";statusMessage="Spotify may restrict requested track";
        }else if(spotifyExpected.equals(id)){spotifyExpected="";spotifyFailure="";}
        if(song==null||!id.equals(song.id)){
            StringBuilder a=new StringBuilder();org.json.JSONArray ar=item.optJSONArray("artists");
            if(ar!=null)for(int i=0;i<ar.length();i++){JSONObject x=ar.optJSONObject(i);if(x!=null){if(a.length()>0)a.append(", ");a.append(x.optString("name"));}}
            song=new MusicCatalog.Song(id,item.optString("name"),a.toString(),link.url(),item.optString("image"),item.optLong("durationMs"));
        }
        positionMs=SpotifyWebEngine.position(s);durationMs=Math.max(0,s.optLong("durationMs",song.durationMs));
        playing=!s.optBoolean("isPaused",true)&&!s.optBoolean("isBuffering");
        loading=s.optBoolean("isBuffering");statusMessage=loading?"Spotify buffering":playing?"Spotify Web Player":"Spotify paused";
    }
    private JSONObject makeStatus(){
        JSONObject json=new JSONObject();
        MusicCatalog.Song current=song;
        try{
            json.put("available",current!=null)
                .put("provider",spotifyMode?"Spotify Web Player (experimental)":"LeviMusic • YouTube (unofficial)")
                .put("art",current==null||spotifyAd?"":current.art)
                .put("id",current==null||spotifyAd?"":current.id)
                .put("title",current==null||spotifyAd?"":current.title)
                .put("artist",spotifyAd?"Spotify advertisement":current==null?"":current.artist)
                .put("playing",playing)
                .put("loading",loading)
                .put("autoplay",autoplay)
                .put("repeatMode",repeatMode)
                .put("shuffle",MusicCatalog.isShuffle())
                .put("immersiveEnvironment",spotifyMode?"open":immersiveEnvironment)
                .put("queueMode",MusicCatalog.isPlaylistQueue()?"playlist":"radio")
                .put("nextCount",MusicCatalog.upcomingCount(current==null?"":current.id))
                .put("positionMs",positionMs)
                .put("durationMs",durationMs)
                .put("message",statusMessage);
        }catch(Exception ignored){}
        return json;
    }
    @Override public MediaSession onGetSession(MediaSession.ControllerInfo info){return session;}
    @Override public void onDestroy(){
        active=null;
        if(spotifyMode)SpotifyWebEngine.command("player.pause",new JSONObject());
        releaseBeat();
        releaseImmersiveSound();
        handler.removeCallbacks(snapshot);
        resolver.shutdownNow();
        radioWorker.shutdownNow();
        if(session!=null){session.release();session=null;}
        if(player!=null){player.release();player=null;}
        super.onDestroy();
    }
}

