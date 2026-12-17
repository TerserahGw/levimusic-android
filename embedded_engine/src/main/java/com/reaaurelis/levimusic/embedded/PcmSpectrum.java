package com.reaaurelis.levimusic.embedded;

import java.util.concurrent.atomic.AtomicInteger;

// Fixed-size real PCM FFT. No Android dependencies; identical implementation in both engines.
public final class PcmSpectrum {
    private static final int N=2048;
    public static final int BANDS=12, TRACE=24;
    private final double[] powers=new double[BANDS];
    private final float[] previousBands=new float[BANDS];
    private final float[] edges=new float[BANDS];
    private final float[] samples=new float[N],re=new float[N],im=new float[N],window=new float[N];
    private final float[] cos=new float[N/2],sin=new float[N/2];
    private final int[] reverse=new int[N];
    private int fill,rate=48000,write,since;
    private volatile int analysisHz=30;
    private int hopRate=0,hopHz=-1,hop=1600;
    private long analyzed;
    private final AtomicInteger resetGeneration=new AtomicInteger();
    private int appliedGeneration;
    private volatile int publishedGeneration;
    public void setAnalysisHz(int hz){int next=hz<=0?0:Math.max(15,Math.min(60,hz));if(next!=analysisHz){if(next==0||analysisHz==0)discontinuity();analysisHz=next;}}
    public long analyzedWindows(){return analyzed;}
    private long frames,lastOnset,beatCount,previousBeat;
    private float average=.02f,prevBass,prevMid,prevTreble,fluxAverage=.03f,tempo,confidence;
    private volatile Frame snapshot=Frame.EMPTY;
    public static final class Frame {
        public static final Frame EMPTY=new Frame(0,0,0,0,0,0,0,0,-1,new float[BANDS],new float[TRACE]);
        public final float bass,mid,treble,energy,onset,bpm,confidence;
        public final long beatCount,stamp;
        public final int beatAgeMs;
        public long ageMs(){return Math.max(0L,(System.nanoTime()-stamp)/1_000_000L);}
        private final float[] bands,trace;
        public String bandsCsv(){return csv(bands);}
        public String traceCsv(){return csv(trace);}
        public float band(int i){return bands[i];}
        public float trace(int i){return trace[i];}
        private static String csv(float[] values){StringBuilder b=new StringBuilder(values.length*6);for(float v:values){if(b.length()>0)b.append(',');b.append(Math.round(v*1000));}return b.toString();}
        private Frame(float b,float m,float t,float e,float o,float bpm,float confidence,long count,int beatAgeMs,float[] bands,float[] trace){
            this.bands=bands;this.trace=trace;
            this.bass=b;this.mid=m;this.treble=t;this.energy=e;this.onset=o;this.bpm=bpm;this.confidence=confidence;this.beatCount=count;this.beatAgeMs=beatAgeMs;this.stamp=System.nanoTime();
        }
        public boolean fresh(){return this!=EMPTY&&System.nanoTime()-stamp<350_000_000L;}
    }
    public PcmSpectrum(){
        for(int i=0;i<BANDS;i++)edges[i]=(float)(35*Math.pow(12000.0/35,(i+1.0)/BANDS));
        for(int i=0;i<N;i++){window[i]=(float)(.5-.5*Math.cos(2*Math.PI*i/(N-1)));reverse[i]=Integer.reverse(i)>>>21;}
        for(int i=0;i<N/2;i++){cos[i]=(float)Math.cos(-2*Math.PI*i/N);sin[i]=(float)Math.sin(-2*Math.PI*i/N);}
    }
    private void clearState(){fill=write=since=0;analyzed=0;frames=lastOnset=previousBeat=0;average=.02f;fluxAverage=.03f;prevBass=prevMid=prevTreble=tempo=confidence=0;java.util.Arrays.fill(previousBands,0);snapshot=Frame.EMPTY;}
    public void reset(int sampleRate){rate=Math.max(8000,sampleRate);int generation=resetGeneration.incrementAndGet();clearState();appliedGeneration=publishedGeneration=generation;}
    /** Immediately invalidates published audio and resets the FFT on its audio thread. */
    public void discontinuity(){resetGeneration.incrementAndGet();snapshot=Frame.EMPTY;}
    public Frame frame(){Frame f=snapshot;return analysisHz!=0&&publishedGeneration==resetGeneration.get()&&f.fresh()?f:Frame.EMPTY;}
    public void sample(float v){
        final int hz=analysisHz;if(hz==0)return;
        int generation=resetGeneration.get();
        if(appliedGeneration!=generation){clearState();appliedGeneration=generation;}
        samples[write]=Float.isFinite(v)?Math.max(-1f,Math.min(1f,v)):0f;
        write=(write+1)&(N-1);if(fill<N)fill++;since++;
        if(hopRate!=rate||hopHz!=hz){hopRate=rate;hopHz=hz;hop=Math.max(1,rate/hz);}
        if(fill==N&&since>=hop){int elapsed=since;since=0;analyze(elapsed,generation);analyzed++;}
    }
    private static float unit(float v){return Math.max(0,Math.min(1,v));}
    private static final float[] SILENT_BANDS=new float[BANDS],SILENT_TRACE=new float[TRACE];
    private void publish(Frame frame,int generation){if(resetGeneration.get()==generation){publishedGeneration=generation;snapshot=frame;}}
    private int beatAgeMs(){return previousBeat<=0?-1:(int)Math.min(10000L,(frames-previousBeat)*1000L/rate);}
    private void analyze(int elapsed,int generation){
        final float decay=(float)Math.pow(.95,elapsed/(double)N),confidenceDecay=(float)Math.pow(.97,elapsed/(double)N);
        double sum=0;for(float v:samples)sum+=(double)v*v;
        // Near-silence does not need a transform or new band/trace arrays.
        if(sum/N<.00000025){frames+=elapsed;prevBass=prevMid=prevTreble=0;java.util.Arrays.fill(previousBands,0);average*=decay;fluxAverage*=decay;
            // Silence between beats is normal; preserve tempo until the actual
            // no-onset timeout, then decay exactly as in the full FFT path.
            if(previousBeat>0&&frames-previousBeat>rate*2L)confidence*=confidenceDecay;
            publish(new Frame(0,0,0,0,0,confidence>=.55f?tempo:0f,confidence,beatCount,beatAgeMs(),SILENT_BANDS,SILENT_TRACE),generation);return;}
        for(int i=0;i<N;i++){float v=samples[(write+i)&(N-1)];re[reverse[i]]=v*window[i];im[reverse[i]]=0;}
        for(int len=2;len<=N;len*=2){int half=len/2,step=N/len;for(int start=0;start<N;start+=len){for(int j=0;j<half;j++){
            int a=start+j,b=a+half,k=j*step;float tr=re[b]*cos[k]-im[b]*sin[k],ti=re[b]*sin[k]+im[b]*cos[k];
            re[b]=re[a]-tr;im[b]=im[a]-ti;re[a]+=tr;im[a]+=ti;
        }}}
        double b=0,m=0,t=0;java.util.Arrays.fill(powers,0);float[] bands=new float[BANDS],trace=new float[TRACE];
        int band=0;
        for(int i=1;i<N/2;i++){
            float hz=(float)i*rate/N;double power=(double)re[i]*re[i]+(double)im[i]*im[i];
            if(hz<35)continue;if(hz>=12000)break;
            while(band<BANDS-1&&hz>=edges[band])band++;
            powers[band]+=power;
            if(hz<250)b+=power;else if(hz<2500)m+=power;else t+=power;
        }
        // Hann-windowed energy normalized to PCM amplitude, independent of bin count.
        float bass=unit((float)Math.sqrt(b)*5f/N),mid=unit((float)Math.sqrt(m)*5f/N),treble=unit((float)Math.sqrt(t)*5f/N);
        float rms=(float)Math.sqrt(sum/N);
        float energy=unit(rms*2.8f);
        float spectralRise=0f;
        for(int i=0;i<BANDS;i++){bands[i]=unit((float)Math.sqrt(powers[i])*5f/N);spectralRise+=Math.max(0f,bands[i]-previousBands[i])*(i<5?1f:i<9?.55f:.25f);previousBands[i]=bands[i];}
        float flux=unit(3.5f*Math.max(0f,bass-prevBass)+1.7f*Math.max(0f,mid-prevMid)+.8f*Math.max(0f,treble-prevTreble));
        flux=unit(.78f*flux+.22f*unit(spectralRise*2.8f));
        float hit=unit(Math.max(flux,Math.max(0f,(bass-average)/(average+.045f))*.24f+Math.max(0f,bass-prevBass)*3f));
        float threshold=Math.max(.18f,Math.min(.48f,fluxAverage*1.65f+.12f));
        fluxAverage=decay*fluxAverage+(1f-decay)*flux;
        frames+=elapsed;
        if((bass>.035f||mid>.06f)&&energy>.045f&&hit>threshold&&frames-lastOnset>rate*.22f){
            long interval=frames-previousBeat;
            if(previousBeat>0&&interval>=rate*.27f&&interval<=rate*1.2f){
                float estimate=60f*rate/interval;
                if(tempo==0){tempo=estimate;confidence=.18f;}
                else if(Math.abs(estimate-tempo)<tempo*.18f){tempo=tempo*.82f+estimate*.18f;confidence=unit(confidence+.12f);}
                else{confidence*=.72f;if(confidence<.15f)tempo=estimate;}
            }else if(previousBeat>0)confidence*=.65f;
            previousBeat=lastOnset=frames;++beatCount;
        }
        if(previousBeat>0&&frames-previousBeat>rate*2L)confidence*=confidenceDecay;
        average=decay*average+(1f-decay)*bass;prevBass=bass;prevMid=mid;prevTreble=treble;
        // Signed representative sample in each segment; never synthesize waveform data.
        for(int i=0;i<TRACE;i++){int start=i*N/TRACE,end=(i+1)*N/TRACE;float peak=0;for(int q=start;q<end;q++)if(Math.abs(samples[(write+q)&(N-1)])>Math.abs(peak))peak=samples[(write+q)&(N-1)];trace[i]=Math.max(-1f,Math.min(1f,peak));}
        publish(new Frame(bass,mid,treble,energy,hit,confidence>=.55f?tempo:0f,confidence,beatCount,beatAgeMs(),bands,trace),generation);
    }
}

