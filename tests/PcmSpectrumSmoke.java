import com.reaaurelis.levimusic.bridge.PcmSpectrum;
public class PcmSpectrumSmoke {
 static void check(boolean value,String message){if(!value)throw new AssertionError(message);}
 static PcmSpectrum.Frame tone(int hz){PcmSpectrum p=new PcmSpectrum();p.reset(48000);for(int i=0;i<8192;i++)p.sample((float)(.7*Math.sin(2*Math.PI*hz*i/48000)));return p.frame();}
 public static void main(String[] args){
  PcmSpectrum.Frame a=tone(100),b=tone(1000),c=tone(6000);
  check(a.fresh()&&a.bass>a.mid*5&&a.bass>a.treble*5,"bass isolation");
  check(b.mid>b.bass*5&&b.mid>b.treble*5,"mid isolation");
  check(c.treble>c.bass*5&&c.treble>c.mid*5,"treble isolation");
  check(a.bandsCsv().split(",").length==12&&a.traceCsv().split(",").length==24,"visual payload");
  float low=0,high=0;for(int i=0;i<4;i++)low+=a.band(i);for(int i=8;i<12;i++)high+=a.band(i);check(low>high*5,"spectral bins");
  boolean positive=false,negative=false;for(int i=0;i<24;i++){positive|=a.trace(i)>0;negative|=a.trace(i)<0;}check(positive&&negative,"signed PCM trace");
  PcmSpectrum p=new PcmSpectrum();p.reset(48000);
  for(int i=0;i<48000*8;i++){float amplitude=i%24000<4800?.8f:0f;p.sample((float)(amplitude*Math.sin(2*Math.PI*100*i/48000)));}
  PcmSpectrum.Frame f=p.frame();check(f.beatCount>=12&&f.beatCount<=18,"onset count "+f.beatCount);check(f.bpm>110&&f.bpm<130&&f.confidence>.55f,"tempo "+f.bpm);check(f.beatAgeMs>=0&&f.beatAgeMs<550,"measured beat age "+f.beatAgeMs);
  for(int hz:new int[]{15,20,30,45,60}){
   PcmSpectrum rate=new PcmSpectrum();rate.setAnalysisHz(hz);rate.reset(48000);
   for(int i=0;i<48000;i++)rate.sample((float)(.5*Math.sin(2*Math.PI*100*i/48000)));
   long windows=rate.analyzedWindows();check(windows>=hz-3&&windows<=hz,"analysis rate "+hz+": "+windows);
   check(rate.frame().bass>rate.frame().mid*5,"rate spectrum");
  }
  PcmSpectrum midBeat=new PcmSpectrum();midBeat.reset(48000);
  for(int i=0;i<48000*8;i++){float a2=i%24000<4800?.8f:0f;midBeat.sample((float)(a2*Math.sin(2*Math.PI*700*i/48000)));}
  check(midBeat.frame().beatCount>=12&&midBeat.frame().beatCount<=18,"mid-band onset count "+midBeat.frame().beatCount);
  PcmSpectrum suspended=new PcmSpectrum();suspended.reset(48000);suspended.setAnalysisHz(0);for(int i=0;i<48000;i++)suspended.sample(.5f);check(suspended.analyzedWindows()==0&&!suspended.frame().fresh(),"FFT disabled");suspended.setAnalysisHz(20);for(int i=0;i<4096;i++)suspended.sample((float)(.5*Math.sin(2*Math.PI*100*i/48000)));check(suspended.frame().fresh()&&suspended.frame().bass>0,"FFT resumes with fresh samples");
  p.reset(48000);check(!p.frame().fresh(),"reset");for(int i=0;i<4096;i++)p.sample(0);check(p.frame().energy==0&&p.frame().onset==0,"silence");
  for(int i=0;i<4096;i++)p.sample(i%2==0?Float.NaN:.00001f);check(p.frame().energy==0&&p.frame().onset==0,"quiet / nonfinite input");
  PcmSpectrum discontinuity=new PcmSpectrum();discontinuity.reset(48000);
  for(int i=0;i<8192;i++)discontinuity.sample((float)(.7*Math.sin(2*Math.PI*100*i/48000)));
  check(discontinuity.frame().fresh(),"pre-discontinuity frame");discontinuity.discontinuity();
  check(!discontinuity.frame().fresh(),"stale frame invalidated");
  for(int i=0;i<1024;i++)discontinuity.sample((float)(.7*Math.sin(2*Math.PI*100*i/48000)));
  check(!discontinuity.frame().fresh(),"partial old FFT window rejected");
  for(int i=1024;i<4096;i++)discontinuity.sample((float)(.7*Math.sin(2*Math.PI*100*i/48000)));
  check(discontinuity.frame().fresh()&&discontinuity.frame().bass>0,"post-discontinuity frame");
 }
}
