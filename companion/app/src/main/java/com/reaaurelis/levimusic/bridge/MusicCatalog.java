package com.reaaurelis.levimusic.bridge;

import android.util.Log;
import org.json.JSONArray;
import org.json.JSONObject;
import org.schabi.newpipe.extractor.NewPipe;
import org.schabi.newpipe.extractor.ServiceList;
import org.schabi.newpipe.extractor.downloader.Downloader;
import org.schabi.newpipe.extractor.downloader.Request;
import org.schabi.newpipe.extractor.downloader.Response;
import org.schabi.newpipe.extractor.search.SearchExtractor;
import org.schabi.newpipe.extractor.playlist.PlaylistExtractor;
import org.schabi.newpipe.extractor.ListExtractor;
import org.schabi.newpipe.extractor.stream.StreamInfo;
import org.schabi.newpipe.extractor.stream.StreamInfoItem;
import org.schabi.newpipe.extractor.stream.AudioStream;
import org.schabi.newpipe.extractor.InfoItem;

import okhttp3.OkHttpClient;
import okhttp3.RequestBody;
import okhttp3.MediaType;

import java.io.IOException;
import java.util.ArrayList;
import java.util.List;
import java.util.LinkedHashMap;
import java.util.Map;
import java.util.concurrent.TimeUnit;

public final class MusicCatalog {
    private static final String TAG="LeviMusicCatalog";
    private static boolean initialized=false;
    private static final Object INIT_LOCK=new Object();
    private static final ArrayList<Song> RESULTS=new ArrayList<>();
    private static final ArrayList<Song> PLAY_QUEUE=new ArrayList<>();
    private static final ArrayList<Song> PLAYLIST_SOURCE=new ArrayList<>();
    private static boolean playlistQueueMode=false;
    private static boolean shuffle=false;
    private static final java.util.HashSet<String> REJECTED=new java.util.HashSet<>();
    private static final OkHttpClient CLIENT=new OkHttpClient.Builder()
            .connectTimeout(12,TimeUnit.SECONDS)
            .readTimeout(18,TimeUnit.SECONDS)
            .followRedirects(true)
            .retryOnConnectionFailure(true)
            .build();

    private static final Object SEARCH_LOCK=new Object();
    private static SearchExtractor searchExtractor;
    private static volatile org.schabi.newpipe.extractor.Page searchNext;
    private static volatile String searchQuery="";
    private static final ArrayList<Song> searchSnapshot=new ArrayList<>();
    private static final java.util.HashSet<String> searchSeen=new java.util.HashSet<>();
    public static boolean hasMore(String query){return searchQuery.equals(query)&&searchNext!=null;}
    private static List<Song> searchBatch(String query,boolean more)throws Exception{
        synchronized(SEARCH_LOCK){
            if(!more){initialize();searchQuery=query;searchSnapshot.clear();searchSeen.clear();searchNext=null;searchExtractor=ServiceList.YouTube.getSearchExtractor(query,List.of("videos"),"");searchExtractor.fetchPage();}
            else if(!searchQuery.equals(query)||searchExtractor==null||searchNext==null)return List.of();
            ListExtractor.InfoItemsPage<InfoItem> page=more?searchExtractor.getPage(searchNext):searchExtractor.getInitialPage();
            for(InfoItem item:page.getItems()){
                if(!(item instanceof StreamInfoItem))continue;
                StreamInfoItem stream=(StreamInfoItem)item;String url=stream.getUrl(),id=idFromUrl(url==null?"":url);
                if(id.isEmpty()||!searchSeen.add(id))continue;
                String art=stream.getThumbnails()!=null&&!stream.getThumbnails().isEmpty()?stream.getThumbnails().get(stream.getThumbnails().size()-1).getUrl():"https://i.ytimg.com/vi/"+id+"/hqdefault.jpg";
                searchSnapshot.add(new Song(id,stream.getName(),stream.getUploaderName(),url,art,Math.max(0,stream.getDuration())*1000L));
                if(searchSnapshot.size()>=5000)break;
            }
            searchNext=page.getNextPage();
            if(searchSnapshot.size()>=5000||page.getItems().isEmpty())searchNext=null;
            return new ArrayList<>(searchSnapshot);
        }
    }
    private MusicCatalog(){}

