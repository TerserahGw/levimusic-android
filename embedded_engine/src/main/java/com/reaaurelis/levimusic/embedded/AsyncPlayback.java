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
    private Future<?> pending,prefetchTask,relatedTask;
    private volatile String prefetchId="",prefetched="",relatedId="",relatedResult="";
    private volatile long prefetchAt;
    private long prefetchAttemptAt;
    private long prefetchGeneration; // guarded by this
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
    private boolean recovering;
    private int lastPosition,lastDuration;
    private volatile int quality;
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
                .put("dsp",p!=null&&"Media3".equals(p.name())).toString();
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
            if(activeGeneration==generation&&PlaybackRecovery.resolveExpired(resolveDeadline,SystemClock.elapsedRealtime()))terminalError();
            if(current!=null&&state.equals("ready")&&activeGeneration==generation&&
                stall.stalled(SystemClock.elapsedRealtime(),current.buffering(),wanted,current.position())){
                stall.reset();recover(activeGeneration,true);
            }else if(current==null||!state.equals("ready"))stall.reset();
            publish();
        }catch(Exception|LinkageError e){finishFade();}
        handler.postDelayed(this,outgoing==null?100:25);
    }};
    private static void release(Backend p){if(p!=null)try{p.close();}catch(Exception|LinkageError ignored){}}
    private void finishFade(){release(outgoing);outgoing=null;if(current!=null)try{current.volume(volume/100f);}catch(Exception|LinkageError ignored){}}
    private synchronized void clearPrefetch(){
        ++prefetchGeneration;
        if(prefetchTask!=null)prefetchTask.cancel(true);
        prefetchTask=null;prefetchId="";prefetched="";prefetchAt=0;prefetchAttemptAt=0;
        resolver.purge();
    }
    synchronized void start(JSONObject j){
        if(closed)return;
        final String next=j.optString("id");final long ticket=++generation;
        clearOfflinePreview();
        final String previewPath=j.optString("localPath");
        if(!previewPath.isEmpty()&&j.optBoolean("meter"))requestOfflinePreview(previewPath,Math.max(0,j.optInt("seek")),ticket);
        if(pending!=null)pending.cancel(true);
        final String cachedReply=next.equals(prefetchId)&&PlaybackRecovery.prefetchFresh(prefetchAt,SystemClock.elapsedRealtime())&&PlaybackRecovery.hasCandidates(prefetched)?prefetched:"";
        clearPrefetch();
        resolver.purge();
        snapshot="{\"state\":\"loading\"}";
        handler.post(()->{
            if(closed||ticket!=generation)return;
            activeGeneration=ticket;activeRequest=j;resolveDeadline=PlaybackRecovery.resolveDeadline(SystemClock.elapsedRealtime());recovery.reset();stall.reset();recovering=false;playbackSource="";requestedAt=SystemClock.elapsedRealtime();try{release(incoming);incoming=null;finishFade();
            oldWasPlaying=current!=null&&current.playing();
            id=next;state="loading";wanted=true;lastDuration=0;lastPosition=seekAt=Math.max(0,j.optInt("seek"));volume=Math.max(0,Math.min(100,j.optInt("volume",75)));
            wantsMedia3=j.optBoolean("media3");fadeEnabled=j.optBoolean("fade");fadeSeconds=Math.max(1,Math.min(10,j.optInt("seconds",5)));
            normalize=j.optBoolean("normalize");meter=j.optBoolean("meter");environment=j.optInt("environment");
            if(!fadeEnabled||!oldWasPlaying){release(current);current=null;backend="";}
            publish();}catch(Exception|LinkageError e){terminalError();}
        });
        try{pending=resolver.submit(()->{
            String reply="";
            String local=j.optString("localPath");
            if(!local.isEmpty()){
                try{java.io.File file=new java.io.File(local);
                    if(file.isAbsolute()&&file.isFile()&&file.getParentFile().getName().equals("music"))
                        reply=new JSONObject().put("urls",new JSONArray().put(file.getAbsolutePath())).toString();
                }catch(Exception ignored){}
            }
            if(local.isEmpty())reply=cachedReply;
            if(local.isEmpty()&&!PlaybackRecovery.hasCandidates(reply)&&!closed&&!Thread.currentThread().isInterrupted())reply=LocalEngine.resolve(next);
            if(local.isEmpty()&&j.optBoolean("media3")&&context!=null&&!closed&&!Thread.currentThread().isInterrupted()){
                boolean empty=true;try{JSONArray builtIn=new JSONObject(reply).optJSONArray("urls");empty=builtIn==null||builtIn.length()==0;}catch(Exception ignored){}
                if(empty){
                    String candidate=CatalogExtensions.resolve(next,j.optJSONArray("extensions"));
                    if(!candidate.isEmpty())try{reply=new JSONObject().put("urls",new JSONArray().put(candidate)).toString();}catch(Exception ignored){}
                }
            }
            if(closed||ticket!=generation||Thread.currentThread().isInterrupted())return;
            final String result=reply;
            handler.post(()->{
                if(!acceptResolve(ticket))return;
                resolveDeadline=0;
                try{candidates=new JSONObject(result).optJSONArray("urls");}catch(Exception e){candidates=null;}
                if(candidates!=null&&candidates.length()>0&&candidates.optString(0).startsWith("lyra-extension:"))recovery.usedExternal();
                candidateIndex=0;prepareDeadline=SystemClock.elapsedRealtime()+30000;attempt(ticket,wantsMedia3&&context!=null);
            });
        });}catch(RejectedExecutionException e){handler.post(()->{if(!closed&&ticket==generation)terminalError();});}
    }
    // Confined to the audio looper; cancellation is scoped to the same
    // generation so a late timeout cannot cancel a newer start.
    private synchronized void cancelResolve(long ticket){
        if(ticket!=generation)return;
        if(pending!=null)pending.cancel(true);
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
        int route=recovery.next(online,externalAllowed);
        if(route==0){terminalError();return;}
        seekAt=PlaybackRecovery.resume(fromCurrent?lastPosition:seekAt,lastDuration);
        lastPosition=seekAt;stall.reset();finishFade();release(current);current=null;release(incoming);incoming=null;
        resolveDeadline=PlaybackRecovery.resolveDeadline(SystemClock.elapsedRealtime());recovering=true;state="loading";backend="";publish();
        final JSONObject request=activeRequest;final String track=id;
        handler.postDelayed(()->submitRecovery(ticket,route,track,request),route==1?500:1200);
    }
    private synchronized void submitRecovery(long ticket,int route,String track,JSONObject request){
        if(!acceptResolve(ticket))return;
        clearPrefetch();
        try{pending=resolver.submit(()->{
            String reply="";
            if(!closed&&ticket==generation&&!Thread.currentThread().isInterrupted()){
                if(route==1)reply=LocalEngine.resolve(track);
                else{
                    String url=CatalogExtensions.resolve(track,request.optJSONArray("extensions"));
                    if(!url.isEmpty())try{reply=new JSONObject().put("urls",new JSONArray().put(url)).toString();}catch(Exception ignored){}
                }
            }
            if(closed||ticket!=generation||Thread.currentThread().isInterrupted())return;
            final String result=reply;
            handler.post(()->{
                if(!acceptResolve(ticket))return;
                resolveDeadline=0;
                try{candidates=new JSONObject(result).optJSONArray("urls");}catch(Exception e){candidates=null;}
                candidateIndex=0;prepareDeadline=SystemClock.elapsedRealtime()+30000;attempt(ticket,wantsMedia3&&context!=null);
            });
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
            p.prepare(url,seekAt,new Listener(){
                public void ready(){
                    if(closed||ticket!=generation||incoming!=p)return;
                    try{
                        Backend old=current;current=p;incoming=null;backend=p.name();playbackSource=external?"Extension":activeRequest.optString("localPath").isEmpty()?"Embedded":"Offline";recovering=false;stall.reset();state="ready";if(seekAt>0)p.seek(seekAt);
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
            handler.postDelayed(fail,Math.max(1,Math.min(12000,prepareDeadline-SystemClock.elapsedRealtime())));
        }catch(Exception|LinkageError e){release(incoming);incoming=null;if(media3&&!external)attempt(ticket,false);else{candidateIndex++;attempt(ticket,wantsMedia3&&context!=null);}}
    }
    synchronized void prefetch(String next){
        final long now=SystemClock.elapsedRealtime();
        if(next!=null&&next.equals(prefetchId)&&prefetchAttemptAt>0&&now>=prefetchAttemptAt&&now-prefetchAttemptAt<5000)return;
        if(closed||next==null||next.isEmpty()||snapshot.contains("\"state\":\"loading\"")||(next.equals(prefetchId)&&(prefetchTask!=null&&!prefetchTask.isDone()||(PlaybackRecovery.prefetchFresh(prefetchAt,SystemClock.elapsedRealtime())&&PlaybackRecovery.hasCandidates(prefetched)))))return;
        clearPrefetch();
        prefetchId=next;prefetchAttemptAt=now;
        final long prefetchTicket=prefetchGeneration;
        final int requestedQuality=quality;
        try{prefetchTask=resolver.submit(()->{
            if(closed||Thread.currentThread().isInterrupted())return;
            String result=LocalEngine.resolve(next);
            synchronized(this){if(!closed&&!Thread.currentThread().isInterrupted()&&prefetchTicket==prefetchGeneration&&next.equals(prefetchId)&&quality==requestedQuality&&PlaybackRecovery.hasCandidates(result)){prefetched=result;prefetchAt=SystemClock.elapsedRealtime();}}
        });}catch(RejectedExecutionException e){prefetched="";prefetchAt=0;}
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
        if(c.equals("prefetch")){prefetch(j.optString("id"));return;}
        if(c.equals("related")){requestRelated(j.optString("id"),j.optBoolean("force"));return;}
        if(c.equals("stop")){stop();return;}
        if(c.equals("tuning")){int q=Math.max(0,Math.min(3,j.optInt("quality")));synchronized(this){if(q!=quality){quality=q;LocalEngine.quality(q);clearPrefetch();}}}

        handler.post(()->{if(closed)return;try{
            switch(c){
                case "toggle":stall.reset();wanted=!wanted;if(!wanted){finishFade();if(current!=null){current.pause();current.discontinuity();}if(!state.equals("loading"))state="paused";}
                    else if(current!=null&&!state.equals("loading")){current.play();state="ready";}break;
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
        final long ticket=++generation;clearOfflinePreview();if(pending!=null)pending.cancel(true);clearPrefetch();
        resolver.purge();snapshot="{\"state\":\"idle\"}";
        handler.post(()->{if(ticket!=generation)return;activeGeneration=ticket;resolveDeadline=0;release(incoming);incoming=null;finishFade();release(current);current=null;id=backend=playbackSource="";recovering=false;activeRequest=null;state="idle";publish();});
    }
    void close(){
        synchronized(this){
            if(closed)return;closed=true;++generation;clearOfflinePreview();offlinePreviewWorker.shutdownNow();resolver.shutdownNow();recommendations.shutdownNow();
            handler.removeCallbacksAndMessages(null);handler.post(()->{release(incoming);release(outgoing);release(current);incoming=outgoing=current=null;thread.quitSafely();});
        }
        // Do not hold the resolver monitor while waiting for the audio looper.
        if(Thread.currentThread()!=thread)try{thread.join(2000);}catch(InterruptedException e){Thread.currentThread().interrupt();}
    }
}
