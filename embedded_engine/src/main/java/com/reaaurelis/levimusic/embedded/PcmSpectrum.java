package com.reaaurelis.levimusic.embedded;

// Fixed-size real PCM FFT. No Android dependencies; identical implementation in both engines.
public final class PcmSpectrum {
    private static final int N=2048;
    private final float[] samples=new float[N],re=new float[N],im=new float[N],window=new float[N];
    private final float[] cos=new float[N/2],sin=new float[N/2];
    private final int[] reverse=new int[N];
    private int fill,rate=48000;
    private long frames,lastOnset,beatCount,previousBeat;
    private float average=.02f,prevBass,tempo,confidence;
    private volatile Frame snapshot=Frame.EMPTY;
    public static final class Frame {
        public static final Frame EMPTY=new Frame(0,0,0,0,0,0,0,0);
        public final float bass,mid,treble,energy,onset,bpm,confidence;
        public final long beatCount,stamp;
        private Frame(float b,float m,float t,float e,float o,float bpm,float confidence,long count){
            this.bass=b;this.mid=m;this.treble=t;this.energy=e;this.onset=o;this.bpm=bpm;this.confidence=confidence;this.beatCount=count;this.stamp=System.nanoTime();
        }
        public boolean fresh(){return this!=EMPTY&&System.nanoTime()-stamp<700_000_000L;}
    }
    public PcmSpectrum(){
        for(int i=0;i<N;i++){window[i]=(float)(.5-.5*Math.cos(2*Math.PI*i/(N-1)));reverse[i]=Integer.reverse(i)>>>21;}
        for(int i=0;i<N/2;i++){cos[i]=(float)Math.cos(-2*Math.PI*i/N);sin[i]=(float)Math.sin(-2*Math.PI*i/N);}
    }
    public void reset(int sampleRate){rate=Math.max(8000,sampleRate);fill=0;frames=lastOnset=previousBeat=0;average=.02f;prevBass=tempo=confidence=0;snapshot=Frame.EMPTY;}
    public Frame frame(){Frame f=snapshot;return f.fresh()?f:Frame.EMPTY;}
    public void sample(float v){samples[fill++]=v;if(fill==N){analyze();fill=0;}}
    private static float unit(float v){return Math.max(0,Math.min(1,v));}
    private void analyze(){
        double sum=0;for(int i=0;i<N;i++){float v=samples[i];sum+=v*v;re[reverse[i]]=v*window[i];im[reverse[i]]=0;}
        for(int len=2;len<=N;len*=2){int half=len/2,step=N/len;for(int start=0;start<N;start+=len){for(int j=0;j<half;j++){
            int a=start+j,b=a+half,k=j*step;float tr=re[b]*cos[k]-im[b]*sin[k],ti=re[b]*sin[k]+im[b]*cos[k];
            re[b]=re[a]-tr;im[b]=im[a]-ti;re[a]+=tr;im[a]+=ti;
        }}}
        double b=0,m=0,t=0;for(int i=1;i<N/2;i++){
            float hz=(float)i*rate/N;double power=(double)re[i]*re[i]+(double)im[i]*im[i];
            if(hz<35)continue;if(hz<250)b+=power;else if(hz<2500)m+=power;else if(hz<12000)t+=power;
        }
        // Hann-windowed energy normalized to PCM amplitude, independent of bin count.
        float bass=unit((float)Math.sqrt(b)*5f/N),mid=unit((float)Math.sqrt(m)*5f/N),treble=unit((float)Math.sqrt(t)*5f/N);
        float rms=(float)Math.sqrt(sum/N);
        float energy=unit(rms*2.8f);
        float hit=unit(Math.max(0f,bass-prevBass)*4f+Math.max(0f,(bass-average)/(average+.045f))*.24f);
        frames+=N;
        if(bass>.045f&&hit>.22f&&frames-lastOnset>rate*.22f){
            long interval=frames-previousBeat;
            if(previousBeat>0&&interval>=rate*.27f&&interval<=rate*1.2f){
                float estimate=60f*rate/interval;
                if(tempo==0){tempo=estimate;confidence=.18f;}
                else if(Math.abs(estimate-tempo)<tempo*.18f){tempo=tempo*.82f+estimate*.18f;confidence=unit(confidence+.12f);}
                else{confidence*=.72f;if(confidence<.15f)tempo=estimate;}
            }else if(previousBeat>0)confidence*=.65f;
            previousBeat=lastOnset=frames;++beatCount;
        }
        if(previousBeat>0&&frames-previousBeat>rate*2L)confidence*=.97f;
        average=.95f*average+.05f*bass;prevBass=bass;
        snapshot=new Frame(bass,mid,treble,energy,hit,confidence>=.55f?tempo:0f,confidence,beatCount);
    }
}