    public static final class Song {
        public final String id,title,artist,url,art,album,isrc,spotifyId;
        public final long durationMs;
        public Song(String id,String title,String artist,String url,String art,long durationMs){
            this(id,title,artist,url,art,durationMs,"",null);
        }
        public Song(String id,String title,String artist,String url,String art,long durationMs,String album,String isrc){
            this(id,title,artist,url,art,durationMs,album,isrc,SpotifyLink.isTrackKey(id)?id.substring(8):"");
        }
        public Song(String id,String title,String artist,String url,String art,long durationMs,String album,String isrc,String spotifyId){
            this.id=id;this.title=title;this.artist=artist;
            this.url=url;this.art=art;this.durationMs=durationMs;this.album=album==null?"":album;this.isrc=isrc;this.spotifyId=spotifyId!=null&&spotifyId.matches("[A-Za-z0-9]{22}")?spotifyId:"";
        }
        JSONObject json(){
            JSONObject x=new JSONObject();
            try{
                x.put("id",id).put("title",title).put("artist",artist)
                 .put("durationMs",durationMs).put("art",art).put("provider",LocalStorage.isId(id)?"Local Storage":SpotifyLink.isTrackKey(id)?"Spotify":"YouTube").put("album",album).put("isrc",isrc==null?"":isrc).put("spotifyId",spotifyId);
            } catch(Exception ignored){}
            return x;
        }
    }

    private static void initialize() {
        if(initialized)return;
        synchronized(INIT_LOCK) {
            if(initialized)return;
            NewPipe.init(new Downloader(){
                @Override public Response execute(Request r) throws IOException {
                    okhttp3.Request.Builder b=new okhttp3.Request.Builder().url(r.url());
                    for(Map.Entry<String,List<String>> h:r.headers().entrySet()) {
                        for(String val:h.getValue())b.addHeader(h.getKey(),val);
                    }
                    if(r.headers().get("User-Agent")==null && r.headers().get("user-agent")==null) {
                        b.header("User-Agent","Mozilla/5.0 (Linux; Android 16) AppleWebKit/537.36 Chrome/131.0.0.0 Mobile Safari/537.36");
                    }
                    String method=r.httpMethod();
                    byte[] bytes=r.dataToSend();
                    RequestBody body=("POST".equals(method)||"PUT".equals(method))
                            ?RequestBody.create(bytes==null?new byte[0]:bytes,(MediaType)null):null;
                    b.method(method,body);
                    try(okhttp3.Response res=CLIENT.newCall(b.build()).execute()){
                        String data=res.body()==null?"":res.body().string();
                        return new Response(res.code(),res.message(),res.headers().toMultimap(),
                                data,res.request().url().toString());
                    }
                }
            });
            initialized=true;
        }
    }

