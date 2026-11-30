package com.reaaurelis.levimusic.embedded;

import android.net.Uri;
import android.util.Log;
import org.json.JSONArray;
import org.json.JSONObject;
import org.schabi.newpipe.extractor.NewPipe;
import org.schabi.newpipe.extractor.ServiceList;
import org.schabi.newpipe.extractor.InfoItem;
import org.schabi.newpipe.extractor.ListExtractor;
import org.schabi.newpipe.extractor.downloader.Downloader;
import org.schabi.newpipe.extractor.downloader.Request;
import org.schabi.newpipe.extractor.downloader.Response;
import org.schabi.newpipe.extractor.playlist.PlaylistExtractor;
import org.schabi.newpipe.extractor.search.SearchExtractor;
import org.schabi.newpipe.extractor.stream.StreamInfo;
import org.schabi.newpipe.extractor.stream.StreamInfoItem;
import org.schabi.newpipe.extractor.stream.AudioStream;
import okhttp3.OkHttpClient;
import okhttp3.RequestBody;
import okhttp3.MediaType;
import java.io.IOException;
import java.util.*;
import java.util.concurrent.TimeUnit;

/** Local metadata and stream resolver, isolated from the UI and Bridge service.
 * Called only by the mod's playback worker. No account credentials, local server,
 * cookies persisted by this adapter, or background threads started by this class.
 */
