package com.reaaurelis.levimusic.embedded;
import androidx.media3.common.C;
import androidx.media3.common.audio.AudioProcessor.AudioFormat;
import androidx.media3.common.audio.AudioProcessor.UnhandledAudioFormatException;
import androidx.media3.common.audio.BaseAudioProcessor;
import androidx.media3.common.util.UnstableApi;
import java.nio.ByteBuffer;
import java.util.Arrays;
import java.util.concurrent.atomic.AtomicInteger;

/** Single PCM pass: adaptive RMS gain, smoothed environmental mix and optional meter. */
@UnstableApi
final class EmbeddedAudioProcessor extends BaseAudioProcessor {
    private volatile int environment;
    private volatile boolean normalize,meter;
    private volatile float intensity;
    private final PcmSpectrum spectrum=new PcmSpectrum();
    private volatile boolean reactiveMeter;
    void setReactive(boolean value){reactiveMeter=value;}
    PcmSpectrum.Frame spectrum(){return spectrum.frame();}
    void analysisRate(int hz){spectrum.setAnalysisHz(hz);}
    private final AtomicInteger effectEpoch=new AtomicInteger();
    private int appliedEffectEpoch;
    void discontinuity(){spectrum.discontinuity();intensity=0f;effectEpoch.incrementAndGet();}
    private volatile String bands=AudioTuning.preset(0);
    private final AudioTuning tuning=new AudioTuning();
    private float waterCoefficient;
    void setEqualizer(String value){bands=AudioTuning.sanitize(value);}
    private float[] delay=new float[0],low=new float[0],roomLow=new float[0];
    private int channels=2,rate=48000,frame,ring,d1,d2,d3,d4,d5,ch;
    private float cave,water,gain=1f,energy,targetGain=1f;
    private double sum;
    private int count;
    void setEnvironment(String value){environment="underwater".equals(value)?2:"cave".equals(value)?1:0;}
    void setOptions(boolean normalization,boolean ambient){normalize=normalization;meter=ambient;if(!ambient)intensity=0f;}
    float intensity(){return intensity;}
    @Override protected AudioFormat onConfigure(AudioFormat input)throws UnhandledAudioFormatException{
        if(input.encoding!=C.ENCODING_PCM_16BIT||input.channelCount<1||input.channelCount>8)throw new UnhandledAudioFormatException(input);
        return input;
    }
    @Override protected void onFlush(){
        rate=Math.max(8000,inputAudioFormat.sampleRate);channels=Math.max(1,inputAudioFormat.channelCount);
        spectrum.reset(rate);tuning.reset(rate,channels);waterCoefficient=1f-(float)Math.exp(-2*Math.PI*850/rate);
        ring=Math.max(4096,(int)(rate*.58f));delay=new float[ring*channels];low=new float[channels];roomLow=new float[channels];
        d1=(int)(rate*.037f);d2=(int)(rate*.083f);d3=(int)(rate*.157f);d4=(int)(rate*.281f);d5=(int)(rate*.443f);
        frame=ch=count=0;cave=water=energy=intensity=0;sum=0;gain=targetGain=1;appliedEffectEpoch=effectEpoch.get();
    }
    @Override protected void onReset(){spectrum.reset(rate);delay=low=roomLow=new float[0];frame=ch=count=0;cave=water=energy=intensity=0;sum=0;gain=targetGain=1;}
    private float tap(int n,int c){int at=frame-n;if(at<0)at+=ring;return delay[at*channels+c];}
    private static float clamp(float v,float lo,float hi){return Math.max(lo,Math.min(hi,v));}
    @Override public void queueInput(ByteBuffer input){
        int bytes=input.remaining()&~1;ByteBuffer out=replaceOutputBuffer(bytes);
        if(ring==0||delay.length==0){while(input.remaining()>=2)out.putShort(input.getShort());out.flip();return;}
        // Clear stale reverberation and meter state on the PCM thread after a seek/pause.
        int epoch=effectEpoch.get();
        if(epoch!=appliedEffectEpoch){Arrays.fill(delay,0f);Arrays.fill(low,0f);Arrays.fill(roomLow,0f);sum=0;count=0;energy=0;targetGain=1f;appliedEffectEpoch=epoch;}
        tuning.configure(bands);boolean eq=tuning.active();
        int mode=environment;boolean norm=normalize,measure=norm||meter,analyze=meter||reactiveMeter;
        // Time constants are independent of sample rate and channel count.
        float smooth=1f/(rate*.50f),gainStep=1f/(rate*.65f),targetCave=mode==1?1:0,targetWater=mode==2?1:0;
        for(int i=0;i<bytes/2;i++){
            short raw=input.getShort();float dry=tuning.sample(raw/32768f,ch);
            if(analyze&&ch==0)spectrum.sample(raw/32768f);
            if(measure){sum+=dry*dry;if(++count>=rate*channels/10){
                float rms=(float)Math.sqrt(sum/count);energy=energy*.94f+rms*rms*.06f;
                if(norm)targetGain=energy>.00004f?clamp(.125f/(float)Math.sqrt(energy),.50f,1.6f):1f;
                if(meter)intensity=clamp(rms*2.8f,0,1);sum=0;count=0;
            }}
            if(ch==0){cave+=(targetCave-cave)*smooth;water+=(targetWater-water)*smooth;
                float wanted=norm?targetGain:1f;
                gain+=(wanted-gain)*(wanted<gain?gainStep*4:gainStep);}
            // Keep the low-pass history warm in open air for a smooth water entry.
            low[ch]+=(dry-low[ch])*waterCoefficient;
            float v=dry;
            if(cave>.001f||water>.001f||mode!=0){
                float early=tap(d1,ch),mid=tap(d2,ch),late=tap(d3,ch),tail=tap(d4,ch);
                int opposite=(ch^1)<channels?ch^1:ch;
                float reflection=early*.22f+mid*.34f+late*.29f+tail*.22f+tap(d2,opposite)*.17f+tap(d5,opposite)*.15f;
                roomLow[ch]+=(reflection-roomLow[ch])*.31f;
                float room=dry*.76f+(reflection*.56f+roomLow[ch]*.44f)*.83f;
                float submerged=low[ch]*.78f+(early*.13f+mid*.07f)*.36f;
                v=dry+(room-dry)*cave+(submerged-dry)*water;
                delay[frame*channels+ch]=clamp(dry*.70f+(mid*.18f+late*.22f+tail*.17f)*cave+tail*.2f*water,-.98f,.98f);
            }else{delay[frame*channels+ch]=dry;roomLow[ch]=0f;}
            if(eq||norm||Math.abs(gain-1f)>.001f||cave>.001f||water>.001f){v*=gain;float abs=Math.abs(v);if(abs>.9f)v=Math.copySign(.9f+.099f*((abs-.9f)/(.099f+abs-.9f)),v);}
            out.putShort((short)Math.round(clamp(v,-.999f,.999f)*32767f));
            if(++ch==channels){ch=0;if(++frame==ring)frame=0;}
        }
        out.flip();
    }
}