    public static final class ImportedPlaylist {
        public final String name;
        public final List<Song> songs;
        public final int scanned,skipped;public final boolean partial;
        ImportedPlaylist(String name,List<Song> songs){this(name,songs,songs.size(),0,false);}
        ImportedPlaylist(String name,List<Song> songs,int scanned,int skipped,boolean partial){this.name=name;this.songs=songs;this.scanned=scanned;this.skipped=skipped;this.partial=partial;}
        String summary(){return skipped>0||partial?" ("+songs.size()+"/"+scanned+" matched; "+skipped+" skipped"+(partial?"; public list may be incomplete":"")+")":"";}
    }
    public static ImportedPlaylist importPublicPlaylist(String link) throws Exception {
        if(link==null||link.length()>2048)throw new IllegalArgumentException("Invalid playlist URL");
        SpotifyLink spotify=SpotifyLink.parse(link);
        if(spotify!=null){if(!spotify.isPlaylist())throw new IllegalArgumentException("Spotify playlist URL required");return SpotifyConverter.playlist(spotify);}
        android.net.Uri uri=android.net.Uri.parse(link);
        String host=uri.getHost(),list=uri.getQueryParameter("list");
        if(host==null||!(host.equals("music.youtube.com")||host.equals("www.youtube.com")||
            host.equals("youtube.com")||host.equals("m.youtube.com"))||
            list==null||!list.matches("[A-Za-z0-9_-]{10,100}"))
            throw new IllegalArgumentException("Use a public YouTube or YouTube Music playlist URL");
        String canonical="https://www.youtube.com/playlist?list="+list;
        Exception primaryFailure=null;
        try {
            initialize();
            PlaylistExtractor extractor=ServiceList.YouTube.getPlaylistExtractor(canonical);
            extractor.fetchPage();
            String name=extractor.getName();
            List<Song> songs=new ArrayList<>();
            java.util.HashSet<String> ids=new java.util.HashSet<>();
            ListExtractor.InfoItemsPage<StreamInfoItem> page=extractor.getInitialPage();
            for(int pages=0;page!=null&&pages<250&&songs.size()<5000;pages++){
                for(StreamInfoItem stream:page.getItems()){
                    String id=idFromUrl(stream.getUrl());
                    if(id.isEmpty()||!ids.add(id))continue;
                    String art="";
                    if(stream.getThumbnails()!=null&&!stream.getThumbnails().isEmpty())
                        art=stream.getThumbnails().get(stream.getThumbnails().size()-1).getUrl();
                    if(art.isEmpty())art="https://i.ytimg.com/vi/"+id+"/hqdefault.jpg";
                    songs.add(new Song(id,stream.getName(),stream.getUploaderName(),
                        "https://www.youtube.com/watch?v="+id,art,
                        Math.max(0,stream.getDuration())*1000L));
                    if(songs.size()>=5000)break;
                }
                page=page.getNextPage()==null?null:extractor.getPage(page.getNextPage());
            }
            if(!songs.isEmpty())return new ImportedPlaylist(name,songs);
        }catch(Exception error){primaryFailure=error;}
        try {
            String endpoint="https://aurelis-symphony.go.altare.global/api/v1/playlists/import?url="+
                java.net.URLEncoder.encode(canonical,"UTF-8");
            try(okhttp3.Response response=CLIENT.newCall(new okhttp3.Request.Builder().url(endpoint).build()).execute()){
                if(!response.isSuccessful()||response.body()==null)throw new IOException("Aurelis playlist service unavailable");
                String body=response.body().string();
                if(body.length()>4_000_000)throw new IOException("Playlist response too large");
                JSONObject root=new JSONObject(body);
                JSONObject info=root.optJSONObject("playlist");
                org.json.JSONArray entries=root.optJSONArray("tracks");
                if(entries==null)throw new IOException("Playlist response has no tracks");
                String name=info==null?"":info.optString("title");
                if(name.isEmpty())name="YouTube "+list;
                List<Song> songs=new ArrayList<>();
                java.util.HashSet<String> ids=new java.util.HashSet<>();
                for(int i=0;i<Math.min(entries.length(),5000);i++){
                    JSONObject item=entries.optJSONObject(i);
                    if(item==null)continue;
                    String id=item.optString("id");
                    if(!id.matches("[A-Za-z0-9_-]{11}"))id=idFromUrl(item.optString("url"));
                    if(!id.matches("[A-Za-z0-9_-]{11}")||!ids.add(id))continue;
                    String title=item.optString("title",item.optString("name",id));
                    String artist=item.optString("artist",item.optString("author",item.optString("uploader","YouTube")));
                    String art=item.optString("artwork",item.optString("thumbnail",item.optString("art","")));
                    if(art.isEmpty())art="https://i.ytimg.com/vi/"+id+"/hqdefault.jpg";
                    long duration=item.optLong("duration",0);
                    songs.add(new Song(id,title,artist,"https://www.youtube.com/watch?v="+id,art,
                        Math.max(0,duration)*1000L));
                }
                if(songs.isEmpty())throw new IOException("Aurelis returned no playable tracks");
                return new ImportedPlaylist(name,songs);
            }
        }catch(Exception fallback){
            if(primaryFailure!=null)fallback.addSuppressed(primaryFailure);
            throw fallback;
        }
    }

