package com.reaaurelis.levimusic.embedded;

import org.json.*;
import okhttp3.*;
import java.io.*;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.nio.file.StandardCopyOption;
import java.util.concurrent.*;

/** One user-requested offline job at a time, independent of the playback looper.
 * Audio downloads to <id>.part and is renamed to its final name only when
 * complete. Pause (offline cmd "pause") and errors preserve the .part so the
 * next start resumes with a Range request; explicit cancel (cmd "cancel")
 * deletes it. A <id>.part.meta sidecar records the total size the .part was
 * started with so a different encode candidate is never appended to. */
final class EmbeddedDownloads {
    private static final long MAX=150_000_000L;
    private final ExecutorService worker=Executors.newSingleThreadExecutor(r->{Thread t=new Thread(r,"LeviMusicOffline");t.setDaemon(true);return t;});
    private final OkHttpClient http=new OkHttpClient.Builder().connectTimeout(12,TimeUnit.SECONDS)
        .readTimeout(20,TimeUnit.SECONDS).callTimeout(150,TimeUnit.SECONDS).followRedirects(true).followSslRedirects(false).build();
    private volatile String state="idle",id="",title="",message="";
    private volatile int progress;
    private volatile long downloadedBytes,totalBytes;
    private volatile boolean cancelled,paused;
    private Future<?> job;
    private volatile Call active;
    private volatile File partFile,sidecarFile;
    private void status(String s,String m,int p){message=m;progress=p;state=s;}
    String snapshot(){try{return new JSONObject().put("state",state).put("id",id).put("title",title).put("message",message).put("progress",progress).put("bytes",downloadedBytes).put("total",totalBytes).toString();}catch(Exception e){return "";}}
    synchronized boolean start(JSONObject request){
        if(job!=null&&!job.isDone())return false;
        String video=request.optString("id");if(!video.matches("[A-Za-z0-9_-]{11}"))return false;
        File folder=new File(request.optString("folder"));
        if(!folder.isAbsolute()||!folder.getName().equals("music"))return false;
        id=video;title=request.optString("title");cancelled=false;paused=false;
        partFile=new File(folder,video+".part");sidecarFile=new File(folder,video+".part.meta");
        downloadedBytes=partFile.isFile()?partFile.length():0;totalBytes=recordedTotal(sidecarFile);
        status("running",downloadedBytes>0?"Resuming audio":"Resolving audio",0);
        job=worker.submit(()->run(request,folder,video));return true;
    }
    private void check()throws IOException{if(cancelled||paused||Thread.currentThread().isInterrupted())throw new IOException("Cancelled");}
    private static long recordedTotal(File sidecar){
        try{String text=new String(Files.readAllBytes(sidecar.toPath()),StandardCharsets.UTF_8).trim();
            long total=Long.parseLong(text);return total>0?total:0;}catch(Exception e){return 0;}
    }
    private void recordTotal(File sidecar,long total){
        if(total<=0)return;try{atomicText(sidecar,total+"\n");}catch(Exception ignored){}
    }
    private static byte[] headOf(File file){
        byte[] head=new byte[32];int at=0;
        try(FileInputStream in=new FileInputStream(file)){while(at<head.length){int n=in.read(head,at,head.length-at);if(n<=0)break;at+=n;}}
        catch(IOException e){return new byte[0];}
        return java.util.Arrays.copyOf(head,at);
    }
    private static void atomicText(File file,String text)throws Exception{
        File part=new File(file.getParentFile(),file.getName()+".part");
        try{try(FileOutputStream out=new FileOutputStream(part)){out.write(text.getBytes(StandardCharsets.UTF_8));out.getFD().sync();}
            Files.move(part.toPath(),file.toPath(),StandardCopyOption.REPLACE_EXISTING);}
        finally{part.delete();}
    }
    private static String quoted(String s){return "\""+s.replace("\\","\\\\").replace("\"","\\\"").replace('\n',' ').replace('\r',' ')+"\"";}
    /** Downloads url into temp (.part), resuming from its current size with a
     * Range request when possible. Returns the container extension once temp
     * holds the complete file; on any failure temp keeps whatever bytes were
     * written so a later start can resume. */
    private String download(String url,File temp,File sidecar)throws Exception{
        if(!url.startsWith("https://"))throw new IOException("Secure source required");
        for(int attempt=0;attempt<2;attempt++){
            check();
            long offset=temp.isFile()?temp.length():0;
            String knownExt="";
            if(offset>MAX){temp.delete();sidecar.delete();offset=0;}
            if(offset>0){
                byte[] head=headOf(temp);knownExt=AudioFormat.extension(head,head.length,"");
                if(knownExt.isEmpty()){temp.delete();sidecar.delete();offset=0;} // corrupt/foreign partial
            }
            Request.Builder request=new Request.Builder().url(url);
            if(offset>0)request.header("Range","bytes="+offset+"-");
            Call call=http.newCall(request.build());active=call;
            try(Response response=call.execute()){
                check();if(response.body()==null||!response.request().url().isHttps())throw new IOException("Audio unavailable");
                long contentLength=response.body().contentLength();
                RangeResume.Decision decision=RangeResume.decide(response.code(),offset,
                    response.header("Content-Range"),contentLength,recordedTotal(sidecar));
                if(decision.action==RangeResume.Action.FAIL)throw new IOException("Audio unavailable");
                if(decision.action==RangeResume.Action.REFETCH){
                    // Wrong segment or different encode: discard and retry fresh.
                    temp.delete();sidecar.delete();downloadedBytes=0;
                    if(attempt==1)throw new IOException("Audio unavailable");
                    continue;
                }
                if(decision.action==RangeResume.Action.COMPLETE){
                    downloadedBytes=offset;totalBytes=decision.total;progress=85;
                    return knownExt;
                }
                boolean append=decision.action==RangeResume.Action.APPEND;
                long base=append?offset:0,expected=decision.total;
                if(expected>MAX){temp.delete();sidecar.delete();throw new IOException("File too large");}
                if(!append)sidecar.delete();
                recordTotal(sidecar,expected);
                totalBytes=Math.max(0,expected);downloadedBytes=base;
                if(expected>0)progress=(int)Math.min(85,base*85/expected);
                try(InputStream in=response.body().byteStream();FileOutputStream out=new FileOutputStream(temp,append)){
                    String ext=knownExt;long count=base;
                    if(!append){
                        byte[] head=new byte[32];int at=0;
                        while(at<head.length){int n=in.read(head,at,head.length-at);if(n<=0)break;at+=n;}
                        ext=AudioFormat.extension(head,at,response.header("Content-Type",""));
                        if(ext.isEmpty()){temp.delete();sidecar.delete();throw new IOException("Unsupported audio container");}
                        out.write(head,0,at);count=at;downloadedBytes=count;
                    }
                    byte[] buffer=new byte[32768];int n;
                    while((n=in.read(buffer))!=-1){check();if(n==0)continue;
                        if(count+n>MAX){out.close();temp.delete();sidecar.delete();throw new IOException("File too large");}
                        out.write(buffer,0,n);count+=n;downloadedBytes=count;
                        if(expected>0)progress=(int)Math.min(85,count*85/expected);}
                    if(count<=0||expected>0&&count!=expected
                       ||contentLength>=0&&count-base!=contentLength
                          &&!(base==0&&count==contentLength))
                        throw new IOException("Incomplete audio");
                    out.getFD().sync();return ext;
                }
            }finally{active=null;}
        }
        throw new IOException("Audio unavailable");
    }
    private void run(JSONObject request,File folder,String video){
        File part=new File(folder,video+".part"),sidecar=new File(folder,video+".part.meta");boolean saved=false;
        try{
            check();if(!folder.isDirectory()&&!folder.mkdirs())throw new IOException("Storage unavailable");
            String ext=null;
            for(String candidate:new String[]{".m4a",".mp3",".webm",".ogg",".aac",".opus",".flac",".wav",".mp4"}){
                File existing=new File(folder,video+candidate);if(existing.isFile()&&existing.length()>0){ext=candidate;saved=true;break;}
            }
            if(!saved){
                String resolved=LocalEngine.resolve(video);
                JSONObject resolvedJson=new JSONObject(resolved);
                JSONArray urls=resolvedJson.optJSONArray("urls");
                if(urls==null||urls.length()==0){
                    String resolveErr=resolvedJson.optString("error","");
                    throw new IOException(resolveErr.isEmpty()
                        ?"Audio source unavailable":resolveErr);
                }
                status("running",part.isFile()&&part.length()>0?"Resuming audio":"Saving audio",progress);
                for(int i=0;i<Math.min(3,urls.length());i++){
                    // A failed candidate keeps the .part; the next candidate
                    // resumes it only if its total matches the sidecar.
                    check();try{ext=download(urls.optString(i),part,sidecar);break;}catch(Exception e){ext=null;check();}
                }
                if(ext==null)throw new IOException("Audio download failed; retry from search");
                check();Files.move(part.toPath(),new File(folder,video+ext).toPath(),StandardCopyOption.REPLACE_EXISTING);saved=true;sidecar.delete();
            }
            String artist=request.optString("artist"),art=request.optString("art");
            atomicText(new File(folder,video+".meta"),quoted(title)+" "+quoted(artist)+" "+quoted(art)+"\n");
            check();status("running","Saving synchronized lyrics",90);
            boolean lyrics=false;
            try{
                JSONObject result=new JSONObject(LocalEngine.lyrics(new JSONObject().put("id",video).put("title",title).put("artist",artist)
                    .put("duration",request.optInt("duration")).put("language",request.optString("language","auto")).toString()));
                check();String raw=result.optString("syncedLyrics"),roman=result.optString("romanizedLyrics");
                if(!raw.isEmpty()&&raw.length()<500000){atomicText(new File(folder,video+".lrc"),raw);lyrics=true;}
                if(!roman.isEmpty()&&roman.length()<500000)atomicText(new File(folder,video+".roman.lrc"),roman);
            }catch(Exception ignored){check();}
            if(art.startsWith("https://i.ytimg.com/")){
                try{
                    status("running","Saving cover art",96);check();
                    Call call=http.newCall(new Request.Builder().url(art).build());active=call;
                    try(Response response=call.execute()){
                        if(response.isSuccessful()&&response.body()!=null&&response.request().url().isHttps()
                           &&!response.body().source().request(750001L)){
                            byte[] bytes=response.body().bytes();
                            if(bytes.length>3&&(bytes[0]&255)==255&&(bytes[1]&255)==216){
                                File cover=new File(folder,video+".cover"),tmp=new File(folder,video+".cover.part");
                                try{try(FileOutputStream out=new FileOutputStream(tmp)){out.write(bytes);out.getFD().sync();}check();Files.move(tmp.toPath(),cover.toPath(),StandardCopyOption.REPLACE_EXISTING);}finally{tmp.delete();}
                            }
                        }
                    }finally{active=null;}
                }catch(Exception ignored){check();}
            }
            status("done",lyrics?"Audio and synchronized lyrics saved":"Audio saved; synchronized lyrics unavailable",100);
        }catch(Exception|LinkageError e){
            if(!saved&&part.isFile())downloadedBytes=part.length();
            status(cancelled?"cancelled":paused?"paused":"error",
                saved?"Audio saved; remaining metadata incomplete"
                :cancelled?"Download cancelled":paused?"Download paused"
                :"Download failed; retry from search",progress);
        }
        finally{
            // Only an explicit cancel (or a completed save) removes the
            // partial; pause and errors keep it for byte-range resume.
            if(cancelled||saved){part.delete();sidecar.delete();}
            active=null;
        }
    }
    /** Pause: stop the transfer but preserve the .part for resume. */
    synchronized void pause(){paused=true;Call c=active;if(c!=null)c.cancel();}
    /** Explicit cancel: stop the transfer and delete any partial. */
    synchronized void cancel(){
        cancelled=true;Call c=active;if(c!=null)c.cancel();
        // Delete even if the worker is still unwinding; its writes then go
        // to an unlinked file and check() stops it. This also covers cancel
        // of a paused/idle job whose .part is waiting for resume.
        if(partFile!=null)partFile.delete();
        if(sidecarFile!=null)sidecarFile.delete();
        if(job==null||job.isDone()){
            downloadedBytes=0;totalBytes=0;
            if(!state.equals("done"))status("cancelled","Download cancelled",progress);
        }
    }
    synchronized void close(){pause();worker.shutdownNow();http.dispatcher().cancelAll();http.connectionPool().evictAll();}
}
