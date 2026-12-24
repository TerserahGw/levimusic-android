package com.reaaurelis.levimusic.embedded;

import android.content.Context;
import android.os.Looper;
import androidx.media3.common.AudioAttributes;
import androidx.media3.common.C;
import androidx.media3.common.MediaItem;
import androidx.media3.common.PlaybackException;
import androidx.media3.common.Player;
import androidx.media3.common.audio.AudioProcessor;
import androidx.media3.common.util.UnstableApi;
import androidx.media3.exoplayer.ExoPlayer;
import androidx.media3.datasource.okhttp.OkHttpDataSource;
import androidx.media3.exoplayer.source.ProgressiveMediaSource;
import okhttp3.HttpUrl;
import androidx.media3.exoplayer.DefaultLoadControl;
import androidx.media3.exoplayer.DefaultRenderersFactory;
import androidx.media3.exoplayer.audio.AudioSink;
import androidx.media3.exoplayer.audio.DefaultAudioSink;

@UnstableApi
final class Media3Backend implements AsyncPlayback.Backend {
    private final EmbeddedAudioProcessor dsp=new EmbeddedAudioProcessor();
    private final ExoPlayer p;
    private boolean notified;
    Media3Backend(Context context){
        DefaultRenderersFactory factory=new DefaultRenderersFactory(context){
            @Override protected AudioSink buildAudioSink(Context c,boolean f,boolean speed){
                return new DefaultAudioSink.Builder(c).setEnableFloatOutput(false).setEnableAudioTrackPlaybackParams(speed)
                    .setAudioProcessors(new AudioProcessor[]{dsp}).build();
            }
        };
        p=new ExoPlayer.Builder(context,factory).setLooper(Looper.myLooper())
            // Small initial buffer for fast first sound (250ms to start,
            // 600ms to resume after rebuffer), deeper max buffer once
            // playing, and a retained back buffer so seek-back/resume
            // reuses already-buffered audio instead of refetching.
            .setLoadControl(new DefaultLoadControl.Builder()
                .setBufferDurationsMs(1500,15000,250,600)
                .setBackBuffer(8000,true)
                .setPrioritizeTimeOverSizeThresholds(true).build()).build();
        p.setAudioAttributes(new AudioAttributes.Builder().setUsage(C.USAGE_MEDIA).setContentType(C.AUDIO_CONTENT_TYPE_MUSIC).build(),false);
    }
    public void prepare(String url,int seek,AsyncPlayback.Listener listener){
        p.addListener(new Player.Listener(){
            @Override public void onPlaybackStateChanged(int state){
                if(state==Player.STATE_READY&&!notified){notified=true;listener.ready();}
                else if(state==Player.STATE_ENDED)listener.ended();
            }
            @Override public void onPlayerError(PlaybackException error){listener.error();}
        });
        if(url.startsWith("lyra-extension:")){
            HttpUrl audio=HttpUrl.parse(url.substring("lyra-extension:".length()));
            if(audio==null||!CatalogExtensionClient.sameOrigin(audio,audio)){listener.error();return;}
            OkHttpDataSource.Factory factory=new OkHttpDataSource.Factory(CatalogExtensionClient.audioClient(audio));
            p.setMediaSource(new ProgressiveMediaSource.Factory(factory).createMediaSource(MediaItem.fromUri(audio.toString())));
        }else p.setMediaItem(MediaItem.fromUri(url));
        if(seek>0)p.seekTo(seek);p.prepare();
    }
    public void play(){p.play();}
    public void pause(){p.pause();}
    public void seek(int ms){p.seekTo(Math.max(0,ms));}
    public void volume(float v){p.setVolume(v);}
    public void close(){p.release();}
    public boolean playing(){return p.isPlaying();}
    public boolean buffering(){return p.getPlaybackState()==Player.STATE_BUFFERING;}
    public int position(){return (int)Math.max(0,Math.min(Integer.MAX_VALUE,p.getCurrentPosition()));}
    public int duration(){return (int)Math.max(0,Math.min(Integer.MAX_VALUE,p.getDuration()));}
    public String name(){return "Media3";}
    public void effects(int env,boolean norm,boolean meter){dsp.setEnvironment(env==1?"cave":env==2?"underwater":"open");dsp.setOptions(norm,meter);}
    public void equalizer(String bands){dsp.setEqualizer(bands);}
    public float intensity(){return dsp.intensity();}
    public PcmSpectrum.Frame spectrum(){return dsp.spectrum();}
    public void analysisRate(int hz){dsp.analysisRate(hz);}
    public void discontinuity(){dsp.discontinuity();}
}