    public static synchronized Song find(String id){
        if(id==null||id.isEmpty())return null;
        if(LocalStorage.isId(id))return LocalStorage.find(id);
        for(Song x:RESULTS)if(x.id.equals(id))return x;
        for(Song x:PLAY_QUEUE)if(x.id.equals(id))return x;
        return null;
    }
    public static synchronized Song neighbor(String id,int direction){return neighbor(id,direction,playlistQueueMode);}
    public static synchronized Song neighbor(String id,int direction,boolean wrap){
        ArrayList<Song> queue=PLAY_QUEUE.isEmpty()?RESULTS:PLAY_QUEUE;
        int at=-1;
        for(int i=0;i<queue.size();i++)if(queue.get(i).id.equals(id)){at=i;break;}
        if(queue.isEmpty())return null;
        if(at<0)return direction>=0?queue.get(0):queue.get(queue.size()-1);
        if(direction>0 && at==queue.size()-1 && !wrap)return null;
        if(direction<0 && at==0 && !wrap)return null;
        if(queue.size()==1 && !wrap)return null;
        return queue.get((at+direction+queue.size())%queue.size());
    }
    public static synchronized boolean isPlaylistQueue(){return playlistQueueMode;}
    public static synchronized boolean isShuffle(){return shuffle;}
    public static synchronized boolean setShuffle(boolean value,String currentId){
        if(!playlistQueueMode)return false;
        shuffle=value;
        PLAY_QUEUE.clear();PLAY_QUEUE.addAll(PLAYLIST_SOURCE);
        if(value&&PLAY_QUEUE.size()>1){
            Song current=null;
            for(Song item:PLAY_QUEUE)if(item.id.equals(currentId)){current=item;break;}
            if(current!=null)PLAY_QUEUE.remove(current);
            java.util.Collections.shuffle(PLAY_QUEUE,new java.util.Random(System.nanoTime()));
            if(current!=null)PLAY_QUEUE.add(0,current);
        }
        return true;
    }
    /** Add an individually recommended track without losing search or playlist data. */
    public static synchronized void appendRecommendation(Song song){
        if(song==null||playlistQueueMode)return;
        if(PLAY_QUEUE.isEmpty())PLAY_QUEUE.addAll(RESULTS);
        for(Song existing:PLAY_QUEUE)if(song.id.equals(existing.id))return;
        if(PLAY_QUEUE.size()>=5000)PLAY_QUEUE.remove(0);
        PLAY_QUEUE.add(song);
    }
    static synchronized void restoreQueue(List<Song> ordered,List<Song> original,boolean playlist,boolean shuffled){
        PLAY_QUEUE.clear();PLAYLIST_SOURCE.clear();REJECTED.clear();
        PLAY_QUEUE.addAll(ordered);playlistQueueMode=playlist;shuffle=playlist&&shuffled;
        if(playlist)PLAYLIST_SOURCE.addAll(original.isEmpty()?ordered:original);
    }
    static synchronized List<Song> originalPlaylistSnapshot(){return new ArrayList<>(PLAYLIST_SOURCE);}
    public static synchronized List<Song> queueSnapshot(){
        return new ArrayList<>(PLAY_QUEUE.isEmpty()?RESULTS:PLAY_QUEUE);
    }
    public static synchronized void activatePlaylistQueue(List<Song> tracks){
        playlistQueueMode=true;
        PLAY_QUEUE.clear();PLAYLIST_SOURCE.clear();shuffle=false;
        REJECTED.clear();
        if(tracks!=null){PLAY_QUEUE.addAll(tracks);PLAYLIST_SOURCE.addAll(tracks);}
    }
    /** Start a fresh radio from the SELECTED search item, not the next search result. */
    public static synchronized void activateSearchQueue(Song seed){
        playlistQueueMode=false;
        PLAY_QUEUE.clear();PLAYLIST_SOURCE.clear();shuffle=false;
        REJECTED.clear();
        if(seed!=null)PLAY_QUEUE.add(seed);
    }
    public static synchronized void activateSearchQueue(){activateSearchQueue(null);}

