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
    private ImmersiveAudioProcessor immersiveProcessor=new ImmersiveAudioProcessor();
    private ExoPlayer incoming,outgoing;
    private ImmersiveAudioProcessor incomingProcessor,outgoingProcessor;
    private boolean normalizeEnabled,ambientEnabled;
    private String equalizerBands=AudioTuning.preset(0);
    public static void tuning(Context c,String bands,int quality){
        String clean=AudioTuning.sanitize(bands);int q=Math.max(0,Math.min(3,quality));MusicCatalog.playbackQuality=q;
        android.content.SharedPreferences prefs=c.getSharedPreferences("audio_options",Context.MODE_PRIVATE);if(!clean.equals(prefs.getString("eqBands",""))||prefs.getInt("quality",-1)!=q)prefs.edit().putString("eqBands",clean).putInt("quality",q).apply();
        PlayerService p=active;if(p!=null)p.handler.post(()->{if(p.equalizerBands.equals(clean))return;p.equalizerBands=clean;p.immersiveProcessor.setEqualizer(clean);if(p.incomingProcessor!=null)p.incomingProcessor.setEqualizer(clean);if(p.outgoingProcessor!=null)p.outgoingProcessor.setEqualizer(clean);});
    }
    private volatile float ambientLevel;
    public static void audioOptions(Context c,boolean normalize,boolean ambient){
        android.content.SharedPreferences prefs=c.getSharedPreferences("audio_options",Context.MODE_PRIVATE);
        if(prefs.getBoolean("normalize",false)!=normalize||prefs.getBoolean("ambient",false)!=ambient)prefs.edit().putBoolean("normalize",normalize).putBoolean("ambient",ambient).apply();
        PlayerService p=active;if(p!=null)p.handler.post(()->{p.normalizeEnabled=normalize;p.ambientEnabled=ambient;p.immersiveProcessor.setOptions(normalize,ambient);if(p.incomingProcessor!=null)p.incomingProcessor.setOptions(normalize,ambient);if(p.outgoingProcessor!=null)p.outgoingProcessor.setOptions(normalize,false);if(!ambient)p.ambientLevel=0;});
    }
    private MusicCatalog.Song stagedSong;
    private String stagedProvider="";
    private int stageSerial;
    private boolean stageManual;
    private volatile boolean fadeEnabled;
    private volatile int fadeSeconds=5;
    private long fadeStart,fadeLength,stageRetryAt,stageStartedAt,lastRecoverySave,fadeTickAt,fadePlayed;
    private boolean recoveryPending;
    private long recoveryPosition;
    private final ExecutorService preloadWorker=Executors.newSingleThreadExecutor();
    private java.util.concurrent.Future<?> preloadTask;
    private final Handler fadeHandler=new Handler(Looper.getMainLooper());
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
    private volatile String extensionProvider="";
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
    private int countedGeneration=-1;
    private int streamRetries=0;
    private long lastRetryAt=0;
    private void retryStream(MusicCatalog.Song target,long position,int generation){
        if(target==null||generation!=navigationGeneration||song!=target)return;
        if(streamRetries>=2){loading=false;playing=false;recoveryPending=true;recoveryPosition=Math.max(0,position);statusMessage="Playback interrupted · press Play to resume";saveRecovery(true);return;}
        int attempt=++streamRetries;lastRetryAt=SystemClock.uptimeMillis();
        loading=true;playing=false;statusMessage="Reconnecting ("+attempt+"/2)…";
        handler.postDelayed(()->{if(player!=null&&generation==navigationGeneration&&song==target&&loading)startTrackAt(target,position);},attempt*1500L);
    }
    private boolean endQueued=false;
    private boolean radioFilling=false, pendingNext=false;

    public static void configureCrossfade(Context context,boolean enabled,int seconds){
        int clamped=Math.max(1,Math.min(10,seconds));
        android.content.SharedPreferences prefs=context.getSharedPreferences("crossfade",Context.MODE_PRIVATE);
        if(prefs.getBoolean("enabled",false)!=enabled||prefs.getInt("seconds",5)!=clamped)
            prefs.edit().putBoolean("enabled",enabled).putInt("seconds",clamped).apply();
        PlayerService s=active;if(s!=null)s.handler.post(()->{if(s.fadeEnabled==enabled&&s.fadeSeconds==clamped)return;s.fadeEnabled=enabled;s.fadeSeconds=clamped;if(!enabled){s.clearStage();s.finishFade();}});
    }
    public static boolean isActive(){return active!=null;}
    public static void setEnvironment(String value){
        String safe="underwater".equals(value)?"underwater":"cave".equals(value)?"cave":"open";
        requestedImmersiveEnvironment=safe;
        PlayerService current=active;
        if(current==null){Log.i(TAG,"Immersive environment queued: "+safe);return;}
        current.handler.post(()->{current.immersiveProcessor.setEnvironment(safe);if(current.incomingProcessor!=null)current.incomingProcessor.setEnvironment(safe);if(current.outgoingProcessor!=null)current.outgoingProcessor.setEnvironment(safe);});
        current.handler.post(()->{
            if(!safe.equals(current.immersiveEnvironment))
                Log.i(TAG,"Immersive environment applied: "+safe);
            current.immersiveEnvironment=safe;
            // PCM DSP already applies the environment; avoid duplicate hardware EQ/reverb.
            current.releaseImmersiveSound();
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
            current.immersiveProcessor.setReactive(enabled);
            if(current.incomingProcessor!=null)current.incomingProcessor.setReactive(enabled);
            if(!enabled)current.releaseBeat();
        });
    }
    public static JSONObject getBeatStatus(Context context){
        PlayerService current=active;
        boolean permitted=context.checkSelfPermission(Manifest.permission.RECORD_AUDIO)==PackageManager.PERMISSION_GRANTED;
        JSONObject result=new JSONObject();
        PcmSpectrum.Frame pcm=current==null?PcmSpectrum.Frame.EMPTY:current.immersiveProcessor.spectrum();
        boolean pcmReady=current!=null&&current.playing&&current.beatEnabled&&pcm.fresh();
        try{result.put("enabled",current!=null&&current.beatEnabled)
            .put("available",pcmReady||(current!=null&&current.beatCaptured&&current.playing&&permitted))
            .put("permissionRequired",!pcmReady&&!permitted)
            .put("strength",pcmReady?Math.max(pcm.energy,pcm.onset):current==null?0:current.beatValue)
            .put("beatCount",pcmReady?pcm.beatCount:current==null?0:current.beatCount)
            .put("spectrumAvailable",pcmReady)
            .put("bands",pcmReady?pcm.bandsCsv():"").put("trace",pcmReady?pcm.traceCsv():"")
            .put("bass",pcmReady?pcm.bass:0).put("mid",pcmReady?pcm.mid:0).put("treble",pcmReady?pcm.treble:0)
            .put("onset",pcmReady?pcm.onset:0).put("bpm",pcmReady?pcm.bpm:0).put("confidence",pcmReady?pcm.confidence:0)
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
        immersiveProcessor.setReactive(beatEnabled);
        if(beatEnabled&&player!=null&&player.isPlaying()&&immersiveProcessor.spectrum().fresh()){beatCaptured=true;return;}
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
        try{return current.player==null?current.positionMs:
            Math.max(0,current.player.getCurrentPosition());}
        catch(RuntimeException ignored){return current.positionMs;}
    }
    public static boolean play(Context ctx,MusicCatalog.Song s) {
        if(s==null)return false;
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
                switch(action){
                    case "play": if(instance.recoveryPending)instance.resumeRecovered();else instance.player.play();break;
                    case "pause": if(instance.loading){instance.navigationGeneration++;instance.loading=false;instance.recoveryPending=true;instance.recoveryPosition=instance.positionMs;} instance.finishFade();instance.clearStage();instance.player.pause();instance.saveRecovery(true);break;
                    case "seek": instance.finishFade();instance.clearStage();if(instance.recoveryPending){instance.recoveryPosition=Math.max(0,seek);instance.positionMs=instance.recoveryPosition;}else instance.player.seekTo(Math.max(0,seek));instance.saveRecovery(true);break;
                    case "next": instance.advance(1,false);break;
                    case "autoplay_on": instance.autoplay=true;break;
                    case "autoplay_off": instance.autoplay=false;break;
                    case "previous": instance.advance(-1,false);break;
                    case "repeat_cycle":
                        instance.clearStage();instance.repeatMode="all".equals(instance.repeatMode)?"one":
                                "one".equals(instance.repeatMode)?"off":"all";break;
                    case "shuffle_toggle": {
                        String id=instance.song==null?"":instance.song.id;
                        instance.clearStage();MusicCatalog.setShuffle(!MusicCatalog.isShuffle(),id);break;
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
                instance.navigationGeneration++;instance.loading=false;instance.saveRecovery(true);instance.clearStage();instance.finishFade();if(instance.player!=null){instance.player.pause();instance.player.stop();}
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
        if(current==null || MusicCatalog.isPlaylistQueue() || radioFilling)return;
        int required=6-MusicCatalog.upcomingCount(current.id);
        if(required<=0){
            if(pendingNext){pendingNext=false;advance(1,false);}
            return;
        }
        radioFilling=true;
        final int generation=navigationGeneration;
        final List<String> excluded=new ArrayList<>(MusicCatalog.excludedIds(new ArrayList<>(recentSongs)));
        radioWorker.execute(()->{
            List<MusicCatalog.Song> recent=PlaylistStore.songs(this,"Recently Played");for(int i=0;i<Math.min(35,recent.size());i++)excluded.add(recent.get(i).id);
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
                PlaylistStore.rememberDiscovery(batch);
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
        app.myspoti.extensions.LeviSources.init(new java.io.File(getFilesDir(),"orpheon-extensions"));
        immersiveEnvironment=requestedImmersiveEnvironment;
        immersiveProcessor.setEnvironment(immersiveEnvironment);
        android.content.SharedPreferences options=getSharedPreferences("audio_options",MODE_PRIVATE);
        equalizerBands=AudioTuning.sanitize(options.getString("eqBands",AudioTuning.preset(0)));immersiveProcessor.setEqualizer(equalizerBands);MusicCatalog.playbackQuality=options.getInt("quality",0);
        normalizeEnabled=options.getBoolean("normalize",false);ambientEnabled=options.getBoolean("ambient",false);immersiveProcessor.setOptions(normalizeEnabled,ambientEnabled);
        BridgeApi.ensureStarted(getApplicationContext());
        NotificationManager notifications=(NotificationManager)getSystemService(NOTIFICATION_SERVICE);
        if(notifications!=null && Build.VERSION.SDK_INT>=26){
            NotificationChannel chan=new NotificationChannel(CHANNEL,"LeviMusic Playback",NotificationManager.IMPORTANCE_LOW);
            chan.setDescription("Playback controller while playing music");
            notifications.createNotificationChannel(chan);
        }
        android.content.SharedPreferences prefs=getSharedPreferences("crossfade",MODE_PRIVATE);
        fadeEnabled=prefs.getBoolean("enabled",false);fadeSeconds=Math.max(1,Math.min(10,prefs.getInt("seconds",5)));
        player=makePlayer(immersiveProcessor,true);
        bindPlayer(player);
        session=new MediaSession.Builder(this,player).setId("levimusic").build();
        restoreRecovery();handler.post(snapshot);
    }
    private void restoreRecovery(){
        PlaybackRecovery.State saved=PlaybackRecovery.load(this);if(saved==null)return;
        song=saved.song;positionMs=recoveryPosition=saved.position;durationMs=song.durationMs;
        repeatMode=saved.repeat;autoplay=saved.autoplay;recoveryPending=true;statusMessage="Ready to resume";
        MusicCatalog.restoreQueue(saved.queue,saved.original,saved.playlist,saved.shuffle);
    }
    private void resumeRecovered(){if(!recoveryPending||song==null)return;streamRetries=0;long at=recoveryPosition;startTrackAt(song,at);}
    private void saveRecovery(boolean force){
        if(song==null||loading||player==null)return;
        long now=SystemClock.uptimeMillis();if(!force&&now-lastRecoverySave<5000)return;
        lastRecoverySave=now;long pos=recoveryPending?recoveryPosition:Math.max(0,player.getCurrentPosition());
        PlaybackRecovery.save(this,song,pos,repeatMode,autoplay);
    }
    private ExoPlayer makePlayer(ImmersiveAudioProcessor processor,boolean focus){
        AudioAttributes audio=new AudioAttributes.Builder()
                .setUsage(C.USAGE_MEDIA).setContentType(C.AUDIO_CONTENT_TYPE_MUSIC).build();
        DefaultRenderersFactory renderers=new DefaultRenderersFactory(this){
            @Override protected AudioSink buildAudioSink(Context context,boolean floatOutput,
                                                          boolean playbackParams){
                return new DefaultAudioSink.Builder(context)
                        .setEnableFloatOutput(false)
                        .setEnableAudioTrackPlaybackParams(playbackParams)
                        .setAudioProcessors(new AudioProcessor[]{processor})
                        .build();
            }
        };
        ExoPlayer p=new ExoPlayer.Builder(this,renderers).build();
        p.setAudioAttributes(audio,focus);p.setHandleAudioBecomingNoisy(focus);return p;
    }
    private void bindPlayer(ExoPlayer bound){
        bound.addListener(new Player.Listener(){
            @Override public void onIsPlayingChanged(boolean value){if(player==bound){playing=value;if(!value&&!bound.getPlayWhenReady()){finishFade();clearStage();saveRecovery(true);}}}
            @Override public void onPlaybackStateChanged(int state){
                if(player!=bound)return;
                if(state==Player.STATE_READY){loading=false;saveRecovery(true);if(countedGeneration!=navigationGeneration&&song!=null){countedGeneration=navigationGeneration;PlaylistStore.recordRecent(PlayerService.this,song);}}
                if(state==Player.STATE_ENDED){
                    playing=false;loading=false;
                    if(incoming!=null&&incoming.getPlaybackState()==Player.STATE_READY&&(stageManual||autoplay)){promoteStage();return;}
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
                if(player!=bound)return;finishFade();
                loading=false;playing=false;
                retryStream(song,Math.max(positionMs,bound.getCurrentPosition()),navigationGeneration);
                Log.e(TAG,"ExoPlayer failed",error);
            }
        });
    }
    private final Runnable snapshot=new Runnable(){
        @Override public void run(){
            if(player!=null){
                try{
                    if(!recoveryPending&&!loading){positionMs=Math.max(0,player.getCurrentPosition());durationMs=Math.max(0,player.getDuration());}
                    playing=player.isPlaying();ListeningStats.tick(PlayerService.this,playing&&!loading&&!recoveryPending);
                    if(fadeEnabled||MusicCatalog.isPlaylistQueue())checkCrossfade();
                    if(playing&&streamRetries>0&&SystemClock.uptimeMillis()-lastRetryAt>30000)streamRetries=0;
                    if(playing)saveRecovery(false);
                    captureBeat();
                    ambientLevel=ambientEnabled&&playing?immersiveProcessor.intensity():0f;
                    if(minecraftConnected&&SystemClock.uptimeMillis()-minecraftHeartbeat>12000){
                        stopFromGame();return;
                    }
                }catch(RuntimeException ignored){}
                handler.postDelayed(this,beatEnabled?90:fadeEnabled||MusicCatalog.isPlaylistQueue()?180:400);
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
        streamRetries=0;
        if(fadeEnabled&&player.isPlaying()&&song!=null){finishFade();stageTrack(selected,true);return;}
        startTrackAt(selected,0);
    }
    private void startTrackAt(MusicCatalog.Song selected,long resumeAt){
        if(selected==null||player==null)return;
        recoveryPending=false;clearStage();finishFade();
        navigationGeneration++;
        final int generation=navigationGeneration;
        extensionProvider="";
        if(recentSongs.isEmpty() || !selected.id.equals(recentSongs.peekLast())){
            recentSongs.addLast(selected.id);
            while(recentSongs.size()>16)recentSongs.removeFirst();
        }
        song=selected;
        pendingNext=false;
        loading=true;playing=false;positionMs=Math.max(0,resumeAt);durationMs=selected.durationMs;
        if(!MusicCatalog.isPlaylistQueue())fillRadio();
        statusMessage="Resolving stream...";
        player.stop();
        resolver.execute(()->{
            try{
                if(generation!=navigationGeneration)return;
                java.io.File offline=OfflineLibrary.file(this,selected.id);
                boolean device=LocalStorage.isId(selected.id);
                boolean local=device||offline!=null&&offline.isFile()&&offline.length()>0;
                app.myspoti.extensions.LeviSources.Resolved extension=null;
                if(!local){
                    try{extension=app.myspoti.extensions.LeviSources.resolve(selected.spotifyId,selected.title,selected.artist,selected.album,selected.durationMs,selected.art,selected.isrc);}
                    catch(Exception unavailable){/* No eligible extension: use the normal YouTube route. */}
                }
                final app.myspoti.extensions.LeviSources.Resolved resolved=extension;
                String source=device?LocalStorage.address(this,selected):local?Uri.fromFile(offline).toString():resolved!=null?OrpheonMediaSource.address(resolved.getAudio()):MusicCatalog.resolveAudio(selected);
                handler.post(()->{
                    if(player==null||song!=selected||generation!=navigationGeneration)return;
                    MediaMetadata.Builder meta=new MediaMetadata.Builder()
                            .setTitle(selected.title).setArtist(selected.artist);
                    if(selected.art!=null && selected.art.startsWith("https://")){
                        meta.setArtworkUri(Uri.parse(selected.art));
                    }
                    MediaItem item=new MediaItem.Builder()
                            .setMediaId(selected.id)
                            .setUri(Uri.parse(source))
                            .setMediaMetadata(meta.build()).build();
                    try{
                        if(resolved!=null){
                            extensionProvider=resolved.getProvider();
                            player.setMediaSource(OrpheonMediaSource.create(item,resolved.getAudio()));
                        }else player.setMediaItem(item);
                        if(resumeAt>0)player.seekTo(resumeAt);
                        player.prepare();player.play();
                        statusMessage=device?"Playing from Local Storage":local?"Playing offline":resolved!=null?"Streaming via "+resolved.getProvider():"Streaming";
                    }catch(Exception e){retryStream(selected,resumeAt,generation);}
                });
            }catch(Exception error){
                Log.w(TAG,"Stream unavailable",error);
                handler.post(()->{
                    if(song==selected&&generation==navigationGeneration){
                        loading=false;playing=false;
                        retryStream(selected,resumeAt,generation);
                    }
                });
            }
        });
    }
    private void clearStage(){
        stageSerial++;stagedSong=null;stageManual=false;stagedProvider="";
        if(preloadTask!=null){preloadTask.cancel(true);preloadTask=null;}
        if(incoming!=null){incoming.release();incoming=null;}incomingProcessor=null;
    }
    private void finishFade(){
        fadeHandler.removeCallbacks(fadeStep);
        if(outgoing!=null){outgoing.release();outgoing=null;}outgoingProcessor=null;
        if(player!=null)player.setVolume(1f);
    }
    private final Runnable fadeStep=new Runnable(){public void run(){
        if(outgoing==null||player==null)return;
        long now=SystemClock.uptimeMillis();
        if(player.isPlaying())fadePlayed+=Math.max(0,now-fadeTickAt);
        fadeTickAt=now;
        if(now-fadeStart>fadeLength+3500||outgoing.getPlaybackState()==Player.STATE_ENDED){finishFade();return;}
        float t=Math.min(1f,fadePlayed/(float)Math.max(1,fadeLength));
        // Equal-power envelopes avoid a pronounced dip at the midpoint.
        outgoing.setVolume((float)Math.cos(t*Math.PI*.5));player.setVolume((float)Math.sin(t*Math.PI*.5));
        if(t>=1f)finishFade();else fadeHandler.postDelayed(this,25);
    }};
    private MusicCatalog.Song crossfadeNext(){
        if(song==null||!autoplay)return null;
        if("one".equals(repeatMode))return song;
        return MusicCatalog.neighbor(song.id,1,MusicCatalog.isPlaylistQueue()||"all".equals(repeatMode));
    }
    private void checkCrossfade(){
        if(player==null||outgoing!=null||song==null||!player.isPlaying())return;
        if(stagedSong!=null&&SystemClock.uptimeMillis()-stageStartedAt>25000L&&(incoming==null||incoming.getPlaybackState()!=Player.STATE_READY)){clearStage();stageRetryAt=SystemClock.uptimeMillis()+4000;}
        long remaining=player.getDuration()-player.getCurrentPosition();
        if(remaining<=0)return;
        MusicCatalog.Song next=crossfadeNext();
        if(stageManual){if(incoming!=null&&incoming.getPlaybackState()==Player.STATE_READY)promoteStage();return;}
        if(stagedSong!=null&&(next==null||!stagedSong.id.equals(next.id)))clearStage();
        if(next==null)return;
        if(stagedSong==null&&SystemClock.uptimeMillis()>=stageRetryAt&&remaining<=(fadeEnabled?fadeSeconds*1000L:0)+12000L)stageTrack(next,false);
        if(fadeEnabled&&incoming!=null&&incoming.getPlaybackState()==Player.STATE_READY&&remaining<=fadeSeconds*1000L)promoteStage();
    }
    private void stageTrack(MusicCatalog.Song target,boolean manual){
        if(target==null||player==null)return;
        if(stagedSong!=null&&target.id.equals(stagedSong.id)){stageManual|=manual;if(stageManual&&incoming!=null&&incoming.getPlaybackState()==Player.STATE_READY)promoteStage();return;}
        clearStage();stagedSong=target;stageManual=manual;stageStartedAt=SystemClock.uptimeMillis();final int ticket=stageSerial;
        preloadTask=preloadWorker.submit(()->{
            try{
                java.io.File offline=OfflineLibrary.file(this,target.id);
                boolean device=LocalStorage.isId(target.id);
                boolean local=device||offline!=null&&offline.isFile()&&offline.length()>0;
                app.myspoti.extensions.LeviSources.Resolved ext=null;
                if(!local)try{ext=app.myspoti.extensions.LeviSources.resolve(target.spotifyId,target.title,target.artist,target.album,target.durationMs,target.art,target.isrc);}catch(Exception ignored){}
                final app.myspoti.extensions.LeviSources.Resolved resolved=ext;
                String address=device?LocalStorage.address(this,target):local?Uri.fromFile(offline).toString():resolved!=null?OrpheonMediaSource.address(resolved.getAudio()):MusicCatalog.resolveAudio(target);
                handler.post(()->{
                    if(player==null||ticket!=stageSerial||(!fadeEnabled&&!MusicCatalog.isPlaylistQueue()&&!stageManual))return;
                    try{
                        incomingProcessor=new ImmersiveAudioProcessor();incomingProcessor.setEnvironment(immersiveEnvironment);incomingProcessor.setOptions(normalizeEnabled,ambientEnabled);incomingProcessor.setReactive(beatEnabled);incomingProcessor.setEqualizer(equalizerBands);
                        incoming=makePlayer(incomingProcessor,false);
                        ExoPlayer prepared=incoming;prepared.setVolume(0f);
                        MediaMetadata.Builder meta=new MediaMetadata.Builder().setTitle(target.title).setArtist(target.artist);
                        if(target.art!=null&&target.art.startsWith("https://"))meta.setArtworkUri(Uri.parse(target.art));
                        MediaItem item=new MediaItem.Builder().setMediaId(target.id).setUri(Uri.parse(address)).setMediaMetadata(meta.build()).build();
                        if(resolved!=null)prepared.setMediaSource(OrpheonMediaSource.create(item,resolved.getAudio()));else prepared.setMediaItem(item);
                        stagedProvider=resolved==null?"":resolved.getProvider();
                        prepared.addListener(new Player.Listener(){
                            @Override public void onPlaybackStateChanged(int state){if(incoming==prepared&&state==Player.STATE_READY&&(stageManual||player.getPlaybackState()==Player.STATE_ENDED))promoteStage();}
                            @Override public void onPlayerError(PlaybackException e){if(incoming==prepared){Log.w(TAG,"Crossfade preload failed",e);stageFailed();}}
                        });
                        prepared.prepare();
                    }catch(Exception e){Log.w(TAG,"Crossfade prepare failed",e);stageFailed();}
                });
            }catch(Exception e){handler.post(()->{if(ticket==stageSerial){stageFailed();Log.w(TAG,"Crossfade source unavailable",e);}});}
        });
    }
    private void stageFailed(){
        boolean manual=stageManual;clearStage();stageRetryAt=SystemClock.uptimeMillis()+4000;
        if(manual)statusMessage="Next stream unavailable; current song continues";
    }
    private void promoteStage(){
        if(incoming==null||stagedSong==null||player==null||incoming.getPlaybackState()!=Player.STATE_READY)return;
        finishFade();
        ExoPlayer old=player,next=incoming;MusicCatalog.Song selected=stagedSong;
        long remaining=Math.max(0,old.getDuration()-old.getCurrentPosition());
        long length=fadeEnabled&&old.isPlaying()?Math.min(fadeSeconds*1000L,remaining):0;
        releaseBeat();releaseImmersiveSound();
        incoming=null;stagedSong=null;stageManual=false;stageSerial++;
        navigationGeneration++;pendingNext=false;endQueued=false;
        player=next;outgoingProcessor=immersiveProcessor;immersiveProcessor=incomingProcessor;incomingProcessor=null;
        song=selected;streamRetries=0;countedGeneration=navigationGeneration;PlaylistStore.recordRecent(this,selected);extensionProvider=stagedProvider;stagedProvider="";
        positionMs=0;durationMs=selected.durationMs;loading=false;
        recentSongs.addLast(selected.id);while(recentSongs.size()>16)recentSongs.removeFirst();
        bindPlayer(next);
        AudioAttributes audio=new AudioAttributes.Builder().setUsage(C.USAGE_MEDIA).setContentType(C.AUDIO_CONTENT_TYPE_MUSIC).build();
        old.setAudioAttributes(audio,false);old.setHandleAudioBecomingNoisy(false);
        next.setAudioAttributes(audio,true);next.setHandleAudioBecomingNoisy(true);
        session.setPlayer(next);
        if(length>80){outgoing=old;fadeStart=fadeTickAt=SystemClock.uptimeMillis();fadePlayed=0;fadeLength=length;next.setVolume(0f);next.play();fadeHandler.post(fadeStep);}
        else{old.release();outgoingProcessor=null;next.setVolume(1f);next.play();}
        statusMessage="Playing";saveRecovery(true);if(!MusicCatalog.isPlaylistQueue())fillRadio();
    }
    private JSONObject makeStatus(){
        JSONObject json=new JSONObject();
        MusicCatalog.Song current=song;
        try{
            json.put("available",current!=null)
                .put("provider",!extensionProvider.isEmpty()?"LeviMusic • "+extensionProvider:"LeviMusic • YouTube (unofficial)")
                .put("art",current==null?"":current.art)
                .put("id",current==null?"":current.id)
                .put("title",current==null?"":current.title)
                .put("artist",current==null?"":current.artist)
                .put("playing",playing)
                .put("loading",loading).put("recoverable",recoveryPending)
                .put("autoplay",autoplay)
                .put("repeatMode",repeatMode)
                .put("shuffle",MusicCatalog.isShuffle())
                .put("immersiveEnvironment",immersiveEnvironment)
                .put("ambientLevel",ambientLevel).put("crossfade",fadeEnabled).put("crossfadeSeconds",fadeSeconds)
                .put("queueMode",MusicCatalog.isPlaylistQueue()?"playlist":"radio")
                .put("nextCount",MusicCatalog.upcomingCount(current==null?"":current.id))
                .put("positionMs",positionMs)
                .put("durationMs",durationMs)
                .put("message",statusMessage).put("listeningStats",ListeningStats.summary(this));
        }catch(Exception ignored){}
        return json;
    }
    @Override public MediaSession onGetSession(MediaSession.ControllerInfo info){return session;}
    @Override public void onDestroy(){
        ListeningStats.flush(this);saveRecovery(true);active=null;
        clearStage();finishFade();
        releaseBeat();
        releaseImmersiveSound();
        handler.removeCallbacks(snapshot);
        resolver.shutdownNow();preloadWorker.shutdownNow();
        radioWorker.shutdownNow();
        if(session!=null){session.release();session=null;}
        if(player!=null){player.release();player=null;}
        super.onDestroy();
    }
}