public final class LocalEngine {
    private static final String TAG="LeviMusicEmbedded";
    private static volatile OkHttpClient http;
    private static volatile boolean cancelled;
    private static long deadline;
    private static void begin(){deadline=System.nanoTime()+TimeUnit.SECONDS.toNanos(20);}
    public static void cancel(){cancelled=true;OkHttpClient c=http;if(c!=null)c.dispatcher().cancelAll();}
    private static boolean ready;
    private static final String HOST="https://www.youtube.com/watch?v=";
    private LocalEngine(){}
    public static synchronized boolean initialize(){
        if(ready)return true;
        try{
            cancelled=false;http=new OkHttpClient.Builder().connectTimeout(8,TimeUnit.SECONDS)
                .readTimeout(12,TimeUnit.SECONDS).callTimeout(18,TimeUnit.SECONDS)
                .followRedirects(true).retryOnConnectionFailure(false).build();
            NewPipe.init(new Downloader(){
                @Override public Response execute(Request r)throws IOException{
                    if(cancelled)throw new IOException("Cancelled");
                    long remaining=deadline-System.nanoTime();if(remaining<=0)throw new IOException("Operation timeout");
                    okhttp3.Request.Builder b=new okhttp3.Request.Builder().url(r.url());
                    for(Map.Entry<String,List<String>> h:r.headers().entrySet())
                        for(String value:h.getValue())b.addHeader(h.getKey(),value);
                    if(r.headers().keySet().stream().noneMatch(k->k.equalsIgnoreCase("User-Agent")))
                        b.header("User-Agent","Mozilla/5.0 (Linux; Android 16) AppleWebKit/537.36 Chrome/131.0.0.0 Mobile Safari/537.36");
                    String method=r.httpMethod();
                    byte[] data=r.dataToSend();
                    RequestBody body=("POST".equals(method)||"PUT".equals(method)||"PATCH".equals(method))
                        ?RequestBody.create(data==null?new byte[0]:data,(MediaType)null):null;
                    b.method(method,body);
                    okhttp3.Call call=http.newCall(b.build());call.timeout().timeout(Math.min(remaining,TimeUnit.SECONDS.toNanos(18)),TimeUnit.NANOSECONDS);
                    if(cancelled){call.cancel();throw new IOException("Cancelled");}
                    try(okhttp3.Response res=call.execute()){
                        if(res.body()!=null&&res.body().contentLength()>8_000_000)throw new IOException("Response too large");
                        if(res.body()!=null&&res.body().source().request(8_000_001L))throw new IOException("Response too large");
                        String text=res.body()==null?"":res.body().string();
                        if(text.length()>8_000_000)throw new IOException("Response too large");
                        return new Response(res.code(),res.message(),res.headers().toMultimap(),text,res.request().url().toString());
                    }
                }
            });
            ready=true;return true;
        }catch(Exception|LinkageError e){Log.w(TAG,"Initialization failed",e);close();return false;}
    }
    private static String id(String value){
        if(value==null)return "";
        try{
            Uri u=Uri.parse(value);String host=u.getHost();
            if(!"https".equals(u.getScheme())||host==null)return "";
            if(!Arrays.asList("www.youtube.com","youtube.com","m.youtube.com","music.youtube.com","youtu.be").contains(host))return "";
            String v=u.getQueryParameter("v");
            List<String> p=u.getPathSegments();
            if(v==null&&!p.isEmpty()){
                if(host.equals("youtu.be"))v=p.get(0);
                else if(p.size()>=2&&Arrays.asList("shorts","live","embed").contains(p.get(0)))v=p.get(1);
            }
            return v!=null&&v.matches("[A-Za-z0-9_-]{11}")?v:"";
        }catch(Exception e){return "";}
    }
    private static String clean(String s,int limit){return s==null?"":s.substring(0,Math.min(s.length(),limit));}
    private static JSONObject track(String id,String title,String artist)throws Exception{
        if(id.isEmpty())return null;
        return new JSONObject().put("id",id).put("title",clean(title,400)).put("artist",clean(artist,350))
            .put("art","https://i.ytimg.com/vi/"+id+"/hqdefault.jpg");
    }
    private static void append(List<? extends InfoItem> entries,JSONArray result,Set<String> seen,int limit,boolean musicOnly)throws Exception{
        if(entries==null)return;
        for(InfoItem entry:entries){
            if(result.length()>=limit)break;
            if(!(entry instanceof StreamInfoItem))continue;
            StreamInfoItem s=(StreamInfoItem)entry;String id=id(s.getUrl());long duration=s.getDuration();
            if(id.isEmpty()||duration<=0||!seen.add(id))continue;
            if(musicOnly&&(duration<45||duration>900||clean(s.getName(),400).toLowerCase(Locale.ROOT).matches(".*\\b(podcast|interview|reaction|live stream|full album)\\b.*")))continue;
            JSONObject t=track(id,s.getName(),s.getUploaderName());if(t!=null)result.put(t);
        }
    }
    private static String reply(JSONArray tracks,String name)throws Exception{
        return new JSONObject().put("ok",true).put("tracks",tracks).put("name",clean(name,120)).toString();
    }
    private static String failed(String operation,Throwable e){
        // Do not log expiring stream URLs or request credentials.
        Log.w(TAG,operation+" failed: "+e.getClass().getSimpleName());
        return "";
    }
    public static synchronized String search(String input){
        if(!initialize()||input==null||input.trim().isEmpty()||input.length()>2048)return "";
        begin();try{
            JSONArray found=new JSONArray();Set<String> seen=new HashSet<>();
            String video=id(input);
            Uri uri=Uri.parse(input);String list=uri.isHierarchical()&&"https".equals(uri.getScheme())?uri.getQueryParameter("list"):null;
            String host=uri.getHost();
            if("https".equals(uri.getScheme())&&host!=null&&Arrays.asList("www.youtube.com","youtube.com","m.youtube.com","music.youtube.com","youtu.be").contains(host)&&list!=null&&list.matches("[A-Za-z0-9_-]{10,100}")){
                PlaylistExtractor p=ServiceList.YouTube.getPlaylistExtractor("https://www.youtube.com/playlist?list="+list);
                p.fetchPage();ListExtractor.InfoItemsPage<StreamInfoItem> page=p.getInitialPage();
                for(int i=0;i<5&&page!=null&&found.length()<120;i++){
                    append(page.getItems(),found,seen,120,false);
                    if(page.getNextPage()==null||found.length()>=120||i==4)break;
                    page=p.getPage(page.getNextPage());
                }
                return reply(found,p.getName());
            }
            if(!video.isEmpty()){
                StreamInfo info=StreamInfo.getInfo(ServiceList.YouTube,HOST+video);
                JSONObject t=track(video,info.getName(),info.getUploaderName());if(t!=null)found.put(t);
            }else{
                if(input.startsWith("https://")||input.startsWith("http://"))return "";
                SearchExtractor extractor=ServiceList.YouTube.getSearchExtractor(input,Collections.singletonList("videos"),"");
                extractor.fetchPage();append(extractor.getInitialPage().getItems(),found,seen,25,false);
            }
            return reply(found,"");
        }catch(Exception|LinkageError e){return failed("Catalog",e);}
    }
    public static synchronized String related(String video){
        if(!initialize()||video==null||!video.matches("[A-Za-z0-9_-]{11}"))return "";
        begin();try{
            StreamInfo info=StreamInfo.getInfo(ServiceList.YouTube,HOST+video);
            JSONArray found=new JSONArray();Set<String> seen=new HashSet<>();seen.add(video);
            append(info.getRelatedItems(),found,seen,12,true);return reply(found,"");
        }catch(Exception|LinkageError e){return failed("Related",e);}
    }
    public static synchronized String resolve(String video){
        if(!initialize()||video==null||!video.matches("[A-Za-z0-9_-]{11}"))return "";
        begin();try{
            StreamInfo info=StreamInfo.getInfo(ServiceList.YouTube,HOST+video);
            List<AudioStream> streams=info.getAudioStreams();if(streams==null)return "";
            List<AudioStream> candidates=new ArrayList<>();
            for(AudioStream s:streams){String url=s.getContent();if(url!=null&&url.startsWith("https://")&&url.length()<=16000)candidates.add(s);}
            candidates.sort((a,b)->Integer.compare(score(b),score(a)));
            JSONArray urls=new JSONArray();
            for(AudioStream s:candidates){if(urls.length()>=3)break;urls.put(s.getContent());}
            return new JSONObject().put("urls",urls).toString();
        }catch(Exception|LinkageError e){return failed("Audio",e);}
    }
    private static int score(AudioStream s){
        String f=s.getFormat()==null?"":s.getFormat().name().toLowerCase(Locale.ROOT);
        // Prefer AAC/MP4 compatibility for Android's built-in MediaPlayer.
        return (f.contains("m4a")||f.contains("aac")?1000:0)+Math.max(0,s.getAverageBitrate());
    }
    public static synchronized void close(){
        ready=false;cancel();
        if(http!=null){http.dispatcher().cancelAll();http.connectionPool().evictAll();http.dispatcher().executorService().shutdown();http=null;}
    }
}