    public static synchronized int upcomingCount(String currentId){
        int index=-1;
        for(int i=0;i<PLAY_QUEUE.size();i++)if(PLAY_QUEUE.get(i).id.equals(currentId)){index=i;break;}
        return index>=0?Math.max(0,PLAY_QUEUE.size()-index-1):0;
    }
    public static synchronized List<String> excludedIds(List<String> recentlyPlayed){
        java.util.LinkedHashSet<String> ids=new java.util.LinkedHashSet<>(REJECTED);
        if(recentlyPlayed!=null)ids.addAll(recentlyPlayed);
        for(Song item:PLAY_QUEUE)ids.add(item.id);
        return new ArrayList<>(ids);
    }
    public static synchronized boolean enqueue(Song song){
        if(song==null)return false;
        for(Song x:PLAY_QUEUE)if(x.id.equals(song.id))return false;
        if(PLAY_QUEUE.size()>=5000)return false;
        PLAY_QUEUE.add(song);if(playlistQueueMode)PLAYLIST_SOURCE.add(song);
        REJECTED.remove(song.id);
        return true;
    }
    // Edit the active order relative to the currently playing song; do not mutate a saved playlist.
    public static synchronized boolean editQueue(String operation,String id,String currentId,String before){
        Song current=find(currentId), selected=find(id);
        if(current==null)return false;
        int at=-1;for(int i=0;i<PLAY_QUEUE.size();i++)if(PLAY_QUEUE.get(i).id.equals(currentId)){at=i;break;}
        ArrayList<Song> next=new ArrayList<>();next.add(current);
        if(at>=0)for(int i=1;i<(playlistQueueMode?PLAY_QUEUE.size():PLAY_QUEUE.size()-at);i++)next.add(PLAY_QUEUE.get((at+i)%PLAY_QUEUE.size()));
        if(operation.equals("clear")){next.subList(1,next.size()).clear();}
        else {
            if(selected==null||id.equals(currentId))return false;
            if(operation.equals("next")&&next.size()>=5000&&next.stream().noneMatch(s->s.id.equals(id)))return false;
            int old=-1;for(int i=1;i<next.size();i++)if(next.get(i).id.equals(id)){old=i;break;}
            if(!operation.equals("next")&&old<0)return false;
            if(operation.equals("up")&&old<=1||operation.equals("down")&&old>=next.size()-1)return false;
            if(operation.equals("move")&&(before.equals(currentId)||before.equals(id)||next.stream().noneMatch(s->s.id.equals(before))))return false;
            if(old>=0)next.remove(old);
            int dest=operation.equals("next")?1:operation.equals("up")?old-1:operation.equals("down")?old+1:-1;
            if(operation.equals("move"))for(int i=1;i<next.size();i++)if(next.get(i).id.equals(before)){dest=i;break;}
            if(dest<1||dest>next.size())return false;next.add(dest,selected);
        }
        PLAY_QUEUE.clear();PLAY_QUEUE.addAll(next);
        PLAYLIST_SOURCE.clear();PLAYLIST_SOURCE.addAll(next);
        // A user-edited queue is explicit, not a generated radio.
        playlistQueueMode=true;shuffle=false;REJECTED.remove(id);return true;
    }
    public static synchronized boolean removeUpcoming(String id,String currentId){
        if(id==null||id.equals(currentId))return false;
        for(int i=0;i<PLAY_QUEUE.size();i++)if(id.equals(PLAY_QUEUE.get(i).id)){
            PLAY_QUEUE.remove(i);PLAYLIST_SOURCE.removeIf(s->s.id.equals(id));
            REJECTED.add(id);
            return true;
        }
        return false;
    }
    public static synchronized JSONObject queueJson(String currentId){
        JSONObject out=new JSONObject();
        JSONArray items=new JSONArray();
        int index=-1;
        for(int i=0;i<PLAY_QUEUE.size();i++)if(PLAY_QUEUE.get(i).id.equals(currentId)){index=i;break;}
        if(index<0 && currentId!=null && !currentId.isEmpty()){
            Song now=find(currentId);
            if(now!=null)items.put(now.json());
        }else if(index>=0){
            int visible=playlistQueueMode?PLAY_QUEUE.size():PLAY_QUEUE.size()-index;
            for(int offset=0;offset<visible;offset++){
                int at=playlistQueueMode?(index+offset)%PLAY_QUEUE.size():index+offset;
                if(at>=PLAY_QUEUE.size())break;
                items.put(PLAY_QUEUE.get(at).json());
            }
        }
        try {
            out.put("success",true).put("tracks",items).put("count",items.length())
               .put("mode",playlistQueueMode?"playlist":"radio")
               .put("shuffle",shuffle)
               .put("currentId",currentId==null?"":currentId)
               .put("editable",true);
        }catch(Exception ignored){}
        return out;
    }


