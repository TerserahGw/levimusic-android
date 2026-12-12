package com.reaaurelis.levimusic.embedded;
import android.media.AudioFormat;
import android.media.MediaCodec;
import android.media.MediaExtractor;
import android.media.MediaFormat;
import java.io.File;
import java.nio.ByteBuffer;
import java.nio.ByteOrder;

/** Best-effort local PCM preview on a separate bounded background worker. */
final class OfflineMusicPreview {
 static OfflineEnergyProfile scan(String path,int startMs){
  OfflineEnergyProfile result=new OfflineEnergyProfile(startMs);
  MediaExtractor extractor=null;MediaCodec decoder=null;
  try{
   File file=new File(path);
   if(!file.isAbsolute()||!file.isFile()||file.getParentFile()==null||!"music".equals(file.getParentFile().getName())||file.length()>200_000_000L)return result;
   extractor=new MediaExtractor();extractor.setDataSource(file.getAbsolutePath());
   MediaFormat format=null;
   for(int i=0;i<extractor.getTrackCount();i++){
    MediaFormat candidate=extractor.getTrackFormat(i);String mime=candidate.getString(MediaFormat.KEY_MIME);
    if(mime!=null&&mime.startsWith("audio/")){format=candidate;extractor.selectTrack(i);break;}
   }
   if(format==null)return result;
   if(startMs>0)extractor.seekTo((long)startMs*1000,MediaExtractor.SEEK_TO_PREVIOUS_SYNC);
   int rate=format.getInteger(MediaFormat.KEY_SAMPLE_RATE),channels=format.getInteger(MediaFormat.KEY_CHANNEL_COUNT),encoding=AudioFormat.ENCODING_PCM_16BIT;
   decoder=MediaCodec.createDecoderByType(format.getString(MediaFormat.KEY_MIME));decoder.configure(format,null,null,0);decoder.start();
   boolean inputEnd=false,outputEnd=false;MediaCodec.BufferInfo info=new MediaCodec.BufferInfo();
   final long limit=System.nanoTime()+4_000_000_000L;
   while(!outputEnd&&!Thread.currentThread().isInterrupted()&&System.nanoTime()<limit){
    if(!inputEnd){
     int in=decoder.dequeueInputBuffer(2000);
     if(in>=0){
      ByteBuffer b=decoder.getInputBuffer(in);if(b==null)break;b.clear();
      long t=extractor.getSampleTime();int n=t<0||t>=result.endMicros()?-1:extractor.readSampleData(b,0);
      if(n<0){decoder.queueInputBuffer(in,0,0,0,MediaCodec.BUFFER_FLAG_END_OF_STREAM);inputEnd=true;}
      else{decoder.queueInputBuffer(in,0,n,t,0);extractor.advance();}
     }
    }
    int out=decoder.dequeueOutputBuffer(info,2000);
    if(out==MediaCodec.INFO_OUTPUT_FORMAT_CHANGED){
     MediaFormat actual=decoder.getOutputFormat();
     rate=actual.getInteger(MediaFormat.KEY_SAMPLE_RATE);channels=actual.getInteger(MediaFormat.KEY_CHANNEL_COUNT);
     encoding=actual.containsKey(MediaFormat.KEY_PCM_ENCODING)?actual.getInteger(MediaFormat.KEY_PCM_ENCODING):AudioFormat.ENCODING_PCM_16BIT;
    }else if(out>=0){
     try{
      ByteBuffer b=decoder.getOutputBuffer(out);
      int bytes=encoding==AudioFormat.ENCODING_PCM_FLOAT?4:encoding==AudioFormat.ENCODING_PCM_16BIT?2:0;
      if(b!=null&&bytes>0&&rate>=8000&&rate<=192000&&channels>=1&&channels<=8&&info.offset>=0&&info.size>0&&info.offset<=b.limit()-info.size){
       b.order(ByteOrder.nativeOrder());int stride=channels*bytes,frames=info.size/stride;
       for(int i=0;i<frames;i+=4){
        long at=info.presentationTimeUs+1_000_000L*i/rate;int o=info.offset+i*stride;float v=0;
        for(int ch=0;ch<channels;ch++){
         float a=bytes==4?b.getFloat(o+ch*bytes):b.getShort(o+ch*bytes)/32768f;
         if(Math.abs(a)>Math.abs(v))v=a;
        }
        result.sample(at,v);
       }
      }
      outputEnd=(info.flags&MediaCodec.BUFFER_FLAG_END_OF_STREAM)!=0;
     }finally{decoder.releaseOutputBuffer(out,false);}
    }
   }
  }catch(Exception|LinkageError ignored){}
  finally{
   if(decoder!=null){try{decoder.stop();}catch(Exception ignored){}try{decoder.release();}catch(Exception ignored){}}
   if(extractor!=null)try{extractor.release();}catch(Exception ignored){}
  }
  return result;
 }
}
