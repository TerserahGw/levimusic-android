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
import org.schabi.newpipe.extractor.stream.AudioTrackType;
import okhttp3.OkHttpClient;
import okhttp3.RequestBody;
import okhttp3.MediaType;
import java.io.IOException;
import java.util.*;
import java.util.concurrent.TimeUnit;

/** Local metadata and stream resolver, isolated from the UI and Bridge service.
 * Called only by the mod's playback worker. InnerTube is used only as an
 * anonymous music catalog/stream source; there is no account login (Beta9).
 */
public final class LocalEngine {
    private static final String TAG="LeviMusicEmbedded";
    private static volatile OkHttpClient http;
    private static volatile boolean cancelled;
    private static volatile InnerTubeClient musicClient;
    private static volatile MusicSourceManager discovery;
    private static volatile CatalogExplorer explorer;
    private static volatile DiscoveryDispatcher dispatcher;
    private static final java.util.concurrent.ConcurrentHashMap<Thread,okhttp3.Call> calls=new java.util.concurrent.ConcurrentHashMap<>();
    private static final Map<String,String> typedProviders=new LinkedHashMap<>();
    private static final ThreadLocal<Long> deadline=new ThreadLocal<>();
    // Bounded session-only metadata cache. Never cache signed stream URLs here.
    // Beta14: entry bound raised 16->24 for small results, but total bytes
    // capped at 1.5MB (was up to ~2.9MB), LRU eviction, hit/miss counters.
    private static final int CACHE_LIMIT=24;
    private static final int CACHE_BYTES=1_500_000;
    private static final long CACHE_TTL=TimeUnit.MINUTES.toNanos(2);
    private static final class Entry {final String json;final long at;Entry(String json){this.json=json;at=System.nanoTime();}}
    private static final LinkedHashMap<String,Entry> catalogCache=new LinkedHashMap<>(16,.75f,true);
    private static int catalogCacheBytes;
    static final java.util.concurrent.atomic.AtomicLong catalogCacheHits=new java.util.concurrent.atomic.AtomicLong();
    static final java.util.concurrent.atomic.AtomicLong catalogCacheMisses=new java.util.concurrent.atomic.AtomicLong();
    private static String cached(String key){synchronized(catalogCache){Entry e=catalogCache.get(key);if(e==null){catalogCacheMisses.incrementAndGet();return null;}if(System.nanoTime()-e.at>=CACHE_TTL){catalogCache.remove(key);catalogCacheBytes-=e.json.length();catalogCacheMisses.incrementAndGet();return null;}catalogCacheHits.incrementAndGet();return e.json;}}
    private static String remember(String key,String json,int count){synchronized(catalogCache){if(!cancelled&&count>0&&json.length()<=180000){long now=System.nanoTime();catalogCache.entrySet().removeIf(e->{boolean old=now-e.getValue().at>=CACHE_TTL;if(old)catalogCacheBytes-=e.getValue().json.length();return old;});Entry prev=catalogCache.put(key,new Entry(json));catalogCacheBytes+=json.length()-(prev==null?0:prev.json.length());while(catalogCache.size()>CACHE_LIMIT||catalogCacheBytes>CACHE_BYTES){String victim=catalogCache.keySet().iterator().next();catalogCacheBytes-=catalogCache.remove(victim).json.length();}}return json;}}
    private static final Set<String> YOUTUBE_HOSTS=Collections.unmodifiableSet(new HashSet<>(Arrays.asList("www.youtube.com","youtube.com","m.youtube.com","music.youtube.com","youtu.be")));
    private static final java.util.regex.Pattern VIDEO_ID=java.util.regex.Pattern.compile("[A-Za-z0-9_-]{11}");
    private static final java.util.regex.Pattern NON_MUSIC=java.util.regex.Pattern.compile("\\b(podcast|interview|reaction|live stream|full album)\\b");
    private static void begin(){deadline.set(System.nanoTime()+TimeUnit.SECONDS.toNanos(20));}
    public static void cancel(){cancelled=true;CatalogRepository.cancel();CatalogExtensions.clearOrigins();InnerTubeClient music=musicClient;if(music!=null)music.cancel();EmbeddedDownloads d=downloads;if(d!=null)d.pause();OkHttpClient c=http;if(c!=null)c.dispatcher().cancelAll();}
    private static volatile boolean ready;
    private static volatile AsyncPlayback audio;
    private static volatile EmbeddedDownloads downloads;
    public static String offline(String input){
        try{
            JSONObject request=new JSONObject(input);String cmd=request.optString("cmd");
            EmbeddedDownloads d=downloads;
            if(cmd.equals("status"))return d==null?"":d.snapshot();
            // "pause" stops the transfer but preserves the .part for
            // byte-range resume on the next "start"; "cancel" deletes it.
            if(cmd.equals("pause")){if(d!=null)d.pause();return "ok";}
            if(cmd.equals("cancel")){if(d!=null)d.cancel();return "ok";}
            if(!cmd.equals("start")||cancelled)return "";
            synchronized(LocalEngine.class){if(downloads==null)downloads=new EmbeddedDownloads();d=downloads;}
            return d.start(request)?"ok":"busy";
        }catch(Exception|LinkageError e){return failed("Offline",e);}
    }
    private static volatile android.content.Context hostContext;
    public static void setContext(android.content.Context c){if(c!=null){android.content.Context app=c.getApplicationContext();hostContext=app!=null?app:c;AsyncPlayback a=audio;if(a!=null)a.context(hostContext);}}
    public static String playback(String input){
        try{
            JSONObject j=new JSONObject(input);String cmd=j.optString("cmd");AsyncPlayback a=audio;
            if(cmd.equals("status"))return a==null?"{\"state\":\"idle\"}":a.status();
            if(cmd.equals("relatedResult"))return a==null?"":a.related(j.optString("id"));
            if(cmd.equals("invalidate")&&a==null)return "ok"; // empty cache: nothing to drop
            if(a==null){if(!cmd.equals("start")&&!cmd.equals("warm")&&!cmd.equals("related")&&!cmd.equals("tuning"))return "";
                synchronized(LocalEngine.class){if(audio==null){audio=new AsyncPlayback();audio.context(hostContext);}a=audio;}}
            if(cmd.equals("start")&&j.optBoolean("media3")&&hostContext==null){try{Object app=Class.forName("android.app.ActivityThread").getMethod("currentApplication").invoke(null);if(app instanceof android.content.Context)setContext((android.content.Context)app);}catch(Exception|LinkageError ignored){}}
            if(!cmd.equals("warm"))a.command(j);return "ok";
        }catch(Exception|LinkageError e){return failed("Playback",e);}
    }
    private static final class CatalogSession {
        ListExtractor<? extends InfoItem> extractor;org.schabi.newpipe.extractor.Page next;
        JSONArray tracks=new JSONArray();Set<String> seen=new HashSet<>();String title="";
    }
    private static final LinkedHashMap<String,CatalogSession> pipeSessions=new LinkedHashMap<>(8,.75f,true);
    private static String pipeArt(InfoItem entry){
        List<org.schabi.newpipe.extractor.Image> images=entry.getThumbnails();
        if(images!=null)for(int i=images.size()-1;i>=0;i--){String u=images.get(i).getUrl();if(u!=null&&u.startsWith("https://")&&u.length()<=1000)return u;}
        return "";
    }
    private static JSONObject pipeEntity(InfoItem item,String category)throws Exception{
        String u=item.getUrl();if(u==null)return null;Uri uri=Uri.parse(u);
        if(!"https".equals(uri.getScheme())||!YOUTUBE_HOSTS.contains(uri.getHost()))return null;
        List<String> parts=uri.getPathSegments();String browse="";
        if(item instanceof org.schabi.newpipe.extractor.channel.ChannelInfoItem){
            if(parts.size()>=2&&parts.get(0).equals("channel"))browse=parts.get(1);
            else if(parts.size()>=2&&parts.get(0).equals("browse"))browse=parts.get(1);
        }else if(item instanceof org.schabi.newpipe.extractor.playlist.PlaylistInfoItem){
            String list=uri.getQueryParameter("list");if(list!=null&&list.matches("[A-Za-z0-9_-]{10,150}"))browse="VL"+list;
            else if(parts.size()>=2&&parts.get(0).equals("browse"))browse=parts.get(1);
        }
        String kind=InnerTubeCatalog.entityKind(browse);
        if(kind.isEmpty())return null;
        if(category.equals("albums"))kind="album";
        String artist=item instanceof org.schabi.newpipe.extractor.playlist.PlaylistInfoItem?((org.schabi.newpipe.extractor.playlist.PlaylistInfoItem)item).getUploaderName():"";
        return new JSONObject().put("id","browse:"+browse).put("title",clean(item.getName(),400)).put("artist",clean(artist,350)).put("kind",kind).put("art",pipeArt(item)).put("source","newpipe");
    }
    private static String scrollSearch(String input,boolean more)throws Exception{
        boolean browse=input.startsWith("@browse:");String category="songs",query=input,filter="videos";
        if(browse){query=input.substring(8);category="browse";if(InnerTubeCatalog.entityKind(query).isEmpty()||query.contains("~"))return CatalogExplorer.empty("Collection requires music catalog");}
        else if(input.startsWith("@cat:")){int sep=input.indexOf(':',5);if(sep<0)return CatalogExplorer.empty("Invalid category");category=input.substring(5,sep);query=input.substring(sep+1);if(CatalogExplorer.filter(category).isEmpty())return CatalogExplorer.empty("Invalid category");
            filter=category.equals("videos")?"videos":category.equals("songs")?"music_songs":category.equals("artists")?"channels":category.equals("playlists")?"playlists":"music_albums";
        }
        CatalogSession x;synchronized(pipeSessions){x=more?pipeSessions.get(input):new CatalogSession();}
        if(x==null||more&&x.next==null)return CatalogExplorer.empty("Search expired; refresh");
        if(!more){
            if(browse){
                if(query.startsWith("VL")){org.schabi.newpipe.extractor.playlist.PlaylistExtractor ext=ServiceList.YouTube.getPlaylistExtractor("https://www.youtube.com/playlist?list="+query.substring(2));ext.fetchPage();x.title=clean(ext.getName(),200);x.extractor=ext;}
                else if(query.startsWith("UC")){org.schabi.newpipe.extractor.channel.tabs.ChannelTabExtractor ext=ServiceList.YouTube.getChannelTabExtractorFromId(query,"videos");ext.fetchPage();x.extractor=ext;}
                else return CatalogExplorer.empty("Music collection unavailable");
            }else{SearchExtractor ext=ServiceList.YouTube.getSearchExtractor(query,Collections.singletonList(filter),"");ext.fetchPage();x.extractor=ext;}
        }
        ListExtractor.InfoItemsPage<? extends InfoItem> page=more?x.extractor.getPage(x.next):x.extractor.getInitialPage();
        if(cancelled||Thread.currentThread().isInterrupted())return "";
        int old=x.tracks.length();
        for(InfoItem entry:page.getItems()){
            if(x.tracks.length()>=2000)break;
            JSONObject row=null;
            if(entry instanceof StreamInfoItem&&(category.equals("songs")||category.equals("videos")||browse)){
                StreamInfoItem song=(StreamInfoItem)entry;String id=id(song.getUrl());
                if(!id.isEmpty()&&song.getDuration()>0){row=track(id,song.getName(),song.getUploaderName());row.put("durationMs",song.getDuration()*1000L).put("source","newpipe");}
            }else if(category.equals("albums")||category.equals("artists")||category.equals("playlists"))row=pipeEntity(entry,category);
            if(row!=null&&!row.optString("title").isEmpty()&&x.seen.add(row.optString("id")))x.tracks.put(row);
        }
        x.next=page.getNextPage();synchronized(pipeSessions){if(cancelled)return "";if(x.next!=null&&(x.tracks.length()>=2000||old==x.tracks.length())){pipeSessions.remove(input);return CatalogExplorer.empty("Collection continuation incomplete; refresh to retry");}
        pipeSessions.put(input,x);
        int total=0;for(CatalogSession s:pipeSessions.values())total+=s.tracks.length();
        while(pipeSessions.size()>1&&(pipeSessions.size()>6||total>4000)){
            String victim=null;for(String key:pipeSessions.keySet())if(!key.equals(input)){victim=key;break;}
            if(victim==null)break;total-=pipeSessions.remove(victim).tracks.length();
        }}
        JSONObject out=new JSONObject().put("ok",x.tracks.length()>0).put("tracks",x.tracks).put("name",x.title).put("source","newpipe").put("hasMore",x.next!=null);
        if(x.tracks.length()==0)out.put("error","NewPipe: no rows");
        return out.toString();
    }
    private static final String HOST="https://www.youtube.com/watch?v=";
    private LocalEngine(){}
    public static boolean initialize(){
        if(ready)return true;
        synchronized(LocalEngine.class){if(ready)return true;
        try{
            cancelled=false;http=new OkHttpClient.Builder().connectTimeout(8,TimeUnit.SECONDS)
                .readTimeout(12,TimeUnit.SECONDS).callTimeout(18,TimeUnit.SECONDS)
                .followRedirects(true).retryOnConnectionFailure(false)
                .connectionPool(new okhttp3.ConnectionPool(3,2,TimeUnit.MINUTES)).build();
            NewPipe.init(new Downloader(){
                @Override public Response execute(Request r)throws IOException{
                    if(cancelled||Thread.currentThread().isInterrupted())throw new IOException("Cancelled");
                    Long until=deadline.get();long remaining=until==null?TimeUnit.SECONDS.toNanos(12):until-System.nanoTime();if(remaining<=0)throw new IOException("Operation timeout");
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
                    Thread caller=Thread.currentThread();calls.put(caller,call);
                    try{if(Thread.currentThread().isInterrupted())throw new IOException("Cancelled");}catch(IOException e){calls.remove(caller,call);throw e;}
                    try(okhttp3.Response res=call.execute()){
                        if(res.body()!=null&&res.body().contentLength()>8_000_000)throw new IOException("Response too large");
                        if(res.body()!=null&&res.body().source().request(8_000_001L))throw new IOException("Response too large");
                        String text=res.body()==null?"":res.body().string();
                        if(text.length()>8_000_000)throw new IOException("Response too large");
                        return new Response(res.code(),res.message(),res.headers().toMultimap(),text,res.request().url().toString());
                    }finally{calls.remove(caller,call);}
                }
            });
            musicClient=new InnerTubeClient();discovery=new MusicSourceManager(new InnerTubeSource(musicClient),LocalEngine::newPipeTextSearch);
            explorer=new CatalogExplorer(musicClient);dispatcher=new DiscoveryDispatcher(LocalEngine::discoverySearch,LocalEngine::cancelSearchThread,LocalEngine::fallbackHints);
            ready=true;return true;
        }catch(Exception|LinkageError e){Log.w(TAG,"Initialization failed",e);close();return false;}
        }
    }
    private static String id(String value){
        if(value==null)return "";
        try{
            Uri u=Uri.parse(value);String host=u.getHost();
            if(!"https".equals(u.getScheme())||host==null)return "";
            if(!YOUTUBE_HOSTS.contains(host))return "";
            String v=u.getQueryParameter("v");
            List<String> p=u.getPathSegments();
            if(v==null&&!p.isEmpty()){
                if(host.equals("youtu.be"))v=p.get(0);
                else if(p.size()>=2&&Arrays.asList("shorts","live","embed").contains(p.get(0)))v=p.get(1);
            }
            return v!=null&&VIDEO_ID.matcher(v).matches()?v:"";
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
            if(musicOnly&&(duration<45||duration>900||NON_MUSIC.matcher(clean(s.getName(),400).toLowerCase(Locale.ROOT)).find()))continue;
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
    /** Beta16: search failures return a real error in the result instead
     * of a bare empty string the UI can only show as "no results". */
    private static String failedJson(String operation,Throwable e){
        failed(operation,e);
        return SearchFallback.emptyResult(SearchFallback.describe(operation,e));
    }
    static synchronized StreamInfo captionInfo(String url)throws Exception{
        if(cancelled||!initialize())throw new IOException("Closed");
        begin();try{return StreamInfo.getInfo(ServiceList.YouTube,url);}finally{deadline.remove();}
    }
    public static String configureDiscovery(String input){
        try{if(!initialize())return "";MusicSourceManager manager=discovery;if(manager!=null)manager.mode(Integer.parseInt(input));return "ok";}
        catch(Exception|LinkageError ignored){return "";}
    }
    static List<MusicCatalog.Song> spotifyCandidates(String query)throws Exception{
        if(cancelled||!initialize()||Thread.currentThread().isInterrupted())throw new IOException("Cancelled");
        List<MusicCatalog.Song> found=new ArrayList<>();Set<String> seen=new HashSet<>();
        MusicSourceManager manager=discovery;
        if(manager!=null){JSONArray rows=manager.musicCandidates(query);
            for(int i=0;i<Math.min(rows.length(),12);i++){
                JSONObject row=rows.optJSONObject(i);if(row==null)continue;String id=row.optString("id");
                long duration=row.optLong("durationMs",0);
                if(!VIDEO_ID.matcher(id).matches()||duration<=0||!seen.add(id))continue;
                found.add(new MusicCatalog.Song(id,row.optString("title"),row.optString("artist"),HOST+id,row.optString("art"),duration,row.optString("album"),null,""));
            }
        }
        if(cancelled||Thread.currentThread().isInterrupted())throw new IOException("Cancelled");
        begin();try{
            SearchExtractor extractor=ServiceList.YouTube.getSearchExtractor(query,Collections.singletonList("videos"),"");
            extractor.fetchPage();
            for(InfoItem entry:extractor.getInitialPage().getItems()){
                if(!(entry instanceof StreamInfoItem))continue;
                StreamInfoItem item=(StreamInfoItem)entry;String id=id(item.getUrl());
                if(id.isEmpty()||item.getDuration()<=0||!seen.add(id))continue;
                found.add(new MusicCatalog.Song(id,item.getName(),item.getUploaderName(),HOST+id,
                    "https://i.ytimg.com/vi/"+id+"/hqdefault.jpg",item.getDuration()*1000L));
                if(found.size()>=35)break;
            }
            return found;
        }catch(Exception|LinkageError error){if(found.isEmpty())throw error;return found;}finally{deadline.remove();}
    }
    public static String lyrics(String input){
        if(cancelled||!initialize())return "";
        try{
            JSONObject j=new JSONObject(input);String video=j.optString("id");
            String title=j.optString("title"),artist=j.optString("artist"),language=j.optString("language","auto");
            if(title.isEmpty()||title.length()>500||artist.length()>500)return "";
            String url=VIDEO_ID.matcher(video).matches()?HOST+video:"";
            return LyricsFinder.find(hostContext,title,artist,j.optString("album"),Math.max(0,j.optInt("duration")),url,language,j.optInt("source",0)).toString();
        }catch(Exception|LinkageError e){return failed("Lyrics",e);}
    }
    public static String startDiscovery(String input){try{if(cancelled||!initialize())return "";DiscoveryDispatcher d=dispatcher;return d==null?"":d.start(input);}catch(Exception|LinkageError e){return failed("Discovery start",e);}}
    public static String startExtensionRepository(String input){return cancelled?"":CatalogRepository.start(input);}
    public static String startExtensionHealth(String input){return cancelled?"":CatalogRepository.startProbe(input);}
    public static String pollExtensionRepository(String ignored){return CatalogRepository.poll();}
    public static String pollDiscovery(String ignored){DiscoveryDispatcher d=dispatcher;return d==null?"":d.poll();}
    public static String suggestDiscovery(String input){if(cancelled||!initialize())return "";DiscoveryDispatcher d=dispatcher;return d==null?"":d.suggest(input);}
    public static String pollSuggestions(String ignored){DiscoveryDispatcher d=dispatcher;return d==null?"":d.pollHints();}
    public static String search(String input){
        if(cancelled||!initialize()||input==null||input.trim().isEmpty()||input.length()>2048)return "";
        input=input.trim();
        boolean typedMore=input.startsWith("@more:");String typed=typedMore?input.substring(6):input;
        if(typed.startsWith("@cat:")||typed.startsWith("@browse:"))return typedSearch(typed,typedMore);
        SpotifyLink link=SpotifyLink.parse(input);
        if(link==null){
            // URLs and Spotify conversion preserve the existing validated paths.
            if(input.startsWith("https://")||input.startsWith("http://")){
                Uri uri=Uri.parse(input);List<String> path=uri.getPathSegments();
                if("https".equals(uri.getScheme())&&YOUTUBE_HOSTS.contains(uri.getHost())&&path.size()==2&&("browse".equals(path.get(0))||"channel".equals(path.get(0)))&&!InnerTubeCatalog.entityKind(path.get(1)).isEmpty())
                    return typedSearch("@browse:"+path.get(1),false);
                return youtubeSearch(input);
            }
            MusicSourceManager manager=discovery;
            if(manager==null)return youtubeSearch(input);
            boolean more=input.startsWith("@more:");String query=more?input.substring(6):input;
            try{return SearchFallback.ensureError(manager.search(query,more),"Discovery unavailable");}
            catch(Exception|LinkageError e){return failedJson("Discovery",e);}
        }
        try{
            JSONArray tracks=new JSONArray();
            if(link.isPlaylist()){
                MusicCatalog.ImportedPlaylist list=SpotifyConverter.playlist(link);
                for(MusicCatalog.Song song:list.songs)tracks.put(song.json());
                return new JSONObject().put("ok",true).put("tracks",tracks).put("name",list.name)
                    .put("partial",list.partial||list.skipped>0).put("scanned",list.scanned).put("skipped",list.skipped).toString();
            }
            tracks.put(SpotifyConverter.track(link).json());return reply(tracks,"");
        }catch(Exception|LinkageError e){failed("Spotify conversion",e);try{return new JSONObject().put("ok",false).put("tracks",new JSONArray()).put("error","Spotify public metadata or reliable YouTube match unavailable").toString();}catch(Exception ignored){return "";}}
    }
    private static void cancelSearchThread(Thread thread){cancelThread(thread);}
    /** Abort the in-flight HTTP call owned by one worker thread (rapid
     * skip / superseded prefetch) without touching other workers. */
    static void cancelThread(Thread thread){
        if(thread==null)return;okhttp3.Call call=calls.get(thread);if(call!=null)call.cancel();
        InnerTubeClient c=musicClient;if(c!=null)c.cancelThread(thread);CatalogExtensionClient.cancelThread(thread);
    }
    private static JSONArray fallbackHints(String query)throws Exception{
        if(cancelled||Thread.currentThread().isInterrupted())return new JSONArray();
        begin();try{JSONArray out=new JSONArray();Set<String> seen=new HashSet<>();
            for(String q:ServiceList.YouTube.getSuggestionExtractor().suggestionList(query)){
                if(out.length()>=8)break;if(q!=null&&!q.isEmpty()&&q.length()<=180&&!q.contains("\n")&&seen.add(q))out.put(q);
            }return out;
        }finally{deadline.remove();}
    }
    private static String typedSearch(String query,boolean more){
        return typedSearch(query,more,false);
    }
    /** Typed search tries BOTH providers (InnerTube explorer and
     * NewPipe) before returning empty; `flipped` retries in alternate
     * provider order. Errors from both providers are surfaced. */
    private static String typedSearch(String query,boolean more,boolean flipped){
        if(cancelled||Thread.currentThread().isInterrupted())return "";
        String previous; synchronized(typedProviders){previous=typedProviders.get(query);}
        MusicSourceManager m=discovery;boolean preferPipe=query.startsWith("@cat:videos:")||(m!=null&&m.preference()==2);
        java.util.List<String> order=SearchFallback.providerOrder(preferPipe,flipped,previous,more);
        String errors="";
        for(String provider:order){
            try{
                String raw=provider.equals("newpipe")?newPipeTextSearch(query,more):explorer==null?"":explorer.query(query,more);
                if(cancelled||Thread.currentThread().isInterrupted())return "";
                if(SearchFallback.hasRows(raw)){
                    synchronized(typedProviders){typedProviders.put(query,provider);while(typedProviders.size()>12)typedProviders.remove(typedProviders.keySet().iterator().next());}
                    return raw;
                }
                String label=provider.equals("newpipe")?"NewPipe":"InnerTube";
                String error=SearchFallback.errorOf(raw);
                errors=SearchFallback.combine(errors,error.isEmpty()?label+": no rows":error);
            }catch(Exception|LinkageError e){
                if(cancelled||Thread.currentThread().isInterrupted())return "";
                errors=SearchFallback.combine(errors,
                    SearchFallback.describe(provider.equals("newpipe")?"NewPipe":"InnerTube",e));
            }
        }
        return SearchFallback.emptyResult(SearchFallback.combine(errors,
            more?"Continuation unavailable; refresh to retry":"Catalog unavailable or no results"));
    }
    /** Beta16 embedded search resilience. The hosted fallback is gone
     * and must not come back; instead an empty embedded result retries
     * the other embedded routes before giving up:
     *  - plain query: manager (InnerTube+NewPipe, cooldown reset) ->
     *    direct youtubeSearch/NewPipe -> typed alternate (@cat:songs
     *    or @cat:videos, both providers) -> user catalog extensions.
     *  - typed query: both providers, then alternate provider order,
     *    then the alternate category (songs <-> videos).
     * A still-empty result carries the real provider errors. */
    private static String discoverySearch(String input,int mode,JSONArray extensions)throws Exception{
        configureDiscovery(Integer.toString(mode));
        if(input.startsWith("@refresh:@browse:")){
            input=input.substring(9);CatalogExplorer x=explorer;if(x!=null)x.invalidate(input);
            synchronized(typedProviders){typedProviders.remove(input);}
        }
        String raw=search(input);
        if(cancelled||Thread.currentThread().isInterrupted())return raw;
        if(SearchFallback.hasRows(raw)){
            return input.startsWith("@")?raw:CatalogExtensions.report(raw,extensions);
        }
        String errors=SearchFallback.errorOf(raw);
        boolean more=input.startsWith("@more:");
        if(input.startsWith("@")){
            if(more)return SearchFallback.ensureError(raw,"Continuation unavailable; refresh to retry");
            // Alternate provider order, then alternate typed category.
            String flipped=typedSearch(input,false,true);
            if(cancelled||Thread.currentThread().isInterrupted())return flipped;
            if(SearchFallback.hasRows(flipped))return flipped;
            errors=SearchFallback.combine(errors,SearchFallback.errorOf(flipped));
            String alternate=SearchFallback.typedCategoryAlternate(input);
            if(!alternate.isEmpty()){
                String alt=typedSearch(alternate,false,false);
                if(cancelled||Thread.currentThread().isInterrupted())return alt;
                if(SearchFallback.hasRows(alt))return alt;
                errors=SearchFallback.combine(errors,SearchFallback.errorOf(alt));
            }
            return SearchFallback.emptyResult(errors);
        }
        if(SpotifyLink.parse(input)!=null)
            return SearchFallback.ensureError(raw,"Spotify conversion unavailable");
        if(input.startsWith("https://")||input.startsWith("http://"))
            return SearchFallback.ensureError(raw,"Catalog unavailable or no results");
        // Plain query: direct NewPipe route bypasses the manager
        // session/cooldown entirely.
        String direct=youtubeSearch(input);
        if(cancelled||Thread.currentThread().isInterrupted())return direct;
        if(SearchFallback.hasRows(direct))return CatalogExtensions.report(direct,extensions);
        errors=SearchFallback.combine(errors,SearchFallback.errorOf(direct));
        // Typed alternate: different InnerTube filter + NewPipe filter.
        String typedQuery=SearchFallback.typedAlternate(input,mode);
        if(!typedQuery.isEmpty()){
            String typed=typedSearch(typedQuery,false,false);
            if(cancelled||Thread.currentThread().isInterrupted())return typed;
            if(SearchFallback.hasRows(typed))return CatalogExtensions.report(typed,extensions);
            errors=SearchFallback.combine(errors,SearchFallback.errorOf(typed));
        }
        String extended=CatalogExtensions.search(input,extensions,
            SearchFallback.emptyResult(errors));
        if(SearchFallback.hasRows(extended))
            return CatalogExtensions.report(extended,extensions);
        // Only user-enabled catalog extensions run as a fallback (Beta15).
        return CatalogExtensions.report(SearchFallback.emptyResult(errors),extensions);
    }
    // NewPipe discovery is serialized separately from stream resolution and caption retrieval.
    private static final Object SEARCH_LOCK=new Object();
    private static String newPipeTextSearch(String query,boolean more)throws Exception{
        synchronized(SEARCH_LOCK){
            if(cancelled||Thread.currentThread().isInterrupted())throw new IOException("Cancelled");
            begin();try{return scrollSearch(query,more);}finally{deadline.remove();}
        }
    }
    private static String youtubeSearch(String input){
        if(cancelled||!initialize()||input==null||input.trim().isEmpty()||input.length()>2048)return "";
        if(cancelled)return "";input=input.trim();String cacheKey="search:"+input;String cached=cached(cacheKey);if(cached!=null&&SearchFallback.hasRows(cached))return cached;
        begin();try{
            if(input.startsWith("@more:"))return newPipeTextSearch(input.substring(6),true);
            // Text search owns continuation state; direct URLs do not reset it.
            JSONArray found=new JSONArray();Set<String> seen=new HashSet<>();
            String video=id(input);
            Uri uri=Uri.parse(input);String list=uri.isHierarchical()&&"https".equals(uri.getScheme())?uri.getQueryParameter("list"):null;
            String host=uri.getHost();
            if("https".equals(uri.getScheme())&&host!=null&&YOUTUBE_HOSTS.contains(host)&&list!=null&&list.matches("[A-Za-z0-9_-]{10,100}")){
                PlaylistExtractor p=ServiceList.YouTube.getPlaylistExtractor("https://www.youtube.com/playlist?list="+list);
                p.fetchPage();ListExtractor.InfoItemsPage<StreamInfoItem> page=p.getInitialPage();
                boolean partial=false;
                for(int i=0;i<250&&page!=null&&found.length()<5000;i++){
                    append(page.getItems(),found,seen,5000,false);
                    if(page.getNextPage()==null)break;
                    if(found.length()>=5000||i==249){partial=true;break;}
                    try{page=p.getPage(page.getNextPage());}catch(Exception e){if(cancelled||found.length()==0)throw e;return new JSONObject().put("ok",true).put("tracks",found).put("name",clean(p.getName(),120)).put("partial",true).toString();}
                }
                if(partial)return new JSONObject().put("ok",true).put("tracks",found).put("name",clean(p.getName(),120)).put("partial",true).toString();
                if(found.length()==0)return SearchFallback.emptyResult("NewPipe: playlist returned no rows");
                return remember(cacheKey,reply(found,p.getName()),found.length());
            }
            if(!video.isEmpty()){
                StreamInfo info=StreamInfo.getInfo(ServiceList.YouTube,HOST+video);
                JSONObject t=track(video,info.getName(),info.getUploaderName());if(t!=null)found.put(t);
            }else{
                if(input.startsWith("https://")||input.startsWith("http://"))
                    return SearchFallback.emptyResult("Unsupported catalog URL");
                return SearchFallback.ensureError(newPipeTextSearch(input,false),"NewPipe: no rows");
            }
            if(found.length()==0)return SearchFallback.emptyResult("NewPipe: video returned no rows");
            return remember(cacheKey,reply(found,""),found.length());
        }catch(Exception|LinkageError e){
            if(cancelled||Thread.currentThread().isInterrupted())return "";
            return failedJson("NewPipe",e);
        }finally{deadline.remove();}
    }
    private static String fold(String s){return java.text.Normalizer.normalize(s==null?"":s,java.text.Normalizer.Form.NFKC).toLowerCase(Locale.ROOT);}
    private static int script(String s){int[] c=new int[5];for(int cp:s.codePoints().toArray()){Character.UnicodeScript u=Character.UnicodeScript.of(cp);if(u==Character.UnicodeScript.HIRAGANA||u==Character.UnicodeScript.KATAKANA)c[1]+=3;else if(u==Character.UnicodeScript.HAN)c[1]++;else if(u==Character.UnicodeScript.HANGUL)c[2]+=3;else if(u==Character.UnicodeScript.DEVANAGARI||u==Character.UnicodeScript.BENGALI)c[3]+=3;else if(u==Character.UnicodeScript.LATIN)c[0]++;else if(u==Character.UnicodeScript.ARABIC||u==Character.UnicodeScript.CYRILLIC)c[4]+=3;}int best=0;for(int i=1;i<c.length;i++)if(c[i]>c[best])best=i;return c[best]==0?-1:best;}
    private static JSONArray rankedRelated(StreamInfo info,JSONArray items){String title=fold(info.getName()),artist=fold(info.getUploaderName());List<JSONObject> candidates=new ArrayList<>();for(int i=0;i<items.length();i++){JSONObject s=items.optJSONObject(i);if(s!=null)candidates.add(s);}
        candidates.sort((a,b)->Double.compare(relevance(title,artist,b),relevance(title,artist,a)));JSONArray sorted=new JSONArray();for(JSONObject s:candidates)sorted.put(s);return sorted;}
    private static double relevance(String title,String artist,JSONObject song){String t=fold(song.optString("title")),a=fold(song.optString("artist"));double score=artist.equals(a)?8:0;int left=script(title+" "+artist),right=script(t+" "+a);if(left>=0&&right>=0)score+=left==right?3:-7;
        for(String g:new String[]{"rock","metal","jazz","lofi","acoustic","classical","remix","live","instrumental","nightcore","rap","pop","hardstyle","dubstep"})if(t.contains(g))score+=title.contains(g)?3:-2;if(t.equals(title))score-=12;return score;}
    public static String related(String video){
        if(cancelled||!initialize()||video==null||!VIDEO_ID.matcher(video).matches())return "";
        if(cancelled)return "";MusicSourceManager manager=discovery;
        String key="music-radio:"+(manager==null?0:manager.preference())+":"+video;String cached=cached(key);if(cached!=null)return cached;
        if(manager!=null){
            JSONArray radio=manager.radio(video);
            if(radio.length()>0)try{return remember(key,reply(radio,""),radio.length());}catch(Exception ignored){}
        }
        begin();try{
            String fallback=cached("related:"+video);if(fallback!=null)return fallback;
            StreamInfo info=StreamInfo.getInfo(ServiceList.YouTube,HOST+video);
            JSONArray found=new JSONArray();Set<String> seen=new HashSet<>();seen.add(video);
            append(info.getRelatedItems(),found,seen,24,true);found=rankedRelated(info,found);return remember(key,reply(found,""),found.length());
        }catch(Exception|LinkageError e){return failed("Related",e);}finally{deadline.remove();}
    }
    private static volatile int playbackQuality;
    static void quality(int value){playbackQuality=Math.max(0,Math.min(3,value));}
    public static synchronized String resolve(String video){return resolve(video,-1);}
    /** modeOverride >= 0 ranks candidates at that quality instead of the
     * user's setting (temporary quality drop during recovery); the
     * setting itself is unchanged. Synchronized: NewPipe extraction is
     * serialized, callers dedupe via the stream cache in AsyncPlayback. */
    static synchronized String resolve(String video,int modeOverride){
        if(cancelled||!initialize()||video==null||!VIDEO_ID.matcher(video).matches())
            return resolveError("Audio unavailable (engine closed or invalid id)");
        begin();try{
            StreamInfo info=StreamInfo.getInfo(ServiceList.YouTube,HOST+video);
            // StreamInfo already contains related items: reuse metadata instead of a second fetch.
            try{JSONArray related=new JSONArray();Set<String> known=new HashSet<>();known.add(video);
                append(info.getRelatedItems(),related,known,24,true);related=rankedRelated(info,related);remember("related:"+video,reply(related,""),related.length());
            }catch(Exception ignored){}
            List<AudioStream> streams=info.getAudioStreams();
            if(streams==null||streams.isEmpty())
                return resolveError("Audio: no streams returned by provider");
            final int mode=modeOverride<0?playbackQuality:StreamReliability.clampQuality(modeOverride);
            List<StreamCandidatePolicy.Candidate> candidates=new ArrayList<>();
            for(AudioStream stream:streams){
                if(stream==null)continue;
                String url=stream.getContent(),format=stream.getFormat()==null?"":stream.getFormat().name();
                candidates.add(new StreamCandidatePolicy.Candidate(url,format,trackRank(stream),score(stream,mode)));
            }
            JSONArray urls=new JSONArray();
            for(String url:StreamCandidatePolicy.select(candidates,System.currentTimeMillis()))urls.put(url);
            return new JSONObject().put("urls",urls).toString();
        }catch(Exception|LinkageError e){
            failed("Audio",e);
            // Beta15: surface the real provider error instead of a
            // bare empty reply the UI can only show as generic failure.
            return resolveError(SearchFallback.describe("Audio",e));
        }finally{deadline.remove();}
    }
    private static String resolveError(String error){
        try{return new JSONObject().put("urls",new JSONArray())
            .put("error",error==null?"Audio unavailable":error).toString();}
        catch(Exception ignored){return "";}
    }
    private static int trackRank(AudioStream s){
        AudioTrackType t=s.getAudioTrackType();
        if(t==AudioTrackType.ORIGINAL)return 3;
        if(t==null)return 2;
        return t==AudioTrackType.SECONDARY?1:0;
    }
    private static int score(AudioStream s,int mode){
        String f=s.getFormat()==null?"":s.getFormat().name().toLowerCase(Locale.ROOT);
        // Prefer AAC/MP4 compatibility for Android's built-in MediaPlayer.
        return AudioTuning.quality(s.getAverageBitrate(),mode,f.contains("m4a")||f.contains("aac"));
    }
    public static synchronized void close(){
        ready=false;cancel();DiscoveryDispatcher dd=dispatcher;dispatcher=null;if(dd!=null)dd.close();explorer=null;MusicSourceManager manager=discovery;discovery=null;if(manager!=null)manager.close();InnerTubeClient music=musicClient;musicClient=null;if(music!=null)music.close();EmbeddedDownloads d=downloads;downloads=null;if(d!=null)d.close();LyricsFinder.close();synchronized(catalogCache){catalogCache.clear();catalogCacheBytes=0;}synchronized(pipeSessions){pipeSessions.clear();}synchronized(typedProviders){typedProviders.clear();}AsyncPlayback a=audio;audio=null;if(a!=null)a.close();hostContext=null;
        if(http!=null){http.dispatcher().cancelAll();http.connectionPool().evictAll();http.dispatcher().executorService().shutdown();http=null;}
    }
}