    public static List<Song> search(String keyword) throws Exception {
        if(keyword==null||keyword.trim().isEmpty())return List.of();
        String input=keyword.trim();
        if(input.startsWith("@more:")){String query=input.substring(6);if(!hasMore(query))return List.of();List<Song> next=searchBatch(query,true);if(!next.isEmpty())synchronized(MusicCatalog.class){RESULTS.clear();RESULTS.addAll(next);}return next;}
        synchronized(SEARCH_LOCK){searchNext=null;searchQuery="";}
        SpotifyLink spotify=SpotifyLink.parse(input);
        if(spotify!=null||input.startsWith("spotify:")||input.startsWith("https://open.spotify.com/")){
            if(spotify==null)throw new IllegalArgumentException("Use a public Spotify track or playlist URL");
            List<Song> items=spotify.isPlaylist()?SpotifyConverter.playlist(spotify).songs:List.of(SpotifyConverter.track(spotify));
            synchronized(MusicCatalog.class){RESULTS.clear();RESULTS.addAll(items);}
            return items;
        }
        initialize();
        android.net.Uri direct=android.net.Uri.parse(input);
        String host=direct.getHost();
        boolean youtube=host!=null&&(host.equals("youtu.be")||host.equals("www.youtube.com")||
                host.equals("youtube.com")||host.equals("m.youtube.com")||host.equals("music.youtube.com"));
        List<Song> found=new ArrayList<>();
        if(youtube&&direct.getQueryParameter("list")!=null){
            found.addAll(importPublicPlaylist(input).songs);
        }else if(youtube&&!idFromUrl(input).isEmpty()){
            StreamInfo info=StreamInfo.getInfo(ServiceList.YouTube,
                    "https://www.youtube.com/watch?v="+idFromUrl(input));
            String id=idFromUrl(info.getUrl());
            if(id.isEmpty())id=idFromUrl(input);
            String art="";
            if(info.getThumbnails()!=null&&!info.getThumbnails().isEmpty())
                art=info.getThumbnails().get(info.getThumbnails().size()-1).getUrl();
            if(art.isEmpty())art="https://i.ytimg.com/vi/"+id+"/hqdefault.jpg";
            found.add(new Song(id,info.getName(),info.getUploaderName(),
                    "https://www.youtube.com/watch?v="+id,art,
                    Math.max(0,info.getDuration())*1000L));
        }else{
        found.addAll(searchBatch(input,false));
        }
        synchronized(MusicCatalog.class){
            RESULTS.clear();
            RESULTS.addAll(found);
            // Keep the active playlist queue unchanged while the user searches.
        }
        return found;
    }

    /** Does not mutate the active search or queue; safe for playlist conversion. */
    static List<Song> searchCandidates(String input) throws Exception {
        initialize();List<Song> found=new ArrayList<>();
        SearchExtractor extractor=ServiceList.YouTube.getSearchExtractor(
                input,List.of("videos"),"");
        extractor.fetchPage();
        for(InfoItem item:extractor.getInitialPage().getItems()) {
            if(!(item instanceof StreamInfoItem))continue;
            StreamInfoItem stream=(StreamInfoItem)item;
            String url=stream.getUrl();
            if(url==null||!url.startsWith("https://"))continue;
            String id=idFromUrl(url);
            if(id.isEmpty())continue;
            String art="";
            if(stream.getThumbnails()!=null&&!stream.getThumbnails().isEmpty())
                art=stream.getThumbnails().get(stream.getThumbnails().size()-1).getUrl();
            if(art.isEmpty())art="https://i.ytimg.com/vi/"+id+"/hqdefault.jpg";
            found.add(new Song(id,stream.getName(),stream.getUploaderName(),url,art,
                    Math.max(0,stream.getDuration())*1000L));
            if(found.size()>=25)break;
        }
        return found;
    }
    public static JSONObject queueJson(){return queueJson("");}
    public static String idFromUrl(String url){
        if(url==null)return "";
        int at=url.indexOf("v=");
        if(at>=0){
            String piece=url.substring(at+2).split("[&#?]")[0];
            return piece.matches("[A-Za-z0-9_-]{11}")?piece:"";
        }
        int atShort=url.indexOf("youtu.be/");
        if(atShort>=0){
            String piece=url.substring(atShort+9).split("[&#?/]")[0];
            if(piece.matches("[A-Za-z0-9_-]{11}"))return piece;
        }
        for(String marker:new String[]{"/shorts/","/live/","/embed/"}){
            int pos=url.indexOf(marker);
            if(pos>=0){
                String piece=url.substring(pos+marker.length()).split("[&#?/]",2)[0];
                if(piece.matches("[A-Za-z0-9_-]{11}"))return piece;
            }
        }
        return "";
    }

