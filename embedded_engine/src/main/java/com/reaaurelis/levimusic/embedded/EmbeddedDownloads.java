package com.reaaurelis.levimusic.embedded;

import org.json.*;
import okhttp3.*;
import java.io.*;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.nio.file.StandardCopyOption;
import java.util.concurrent.*;

/** One user-requested offline job at a time, independent of the playback looper. */
final class EmbeddedDownloads {
    private static final long MAX=150_000_000L;
    private final ExecutorService worker=Executors.newSingleThreadExecutor(r->{Thread t=new Thread(r,"LeviMusicOffline");t.setDaemon(true);return t;});
    private final OkHttpClient http=new OkHttpClient.Builder().connectTimeout(12,TimeUnit.SECONDS)
        .readTimeout(20,TimeUnit.SECONDS).callTimeout(150,TimeUnit.SECONDS).followRedirects(true).followSslRedirects(false).build();
    private volatile String state="idle",id="",title="",message="";
    private volatile int progress;
    private volatile long downloadedBytes,totalBytes;
    private volatile boolean cancelled;
    private Future<?> job;
    private volatile Call active;
    private void status(String s,String m,int p){message=m;progress=p;state=s;}
    String snapshot(){try{return new JSONObject().put("state",state).put("id",id).put("title",title).put("message",message).put("progress",progress).put("bytes",downloadedBytes).put("total",totalBytes).toString();}catch(Exception e){return "";}}
    synchronized boolean start(JSONObject request){
        if(job!=null&&!job.isDone())return false;
        String video=request.optString("id");if(!video.matches("[A-Za-z0-9_-]{11}"))return false;
        File folder=new File(request.optString("folder"));
        if(!folder.isAbsolute()||!folder.getName().equals("music"))return false;
        id=video;title=request.optString("title");cancelled=false;downloadedBytes=0;totalBytes=0;status("running","Resolving audio",0);
        job=worker.submit(()->run(request,folder,video));return true;
    }
    private void check()throws IOException{if(cancelled||Thread.currentThread().isInterrupted())throw new IOException("Cancelled");}
    private static void atomicText(File file,String text)throws Exception{
        File part=new File(file.getParentFile(),file.getName()+".part");
        try{try(FileOutputStream out=new FileOutputStream(part)){out.write(text.getBytes(StandardCharsets.UTF_8));out.getFD().sync();}
            Files.move(part.toPath(),file.toPath(),StandardCopyOption.REPLACE_EXISTING);}
        finally{part.delete();}
    }
    private static String quoted(String s){return "\""+s.replace("\\","\\\\").replace("\"","\\\"").replace('\n',' ').replace('\r',' ')+"\"";}
    private String download(String url,File temp)throws Exception{
        if(!url.startsWith("https://"))throw new IOException("Secure source required");
        Call call=http.newCall(new Request.Builder().url(url).build());active=call;
        try(Response response=call.execute()){
            check();if(!response.isSuccessful()||response.body()==null||!response.request().url().isHttps())throw new IOException("Audio unavailable");
            long expected=response.body().contentLength();totalBytes=Math.max(0,expected);downloadedBytes=0;if(expected>MAX)throw new IOException("File too large");
            try(InputStream in=response.body().byteStream();FileOutputStream out=new FileOutputStream(temp)){
                byte[] head=new byte[32];int at=0;
                while(at<head.length){int n=in.read(head,at,head.length-at);if(n<=0)break;at+=n;}
                String ext=AudioFormat.extension(head,at,response.header("Content-Type",""));
                if(ext.isEmpty())throw new IOException("Unsupported audio container");
                out.write(head,0,at);long count=at;downloadedBytes=count;byte[] buffer=new byte[32768];int n;
                while((n=in.read(buffer))!=-1){check();if(n==0)continue;count+=n;downloadedBytes=count;if(count>MAX)throw new IOException("File too large");out.write(buffer,0,n);if(expected>0)progress=(int)Math.min(85,count*85/expected);}
                if(count<=0||expected>0&&count!=expected)throw new IOException("Incomplete audio");
                out.getFD().sync();return ext;
            }
        }finally{active=null;}
    }
    private void run(JSONObject request,File folder,String video){
        File part=new File(folder,video+".part");boolean saved=false;
        try{
            check();if(!folder.isDirectory()&&!folder.mkdirs())throw new IOException("Storage unavailable");
            String ext=null;
            for(String candidate:new String[]{".m4a",".mp3",".webm",".ogg",".aac",".opus",".flac",".wav",".mp4"}){
                File existing=new File(folder,video+candidate);if(existing.isFile()&&existing.length()>0){ext=candidate;saved=true;break;}
            }
            if(!saved){
                String resolved=LocalEngine.resolve(video);
                JSONArray urls=new JSONObject(resolved).optJSONArray("urls");
                if(urls==null||urls.length()==0)throw new IOException("Audio source unavailable");
                status("running","Saving audio",1);
                for(int i=0;i<Math.min(3,urls.length());i++){
                    check();try{ext=download(urls.optString(i),part);break;}catch(Exception e){part.delete();ext=null;check();}
                }
                if(ext==null)throw new IOException("Audio download failed; retry from search");
                check();Files.move(part.toPath(),new File(folder,video+ext).toPath(),StandardCopyOption.REPLACE_EXISTING);saved=true;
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
        }catch(Exception|LinkageError e){status(cancelled?"cancelled":"error",saved?"Audio saved; remaining metadata incomplete":cancelled?"Download cancelled":"Download failed; retry from search",progress);}
        finally{part.delete();active=null;}
    }
    synchronized void cancel(){cancelled=true;Call c=active;if(c!=null)c.cancel();}
    synchronized void close(){cancel();worker.shutdownNow();http.dispatcher().cancelAll();http.connectionPool().evictAll();}
}
