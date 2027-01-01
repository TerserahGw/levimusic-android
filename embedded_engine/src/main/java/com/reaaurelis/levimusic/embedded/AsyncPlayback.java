package com.reaaurelis.levimusic.embedded;

import android.content.Context;
import android.media.MediaPlayer;
import android.media.AudioAttributes;
import android.os.Handler;
import android.os.HandlerThread;
import android.os.SystemClock;
import android.util.Log;
import org.json.JSONObject;
import org.json.JSONArray;
import java.util.concurrent.*;

/** All player objects are confined to one looper. The extractor has a separate bounded worker. */
final class AsyncPlayback {
    interface Listener {void ready();void error();void ended();}
    interface Backend {
        void prepare(String url,int seek,Listener cb)throws Exception;
        void play();void pause();void seek(int ms);void volume(float v);void close();
        boolean playing();int position();int duration();String name();
        default boolean buffering(){return false;}
        default void effects(int env,boolean norm,boolean meter){}
        default float intensity(){return 0;}
        default PcmSpectrum.Frame spectrum(){return PcmSpectrum.Frame.EMPTY;}
        default void equalizer(String bands){}
        default void analysisRate(int hz){}
        default void discontinuity(){}
    }
    private static final class Platform implements Backend {
        private final MediaPlayer p=new MediaPlayer();
        private boolean ready;
        public void prepare(String url,int seek,Listener cb)throws Exception{
            p.setAudioAttributes(new AudioAttributes.Builder().setUsage(AudioAttributes.USAGE_MEDIA).setContentType(AudioAttributes.CONTENT_TYPE_MUSIC).build());
            p.setOnPreparedListener(m->{try{ready=true;if(seek>0)m.seekTo(seek);cb.ready();}catch(Exception|LinkageError e){cb.error();}});
            p.setOnErrorListener((m,a,b)->{cb.error();return true;});
            p.setOnCompletionListener(m->cb.ended());
            p.setDataSource(url);p.prepareAsync();
        }
        public void play(){if(ready)p.start();}
        public void pause(){if(ready&&p.isPlaying())p.pause();}
        public void seek(int ms){if(ready)p.seekTo(Math.max(0,ms));}
        public void volume(float v){p.setVolume(v,v);}
        public void close(){ready=false;p.release();}
        public boolean playing(){return ready&&p.isPlaying();}
        public int position(){return ready?Math.max(0,p.getCurrentPosition()):0;}
        public int duration(){return ready?Math.max(0,p.getDuration()):0;}
        public String name(){return "MediaPlayer";}
    }
    private final HandlerThread thread=new HandlerThread("LeviMusicAudio",android.os.Process.THREAD_PRIORITY_AUDIO);
    private final Handler handler;
    private static ThreadPoolExecutor boundedWorker(String name,int capacity){
        return new ThreadPoolExecutor(1,1,0L,TimeUnit.MILLISECONDS,new ArrayBlockingQueue<>(capacity),r->{Thread t=new Thread(r,name);t.setDaemon(true);return t;});
    }
    private final ThreadPoolExecutor resolver=boundedWorker("LeviMusicResolve",2);
    private final ThreadPoolExecutor recommendations=boundedWorker("LeviMusicRelated",1);
    private final ThreadPoolExecutor offlinePreviewWorker=boundedWorker("LyraOfflinePreview",1);
    private final ThreadPoolExecutor lyricsWorker=boundedWorker("LyraLyricsPrefetch",1);
    private Future<?> offlinePreviewTask;
    private volatile OfflineEnergyProfile offlinePreview,previousOfflinePreview;
    private int previewRequested=-1;
    private long previewAttemptAt;
    private synchronized void clearOfflinePreview(){if(offlinePreviewTask!=null)offlinePreviewTask.cancel(true);offlinePreviewTask=null;offlinePreview=null;previousOfflinePreview=null;previewRequested=-1;previewAttemptAt=0;offlinePreviewWorker.purge();}
    private synchronized void requestOfflinePreview(String path,int position,long ticket){
        if(closed||generation!=ticket||path.isEmpty())return;
        int window=OfflineEnergyProfile.windowStart(position);
        if(offlinePreview!=null&&offlinePreview.startMs==window)return;
        long now=SystemClock.elapsedRealtime();
        if(offlinePreviewTask!=null&&!offlinePreviewTask.isDone()){
            if(previewRequested==window)return;
            offlinePreviewTask.cancel(true);offlinePreviewWorker.purge();
        }
        if(previewRequested==window&&now-previewAttemptAt<10000)return;
        previewRequested=window;previewAttemptAt=now;
        try{offlinePreviewTask=offlinePreviewWorker.submit(()->{
            try{android.os.Process.setThreadPriority(android.os.Process.THREAD_PRIORITY_BACKGROUND);}catch(Exception ignored){}
            OfflineEnergyProfile result=OfflineMusicPreview.scan(path,window);
            synchronized(this){if(!closed&&generation==ticket&&previewRequested==window&&!Thread.currentThread().isInterrupted()){
                previousOfflinePreview=offlinePreview;offlinePreview=result;
            }}
        });}catch(RejectedExecutionException ignored){}
    }
    private float offlineEnergyAt(int position){
        OfflineEnergyProfile preview=offlinePreview,previous=previousOfflinePreview;
        float energy=preview==null?-1f:preview.energyAt(position);
        return energy>=0||previous==null?energy:previous.energyAt(position);
    }
    private volatile Context context;
    private volatile String snapshot="{\"state\":\"idle\"}";
    private volatile boolean closed;
    private volatile long generation;
    private long activeGeneration;
    private long fadePlayed,fadeTick;
    private Future<?> pending,prefetchTask,relatedTask,lyricsPrefetchTask;
    private volatile String prefetchId="",relatedId="",relatedResult="",lyricsPrefetchId="";
    private long prefetchAttemptAt;
    // Beta15 stream reliability: short signed-URL cache shared by start,
    // prefetch, back-skip and resume; resolver owner tracking so a rapid
    // skip aborts the stale HTTP call instead of queueing behind it.
    private final StreamReliability.StreamUrlCache streamCache=new StreamReliability.StreamUrlCache();
    private volatile Thread resolverThread;
    private volatile String resolverOwner="";
    private void resolverBegin(String owner){resolverThread=Thread.currentThread();resolverOwner=owner;}
    private void resolverEnd(String owner){if(owner.equals(resolverOwner)){resolverOwner="";resolverThread=null;}}
    private void cancelResolverCall(String ownerPrefix){
        Thread t=resolverThread;
        if(t!=null&&resolverOwner.startsWith(ownerPrefix))LocalEngine.cancelThread(t);
    }
    private Backend current,incoming,outgoing;
    private String state="idle",id="",backend="";
    private int volume=75,environment,fadeSeconds=5,seekAt,analysisHz=30;
    private boolean wanted=true,normalize,meter,fadeEnabled,wantsMedia3,oldWasPlaying;
    private long fadeStart,fadeDuration,prepareDeadline,requestedAt;
    private long resolveDeadline; // audio looper only; zero means no resolution pending
    private JSONArray candidates;
    private int candidateIndex;
    private JSONObject activeRequest;
    private final PlaybackRecovery recovery=new PlaybackRecovery();
    private final PlaybackRecovery.StallWatch stall=new PlaybackRecovery.StallWatch();
    private String playbackSource="";
    private boolean recovering,slowNetwork,hasPlayed,resumedAfterLongPause;
    private int lastPosition,lastDuration,effectiveQuality=-1;
    private long pausedAt,recoveryStartedAt;
    private volatile int quality;
    // Diagnostics (audio looper writes, publish() reads): last resolve and
    // first-sound latency, retries this generation, and which path served
    // the stream (offline/cache/prefetch/resolve/recovery/extension).
    private long diagResolveMs=-1,diagFirstSoundMs=-1;
    private int diagRetries;
    private String diagPath="",diagError="";
    private boolean diagCacheHit;
    private volatile long totalRetries;
    private String bands=AudioTuning.preset(0);
    AsyncPlayback(){thread.start();handler=new Handler(thread.getLooper());handler.post(tick);}
    void context(Context c){if(c!=null){Context app=c.getApplicationContext();context=app!=null?app:c;}}
    String status(){return snapshot;}
    private void publish(){
        if(activeGeneration!=generation)return;
        try{
            Backend p=current;
            if(p!=null&&(state.equals("ready")||state.equals("paused"))){lastPosition=p.position();lastDuration=p.duration();}
            PcmSpectrum.Frame spectrum=p==null?PcmSpectrum.Frame.EMPTY:p.spectrum();
            boolean reactive=p!=null&&state.equals("ready")&&p.playing()&&meter&&spectrum.fresh();
            float ahead=-1f;
            if(reactive&&activeRequest!=null){
                String path=activeRequest.optString("localPath");
                int position=p.position();
                if(!path.isEmpty()&&position>=0&&position<Integer.MAX_VALUE-8000){
                    int horizon=position+8000;
                    if(p.duration()>0)horizon=Math.min(horizon,Math.max(0,p.duration()-1));
                    requestOfflinePreview(path,horizon,activeGeneration);
                    ahead=offlineEnergyAt(position+2000);
                }
            }
            snapshot=new JSONObject().put("state",state).put("id",id)
                .put("position",p==null||state.equals("loading")?lastPosition:p.position()).put("duration",p==null||state.equals("loading")?lastDuration:p.duration())
                .put("playing",p!=null&&p.playing()&&state.equals("ready"))
                .put("backend",backend).put("source",playbackSource).put("recovering",recovering)
                .put("buffering",wanted&&p!=null&&state.equals("ready")&&p.buffering()).put("intensity",p==null?0:p.intensity())
                .put("spectrumAvailable",reactive).put("bands",reactive?spectrum.bandsCsv():"").put("trace",reactive?spectrum.traceCsv():"").put("bass",reactive?spectrum.bass:0).put("mid",reactive?spectrum.mid:0).put("treble",reactive?spectrum.treble:0)
                .put("energy",reactive?spectrum.energy:0).put("onset",reactive?spectrum.onset:0).put("beatCount",reactive?spectrum.beatCount:0).put("bpm",reactive?spectrum.bpm:0).put("confidence",reactive?spectrum.confidence:0)
                .put("beatAgeMs",reactive?spectrum.beatAgeMs:-1).put("spectrumStamp",reactive?Long.toString(spectrum.stamp):"0").put("spectrumAgeMs",reactive?spectrum.ageMs():1000).put("offlineEnergyAhead",ahead)
                .put("dsp",p!=null&&"Media3".equals(p.name()))
                .put("resolveMs",diagResolveMs).put("firstSoundMs",diagFirstSoundMs)
                .put("retries",diagRetries).put("totalRetries",totalRetries)
                .put("path",diagPath).put("error",diagError).put("qualityMode",effectiveQuality)
                .put("streamCacheHit",diagCacheHit)
                .put("streamCacheHits",streamCache.hits()).put("streamCacheMisses",streamCache.misses())
                .put("streamCacheSize",streamCache.size())
                .put("prefetchId",prefetchId)
                .put("prefetchArt",prefetchId.matches("[A-Za-z0-9_-]{11}")?"https://i.ytimg.com/vi/"+prefetchId+"/hqdefault.jpg":"")
                .toString();
        }catch(Exception|LinkageError e){snapshot="{\"state\":\"error\"}";}
    }
    private final Runnable tick=new Runnable(){public void run(){
        if(closed)return;
        try{
            if(outgoing!=null&&current!=null){
                long now=SystemClock.uptimeMillis();if(current.playing()&&outgoing.playing())fadePlayed+=Math.min(120,Math.max(0,now-fadeTick));fadeTick=now;
                float t=Math.min(1f,fadePlayed/(float)Math.max(1,fadeDuration));
                outgoing.volume(volume/100f*(float)Math.cos(t*Math.PI*.5));current.volume(volume/100f*(float)Math.sin(t*Math.PI*.5));
                if(t>=1||!outgoing.playing()||now-fadeStart>fadeDuration+3000)finishFade();
            }
            long elapsed=SystemClock.elapsedRealtime();
            if(activeGeneration==generation&&PlaybackRecovery.resolveExpired(resolveDeadline,elapsed))terminalError();
            // No endless loading: a generation that never reached sound (or
            // a mid-playback recovery) has a hard overall budget.
            else if(activeGeneration==generation&&state.equals("loading")&&
                StreamReliability.loadingExpired(hasPlayed?recoveryStartedAt:requestedAt,elapsed,hasPlayed))terminalError();
            if(current!=null&&state.equals("ready")&&activeGeneration==generation&&current.playing()&&!current.buffering())
                resumedAfterLongPause=false;
            if(current!=null&&state.equals("ready")&&activeGeneration==generation&&
                stall.stalled(elapsed,current.buffering(),wanted,current.position(),
                    StreamReliability.stallThresholdMs(resumedAfterLongPause))){
                stall.reset();slowNetwork=true;recover(activeGeneration,true);
            }else if(current==null||!state.equals("ready"))stall.reset();
            publish();
        }catch(Exception|LinkageError e){finishFade();}
        handler.postDelayed(this,outgoing==null?100:25);
    }};
    private static void release(Backend p){if(p!=null)try{p.close();}catch(Exception|LinkageError ignored){}}
    private void finishFade(){release(outgoing);outgoing=null;if(current!=null)try{current.volume(volume/100f);}catch(Exception|LinkageError ignored){}}
    private synchronized void clearPrefetch(boolean cancelCall){
        if(prefetchTask!=null)prefetchTask.cancel(true);
        if(cancelCall)cancelResolverCall("prefetch:");
        prefetchTask=null;prefetchId="";prefetchAttemptAt=0;
        resolver.purge();
    }
    synchronized void start(JSONObject j){
        if(closed)return;
        final String next=j.optString("id");final long ticket=++generation;
        clearOfflinePreview();
        final String previewPath=j.optString("localPath");
        if(!previewPath.isEmpty()&&j.optBoolean("meter"))requestOfflinePreview(previewPath,Math.max(0,j.optInt("seek")),ticket);
        if(pending!=null)pending.cancel(true);
        // Rapid skip: abort the stale resolve HTTP call so the single
        // resolver thread is free for this track instead of queueing.
        // A prefetch already resolving this same track is joined: it
        // lands in the stream cache and the task below hits it (dedupe).
        boolean joinPrefetch=next.equals(prefetchId)&&prefetchTask!=null&&!prefetchTask.isDone();
        final Future<?> joinedPrefetch=joinPrefetch?prefetchTask:null;
        cancelResolverCall("pending:");cancelResolverCall("recovery:");
        if(!joinPrefetch)clearPrefetch(true);
        resolver.purge();
        final int requestedQuality=quality;
        snapshot="{\"state\":\"loading\"}";
        handler.post(()->{
            if(closed||ticket!=generation)return;
            activeGeneration=ticket;activeRequest=j;resolveDeadline=PlaybackRecovery.resolveDeadline(SystemClock.elapsedRealtime());recovery.reset();stall.reset();recovering=false;slowNetwork=false;hasPlayed=false;resumedAfterLongPause=false;pausedAt=0;playbackSource="";requestedAt=SystemClock.elapsedRealtime();diagResolveMs=-1;diagFirstSoundMs=-1;diagRetries=0;diagPath="";diagError="";diagCacheHit=false;effectiveQuality=requestedQuality;try{release(incoming);incoming=null;finishFade();
            oldWasPlaying=current!=null&&current.playing();
            id=next;state="loading";wanted=true;lastDuration=0;lastPosition=seekAt=Math.max(0,j.optInt("seek"));volume=Math.max(0,Math.min(100,j.optInt("volume",75)));
            wantsMedia3=j.optBoolean("media3");fadeEnabled=j.optBoolean("fade");fadeSeconds=Math.max(1,Math.min(10,j.optInt("seconds",5)));
            normalize=j.optBoolean("normalize");meter=j.optBoolean("meter");environment=j.optInt("environment");
            if(!fadeEnabled||!oldWasPlaying){release(current);current=null;backend="";}
            publish();}catch(Exception|LinkageError e){terminalError();}
        });
        try{pending=resolver.submit(()->{
            resolverBegin("pending:"+ticket);
            try{
            long resolveStart=SystemClock.elapsedRealtime();
            String reply="",path="resolve";boolean cacheHit=false;
            String local=j.optString("localPath");
            if(!local.isEmpty()){
                path="offline";
                try{java.io.File file=new java.io.File(local);
                    if(file.isAbsolute()&&file.isFile()&&file.getParentFile().getName().equals("music"))
                        reply=new JSONObject().put("urls",new JSONArray().put(file.getAbsolutePath())).toString();
                }catch(Exception ignored){}
            }else if(!closed&&!Thread.currentThread().isInterrupted()){
                StreamReliability.StreamUrlCache.Entry cached=
                    streamCache.get(next,requestedQuality,SystemClock.elapsedRealtime());
                if(cached==null&&joinedPrefetch!=null){
                    // Beta16: joined prefetch may land just after the
                    // first cache check; wait briefly and recheck
                    // instead of resolving the same track twice.
                    long waitStart=SystemClock.elapsedRealtime();
                    while(StreamReliability.joinPrefetchRecheck(
                            SystemClock.elapsedRealtime()-waitStart,
                            joinedPrefetch.isDone(),false)
                            &&!closed&&!Thread.currentThread().isInterrupted()){
                        try{Thread.sleep(50);}catch(InterruptedException e){
                            Thread.currentThread().interrupt();break;}
                        cached=streamCache.get(next,requestedQuality,
                            SystemClock.elapsedRealtime());
                        if(cached!=null)break;
                    }
                    if(cached==null)cached=streamCache.get(next,requestedQuality,
                        SystemClock.elapsedRealtime());
                }
                if(cached!=null){reply=cached.reply;cacheHit=true;
                    path="prefetch".equals(cached.origin)?"prefetch":"cache";}
                else{
                    reply=LocalEngine.resolve(next,requestedQuality);
                    streamCache.put(next,requestedQuality,reply,"resolve",SystemClock.elapsedRealtime());
                }
            }
            if(local.isEmpty()&&j.optBoolean("media3")&&context!=null&&!closed&&!Thread.currentThread().isInterrupted()){
                boolean empty=true;try{JSONArray builtIn=new JSONObject(reply).optJSONArray("urls");empty=builtIn==null||builtIn.length()==0;}catch(Exception ignored){}
                if(empty){
                    String candidate=CatalogExtensions.resolve(next,j.optJSONArray("extensions"));
                    if(!candidate.isEmpty()){path="extension";try{reply=new JSONObject().put("urls",new JSONArray().put(candidate)).toString();}catch(Exception ignored){}}
                }
            }
            if(closed||ticket!=generation||Thread.currentThread().isInterrupted())return;
            final String result=reply,resultPath=path;
            final boolean resultCacheHit=cacheHit;
            final long resolveMs=SystemClock.elapsedRealtime()-resolveStart;
            handler.post(()->{
                if(!acceptResolve(ticket))return;
                resolveDeadline=0;diagResolveMs=resolveMs;diagPath=resultPath;diagCacheHit=resultCacheHit;
                if(StreamReliability.slowResolve(resolveMs)&&!resultCacheHit)slowNetwork=true;
                try{JSONObject parsed=new JSONObject(result);candidates=parsed.optJSONArray("urls");diagError=candidates!=null&&candidates.length()>0?"":parsed.optString("error","");}catch(Exception e){candidates=null;}
                if(candidates!=null&&candidates.length()>0&&candidates.optString(0).startsWith("lyra-extension:"))recovery.usedExternal();
                candidateIndex=0;prepareDeadline=PlaybackRecovery.prepareDeadline(SystemClock.elapsedRealtime());attempt(ticket,wantsMedia3&&context!=null);
            });
            }finally{resolverEnd("pending:"+ticket);}
        });}catch(RejectedExecutionException e){handler.post(()->{if(!closed&&ticket==generation)terminalError();});}
    }
    // Confined to the audio looper; cancellation is scoped to the same
    // generation so a late timeout cannot cancel a newer start.
    private synchronized void cancelResolve(long ticket){
        if(ticket!=generation)return;
        if(pending!=null)pending.cancel(true);
        cancelResolverCall("pending:");cancelResolverCall("recovery:");
        resolver.purge();
    }
    private boolean acceptResolve(long ticket){
        if(closed||ticket!=generation||ticket!=activeGeneration||resolveDeadline==0)return false;
        if(!PlaybackRecovery.resolveAcceptable(resolveDeadline,SystemClock.elapsedRealtime())){terminalError();return false;}
        return true;
    }
    private void terminalError(){
        resolveDeadline=0;
        cancelResolve(activeGeneration);candidates=null;stall.reset();activeRequest=null;
        release(incoming);incoming=null;finishFade();release(current);current=null;backend="";recovering=false;state="error";publish();
    }
    private void recover(long ticket,boolean fromCurrent){
        if(closed||ticket!=generation||activeRequest==null)return;
        if(fromCurrent&&current!=null){
            try{lastPosition=current.position();lastDuration=Math.max(lastDuration,current.duration());}catch(Exception|LinkageError ignored){}
        }
        boolean online=activeRequest.optString("localPath").isEmpty();
        boolean externalAllowed=wantsMedia3&&context!=null&&activeRequest.optJSONArray("extensions")!=null&&activeRequest.optJSONArray("extensions").length()>0;
        long now=SystemClock.elapsedRealtime();
        if(!StreamReliability.canRetry(requestedAt,now,hasPlayed)){terminalError();return;}
        int route=recovery.next(online,externalAllowed,slowNetwork);
        if(route==0){terminalError();return;}
        // Route 2 re-resolves at temporarily dropped quality; the user's
        // quality setting itself is never rewritten.
        effectiveQuality=route==2?StreamReliability.droppedQuality(quality):quality;
        diagRetries++;totalRetries++;diagPath=route==3?"extension":"recovery";diagCacheHit=false;
        if(route!=3)streamCache.invalidate(id); // URLs that just failed are not reused
        recoveryStartedAt=now;
        seekAt=PlaybackRecovery.resume(fromCurrent?lastPosition:seekAt,lastDuration);
        lastPosition=seekAt;stall.reset();finishFade();release(current);current=null;release(incoming);incoming=null;
        resolveDeadline=PlaybackRecovery.resolveDeadline(now);recovering=true;state="loading";backend="";publish();
        final JSONObject request=activeRequest;final String track=id;
        handler.postDelayed(()->submitRecovery(ticket,route,track,request),route==3?1200:500);
    }
    private synchronized void submitRecovery(long ticket,int route,String track,JSONObject request){
        if(!acceptResolve(ticket))return;
        clearPrefetch(true); // current-track recovery outranks next-track prefetch
        final int routeQuality=effectiveQuality;
        try{pending=resolver.submit(()->{
            resolverBegin("recovery:"+ticket);
            try{
            long resolveStart=SystemClock.elapsedRealtime();
            String reply="";
            if(!closed&&ticket==generation&&!Thread.currentThread().isInterrupted()){
                if(route==1||route==2){
                    // Fresh re-resolve (cache was invalidated in recover());
                    // route 2 ranks candidates at dropped quality.
                    reply=LocalEngine.resolve(track,routeQuality);
                    streamCache.put(track,routeQuality,reply,"recovery",SystemClock.elapsedRealtime());
                }else{
                    String url=CatalogExtensions.resolve(track,request.optJSONArray("extensions"));
                    if(!url.isEmpty())try{reply=new JSONObject().put("urls",new JSONArray().put(url)).toString();}catch(Exception ignored){}
                }
            }
            if(closed||ticket!=generation||Thread.currentThread().isInterrupted())return;
            final String result=reply;
            final long resolveMs=SystemClock.elapsedRealtime()-resolveStart;
            handler.post(()->{
                if(!acceptResolve(ticket))return;
                resolveDeadline=0;diagResolveMs=resolveMs;
                if(StreamReliability.slowResolve(resolveMs))slowNetwork=true;
                try{JSONObject parsed=new JSONObject(result);candidates=parsed.optJSONArray("urls");diagError=candidates!=null&&candidates.length()>0?"":parsed.optString("error","");}catch(Exception e){candidates=null;}
                candidateIndex=0;prepareDeadline=PlaybackRecovery.prepareDeadline(SystemClock.elapsedRealtime());attempt(ticket,wantsMedia3&&context!=null);
            });
            }finally{resolverEnd("recovery:"+ticket);}
        });}catch(RejectedExecutionException e){if(!closed&&ticket==generation)terminalError();}
    }
    private void attempt(long ticket,boolean media3){
        if(closed||ticket!=generation)return;
        release(incoming);incoming=null;
        if(candidates==null||candidateIndex>=candidates.length()||SystemClock.elapsedRealtime()>=prepareDeadline){recover(ticket,false);return;}
        final String url=candidates.optString(candidateIndex);
        final boolean external=url.startsWith("lyra-extension:");
        if(url.startsWith("https://")&&!StreamCandidatePolicy.fresh(url,System.currentTimeMillis())){candidateIndex++;attempt(ticket,wantsMedia3&&context!=null);return;}
        if(external&&!media3){candidateIndex++;attempt(ticket,wantsMedia3&&context!=null);return;}
        try{
            Backend p=media3?new Media3Backend(context):new Platform();
            incoming=p;p.volume(0);p.effects(environment,normalize,meter);p.equalizer(bands);p.analysisRate(analysisHz);
            final Runnable fail=()->{
                if(closed||ticket!=generation||incoming!=p)return;
                release(incoming);incoming=null;
                if(media3&&!external)attempt(ticket,false);else{candidateIndex++;attempt(ticket,wantsMedia3&&context!=null);}
            };
            final Runnable prepareTimeout=()->{
                if(closed||ticket!=generation||incoming!=p)return;
                slowNetwork=true; // next recovery drops quality immediately
                fail.run();
            };
            p.prepare(url,seekAt,new Listener(){
                public void ready(){
                    if(closed||ticket!=generation||incoming!=p)return;
                    try{
                        Backend old=current;current=p;incoming=null;backend=p.name();playbackSource=external?"Extension":activeRequest.optString("localPath").isEmpty()?"Embedded":"Offline";recovering=false;stall.reset();state="ready";if(seekAt>0)p.seek(seekAt);
                        if(!hasPlayed){hasPlayed=true;diagFirstSoundMs=SystemClock.elapsedRealtime()-requestedAt;
                            if(StreamReliability.slowFirstSound(diagFirstSoundMs))slowNetwork=true;}
                        pausedAt=0;
                        if(wanted){
                            int remaining=old==null?0:old.duration()-old.position();
                            long duration=Math.min(fadeSeconds*1000L,Math.max(0,remaining-60));
                            if(fadeEnabled&&old!=null&&old.playing()&&duration>150){outgoing=old;outgoing.analysisRate(0);fadeStart=fadeTick=SystemClock.uptimeMillis();fadePlayed=0;fadeDuration=duration;p.volume(0);}
                            else{release(old);p.volume(volume/100f);}
                            p.play();
                        }else{release(old);p.volume(volume/100f);state="paused";}
                        Log.i("LeviMusicEmbedded","Audio ready ("+backend+") in "+(SystemClock.elapsedRealtime()-requestedAt)+" ms");publish();
                    }catch(Exception|LinkageError e){release(current);current=null;state="error";publish();}
                }
                public void error(){
                    if(incoming==p){fail.run();return;}
                    if(current==p&&ticket==generation)recover(ticket,true);
                }
                public void ended(){if(current==p&&ticket==generation){finishFade();state="ended";publish();}}
            });
            handler.postDelayed(prepareTimeout,StreamReliability.prepareTimeoutMs(candidateIndex,prepareDeadline-SystemClock.elapsedRealtime()));
        }catch(Exception|LinkageError e){release(incoming);incoming=null;if(media3&&!external)attempt(ticket,false);else{candidateIndex++;attempt(ticket,wantsMedia3&&context!=null);}}
    }
    // Prefetch resolves the next track into the stream cache. Optional
    // title/artist/duration/language in the same command also warm the
    // existing lyrics cache; cover art is exposed via snapshot
    // prefetchId/prefetchArt for the native side to preload (embedded
    // has no image cache of its own).
    synchronized void prefetch(JSONObject j){
        final String next=j.optString("id");
        final long now=SystemClock.elapsedRealtime();
        if(closed||next.isEmpty())return;
        boolean sameInflight=next.equals(prefetchId)&&prefetchTask!=null&&!prefetchTask.isDone();
        StreamReliability.Prefetch decision=StreamReliability.prefetchDecision(
            sameInflight,streamCache.fresh(next,quality,now),
            next.equals(prefetchId)?prefetchAttemptAt:0,now);
        if(decision==StreamReliability.Prefetch.THROTTLED)return;
        warmLyrics(j,next,now);
        if(decision!=StreamReliability.Prefetch.START)return;
        if(snapshot.contains("\"state\":\"loading\""))return; // never compete with current resolve; do not claim prefetchId without a matching task
        clearPrefetch(true);prefetchId=next;prefetchAttemptAt=now;
        final int requestedQuality=quality;
        try{prefetchTask=resolver.submit(()->{
            resolverBegin("prefetch:"+next);
            try{
                if(closed||Thread.currentThread().isInterrupted())return;
                if(streamCache.fresh(next,requestedQuality,SystemClock.elapsedRealtime()))return;
                String result=LocalEngine.resolve(next,requestedQuality);
                // Cache even if superseded meanwhile: bounded and keyed by
                // quality, it still serves a back-skip within the TTL.
                streamCache.put(next,requestedQuality,result,"prefetch",SystemClock.elapsedRealtime());
            }finally{resolverEnd("prefetch:"+next);}
        });}catch(RejectedExecutionException e){prefetchTask=null;}
    }
    private long lyricsPrefetchAt;
    private synchronized void warmLyrics(JSONObject j,String next,long now){
        String title=j.optString("title");
        if(title.isEmpty()||title.length()>500)return;
        if(next.equals(lyricsPrefetchId)&&((lyricsPrefetchTask!=null&&!lyricsPrefetchTask.isDone())
                ||now-lyricsPrefetchAt<300000))return;
        if(lyricsPrefetchTask!=null)lyricsPrefetchTask.cancel(true);
        lyricsWorker.purge();
        lyricsPrefetchId=next;lyricsPrefetchAt=now;
        final String request;
        try{request=new JSONObject().put("id",next).put("title",title)
            .put("artist",j.optString("artist")).put("duration",Math.max(0,j.optInt("duration")))
            .put("language",j.optString("language","auto")).toString();}
        catch(Exception e){return;}
        try{lyricsPrefetchTask=lyricsWorker.submit(()->{
            if(!closed&&!Thread.currentThread().isInterrupted())LocalEngine.lyrics(request);
        });}catch(RejectedExecutionException e){lyricsPrefetchTask=null;}
    }
    private long relatedGeneration;
    synchronized void requestRelated(String video,boolean force){
        if(closed||video==null||!video.matches("[A-Za-z0-9_-]{11}"))return;
        if(!force&&video.equals(relatedId)&&relatedTask!=null&&!relatedTask.isDone())return;
        relatedId=video;relatedResult="";long ticket=++relatedGeneration;
        if(relatedTask!=null)relatedTask.cancel(true);
        recommendations.purge();
        try{relatedTask=recommendations.submit(()->{
            if(closed||Thread.currentThread().isInterrupted())return;
            String result=LocalEngine.related(video);
            synchronized(this){
                if(!closed&&!Thread.currentThread().isInterrupted()&&ticket==relatedGeneration)relatedResult=result.isEmpty()?"{}":result;
            }
        });}catch(RejectedExecutionException e){relatedResult="{}";}
    }
    String related(String video){return video.equals(relatedId)?relatedResult:"";}
    void command(JSONObject j){
        String c=j.optString("cmd");
        if(c.equals("start")){start(j);return;}
        if(c.equals("prefetch")){prefetch(j);return;}
        if(c.equals("invalidate")){streamCache.invalidate(j.optString("id"));return;}
        if(c.equals("related")){requestRelated(j.optString("id"),j.optBoolean("force"));return;}
        if(c.equals("stop")){stop();return;}
        if(c.equals("tuning")){int q=Math.max(0,Math.min(3,j.optInt("quality")));synchronized(this){if(q!=quality){quality=q;LocalEngine.quality(q);clearPrefetch(true);}}}

        handler.post(()->{if(closed)return;try{
            switch(c){
                case "toggle":stall.reset();wanted=!wanted;
                    if(!wanted){finishFade();pausedAt=SystemClock.elapsedRealtime();if(current!=null){current.pause();current.discontinuity();}if(!state.equals("loading"))state="paused";}
                    else{if(StreamReliability.longPause(pausedAt,SystemClock.elapsedRealtime()))resumedAfterLongPause=true;
                        pausedAt=0;
                        if(current!=null&&!state.equals("loading")){current.play();state="ready";}}break;
                case "seek":stall.reset();seekAt=Math.max(0,j.optInt("value"));finishFade();if(current!=null&&!state.equals("loading")){current.discontinuity();current.seek(seekAt);}break;
                case "volume":volume=Math.max(0,Math.min(100,j.optInt("value")));if(current!=null&&outgoing==null)current.volume(volume/100f);break;
                case "tuning":bands=AudioTuning.sanitize(j.optString("bands"));if(current!=null)current.equalizer(bands);if(incoming!=null)incoming.equalizer(bands);if(outgoing!=null)outgoing.equalizer(bands);break;
                case "analysisRate":analysisHz=j.optInt("hz",30)<=0?0:Math.max(15,Math.min(60,j.optInt("hz",30)));if(current!=null)current.analysisRate(analysisHz);if(incoming!=null)incoming.analysisRate(analysisHz);if(outgoing!=null)outgoing.analysisRate(0);break;
                case "effects":environment=j.optInt("env");normalize=j.optBoolean("normalize");meter=j.optBoolean("meter");
                    if(current!=null)current.effects(environment,normalize,meter);if(incoming!=null)incoming.effects(environment,normalize,meter);if(outgoing!=null)outgoing.effects(environment,normalize,false);break;
            }
            publish();
        }catch(Exception|LinkageError ignored){}});
    }
    synchronized void stop(){
        final long ticket=++generation;clearOfflinePreview();if(pending!=null)pending.cancel(true);
        cancelResolverCall("pending:");cancelResolverCall("recovery:");clearPrefetch(true);
        resolver.purge();snapshot="{\"state\":\"idle\"}";
        handler.post(()->{if(ticket!=generation)return;activeGeneration=ticket;resolveDeadline=0;release(incoming);incoming=null;finishFade();release(current);current=null;id=backend=playbackSource="";recovering=false;activeRequest=null;state="idle";publish();});
    }
    void close(){
        synchronized(this){
            if(closed)return;closed=true;++generation;clearOfflinePreview();streamCache.clear();offlinePreviewWorker.shutdownNow();resolver.shutdownNow();recommendations.shutdownNow();lyricsWorker.shutdownNow();
            handler.removeCallbacksAndMessages(null);handler.post(()->{release(incoming);release(outgoing);release(current);incoming=outgoing=current=null;thread.quitSafely();});
        }
        // Do not hold the resolver monitor while waiting for the audio looper.
        if(Thread.currentThread()!=thread)try{thread.join(2000);}catch(InterruptedException e){Thread.currentThread().interrupt();}
    }
}