    public static JSONObject searchJson(String query) {
        JSONObject reply=new JSONObject();
        try{
            List<Song> data=search(query);
            JSONArray items=new JSONArray();
            for(Song s:data)items.put(s.json());
            reply.put("success",true).put("tracks",items)
                 .put("source",SpotifyLink.parse(query)!=null?"Spotify → YouTube":"YouTube via NewPipeExtractor")
                 .put("count",items.length()).put("hasMore",hasMore(query.startsWith("@more:")?query.substring(6):query));
        } catch(Exception e){
            Log.w(TAG,"Search failed",e);
            try{reply.put("success",false).put("error",e.getMessage()==null?"Search unavailable":e.getMessage()).put("tracks",new JSONArray());}
            catch(Exception ignored){}
        }
        return reply;
    }


    /**
     * Related-track discovery is best-effort: NewPipeExtractor can stop working
     * when the upstream service changes. This never bypasses a provider quota.
     */
    public static List<Song> recommendMany(Song previous,List<String> recentlyPlayed,int requested) throws Exception {
        if(previous==null || requested<1)return List.of();
        int target=Math.min(requested,8);
        if(SpotifyLink.isTrackKey(previous.id)){
            previous=SpotifyConverter.match(previous);
        }
        initialize();
        java.util.Set<String> seen=new java.util.LinkedHashSet<>();
        if(recentlyPlayed!=null)seen.addAll(recentlyPlayed);
        seen.add(previous.id);
        List<Song> found=new ArrayList<>();
        try{
            StreamInfo info=StreamInfo.getInfo(ServiceList.YouTube,previous.url);
            appendRelated(info.getRelatedItems(),seen,found,36);
        }catch(Exception error){Log.i(TAG,"YouTube related items unavailable",error);}
        if(found.size()<target){
            String query=((previous.artist==null?"":previous.artist)+" "+(previous.title==null?"":previous.title)+" music").trim();
            try{
                SearchExtractor extractor=ServiceList.YouTube.getSearchExtractor(query,List.of("videos"),"");
                extractor.fetchPage();
                appendRelated(extractor.getInitialPage().getItems(),seen,found,36);
            }catch(Exception error){Log.w(TAG,"Fallback recommendations unavailable",error);}
        }
        final Song seed=previous;
        // Keep related-source ranking as a signal, then avoid obvious recording repeats and abrupt script/genre shifts.
        found.sort((a,b)->Double.compare(relevance(seed,b),relevance(seed,a)));
        List<Song> ranked=new ArrayList<>();java.util.Map<String,Integer> artists=new java.util.HashMap<>();TrackIdentity.Index identities=new TrackIdentity.Index();identities.add(seed.json());
        while(ranked.size()<target&&!found.isEmpty()){
            int best=-1;double score=-Double.MAX_VALUE;
            for(int i=0;i<found.size();i++){Song s=found.get(i);if(identities.contains(s.json()))continue;double value=relevance(seed,s)-artists.getOrDefault(folded(s.artist),0)*2.0;
                if(value>score){score=value;best=i;}}
            if(best<0)break;Song next=found.remove(best);identities.add(next.json());ranked.add(next);artists.merge(folded(next.artist),1,Integer::sum);
        }return ranked;
    }
    private static String folded(String v){
        return java.text.Normalizer.normalize(v==null?"":v,java.text.Normalizer.Form.NFKC)
            .toLowerCase(java.util.Locale.ROOT).replaceAll("[^\\p{L}\\p{N}]+"," ").trim();
    }
    private static int script(String v){
        int[] counts=new int[5];
        for(int cp:v.codePoints().toArray()){
            Character.UnicodeScript sc=Character.UnicodeScript.of(cp);
            if(sc==Character.UnicodeScript.HIRAGANA||sc==Character.UnicodeScript.KATAKANA)counts[1]+=3;
            else if(sc==Character.UnicodeScript.HAN)counts[1]++;
            else if(sc==Character.UnicodeScript.HANGUL)counts[2]+=3;
            else if(sc==Character.UnicodeScript.DEVANAGARI||sc==Character.UnicodeScript.BENGALI)counts[3]+=3;
            else if(sc==Character.UnicodeScript.CYRILLIC||sc==Character.UnicodeScript.ARABIC)counts[4]+=3;
            else if(sc==Character.UnicodeScript.LATIN)counts[0]++;
        }
        int best=0;for(int i=1;i<counts.length;i++)if(counts[i]>counts[best])best=i;return counts[best]==0?-1:best;
    }
    static double relevance(Song seed,Song candidate){
        String a=folded(seed.artist),b=folded(candidate.artist),t=folded(candidate.title),st=folded(seed.title);
        double score=0;
        if(!a.isEmpty()&&a.equals(b))score+=8;
        else if(a.length()>3&&(b.contains(a)||a.contains(b)&&!b.isEmpty()))score+=4;
        int lang=script(st+" "+a),other=script(t+" "+b);
        if(lang>=0&&other>=0)score+=lang==other?3:-6;
        if(!seed.album.isEmpty()&&folded(seed.album).equals(folded(candidate.album)))score+=3;
        for(String genre:new String[]{"rock","metal","jazz","lofi","acoustic","classical","remix","live","instrumental","nightcore","rap","pop"}){
            boolean left=st.contains(genre),right=t.contains(genre);
            if(left&&right)score+=3;else if(right&&!left)score-=1.5;
        }
        if(seed.durationMs>0&&candidate.durationMs>0)score-=Math.min(2,Math.abs(Math.log((double)candidate.durationMs/seed.durationMs)));
        if(t.equals(st))score-=12;
        if(a.equals(b)&&t.equals(st))score-=20;
        String[] hard={"metal","deathcore","hardstyle","dubstep","hardcore","drill"};
        for(String g:hard)if(t.contains(g)&&!st.contains(g))score-=5;
        return score;
    }
    private static void appendRelated(List<? extends InfoItem> items,java.util.Set<String> seen,
                                      List<Song> found,int limit){
        if(items==null)return;
        for(InfoItem item:items){
            if(found.size()>=limit)break;
            if(!(item instanceof StreamInfoItem))continue;
            StreamInfoItem stream=(StreamInfoItem)item;
            String id=idFromUrl(stream.getUrl());
            if(id.isEmpty() || !seen.add(id))continue;
            String name=folded(stream.getName());if(name.matches(".*\\b(podcast|interview|reaction|full album|radio station|live stream)\\b.*"))continue;
            long duration=stream.getDuration();
            if(duration<45 || duration>900)continue;
            String art="";
            if(stream.getThumbnails()!=null && !stream.getThumbnails().isEmpty())
                art=stream.getThumbnails().get(stream.getThumbnails().size()-1).getUrl();
            if(art.isEmpty())art="https://i.ytimg.com/vi/"+id+"/hqdefault.jpg";
            found.add(new Song(id,stream.getName(),stream.getUploaderName(),stream.getUrl(),art,duration*1000L));
        }
    }

    /** Single-track compatibility wrapper. */
    public static Song recommendAfter(Song previous,List<String> recentlyPlayed) throws Exception {
        List<Song> result=recommendMany(previous,recentlyPlayed,1);
        return result.isEmpty()?null:result.get(0);
    }

    static volatile int playbackQuality=0;
    public static String resolveAudio(Song song) throws Exception {return resolveAudio(song,playbackQuality);}
    static String resolveAudio(Song song,int quality) throws Exception {
        if(song==null)throw new IOException("Song missing");
        if(SpotifyLink.isTrackKey(song.id))song=SpotifyConverter.match(song);
        initialize();
        StreamInfo info=StreamInfo.getInfo(ServiceList.YouTube,song.url);
        List<AudioStream> streams=info.getAudioStreams();
        if(streams==null||streams.isEmpty())throw new IOException("No playable audio stream");
        String best="";
        int bestRate=Integer.MIN_VALUE;
        for(AudioStream stream:streams){
            String url=stream.getContent();
            if(url==null||!url.startsWith("https://"))continue;
            int bitrate=stream.getAverageBitrate();
            int bonus=0;
            if(stream.getFormat()!=null){
                String type=stream.getFormat().name().toLowerCase();
                if(type.contains("m4a")||type.contains("aac"))bonus=30;
                else if(type.contains("opus"))bonus=20;
            }
            int score=AudioTuning.quality(bitrate,quality,bonus==30);
            if(score>bestRate){
                bestRate=score;best=url;
            }
        }
        if(best.isEmpty())throw new IOException("No supported HTTPS audio stream");
        return best;
    }
}
