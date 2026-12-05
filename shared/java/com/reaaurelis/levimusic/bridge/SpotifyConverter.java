package com.reaaurelis.levimusic.bridge;

import org.json.*;
import okhttp3.*;
import java.io.*;
import java.nio.charset.StandardCharsets;
import java.util.*;
import java.util.concurrent.*;
import java.util.regex.*;

/** Reads public embed metadata only. Never obtains a Spotify token or plays Spotify audio. */
final class SpotifyConverter {
    private static final OkHttpClient HTTP=new OkHttpClient.Builder().followRedirects(false).followSslRedirects(false)
        .connectTimeout(10,TimeUnit.SECONDS).readTimeout(15,TimeUnit.SECONDS).callTimeout(20,TimeUnit.SECONDS).build();
    private static final Pattern NEXT=Pattern.compile("<script\\b(?=[^>]*\\bid\\s*=\\s*['\"]__NEXT_DATA__['\"])[^>]*>(.*?)</script\\s*>",Pattern.CASE_INSENSITIVE|Pattern.DOTALL);
    private static final int MAX=5000;
    private static final Map<String,MusicCatalog.Song> CACHE=Collections.synchronizedMap(new LinkedHashMap<String,MusicCatalog.Song>(128,0.75f,true){
        @Override protected boolean removeEldestEntry(Map.Entry<String,MusicCatalog.Song> e){return size()>600;}
    });
    private SpotifyConverter(){}
    private static JSONObject object(JSONObject parent,String key){return parent==null?null:parent.optJSONObject(key);}
    private static JSONArray rows(JSONObject e){
        if(e==null)return null;
        JSONArray a=e.optJSONArray("trackList");if(a!=null&&a.length()>0)return a;
        a=e.optJSONArray("tracks");if(a!=null&&a.length()>0)return a;
        for(String k:new String[]{"trackList","tracks","content"}){
            JSONObject o=e.optJSONObject(k);if(o==null)continue;
            a=o.optJSONArray("items");if(a!=null&&a.length()>0)return a;
            a=o.optJSONArray("trackList");if(a!=null&&a.length()>0)return a;
        }
        a=e.optJSONArray("items");return a!=null&&a.length()>0?a:null;
    }
    private static boolean sameEntity(JSONObject e,SpotifyLink l){
        if(e==null)return false;
        String uri=e.optString("uri"),id=e.optString("id");
        if(!uri.isEmpty()&&!l.uri().equals(uri))return false;
        if(!id.isEmpty()&&!l.id.equals(id)&&!l.uri().equals(id))return false;
        return l.uri().equals(uri)||l.id.equals(id)||l.uri().equals(id);
    }
    static JSONObject findEntity(JSONObject page,SpotifyLink l)throws IOException{
        JSONObject props=object(object(page,"props"),"pageProps");
        JSONObject usual=object(object(object(props,"state"),"data"),"entity");
        // Only the canonical embed entity may omit its identity; all alternative
        // shapes must explicitly identify the exact requested Spotify resource.
        if(usual!=null&&(sameEntity(usual,l)||(usual.optString("uri").isEmpty()&&usual.optString("id").isEmpty()))
            &&(!l.isPlaylist()||rows(usual)!=null))return usual;
        ArrayDeque<Object> queue=new ArrayDeque<>();queue.add(page);
        int visited=0;
        while(!queue.isEmpty()&&visited++<20000){
            Object node=queue.removeFirst();
            if(node instanceof JSONObject){
                JSONObject o=(JSONObject)node;
                if(sameEntity(o,l)&&(l.isPlaylist()?rows(o)!=null:!o.optString("title",o.optString("name")).isEmpty()))return o;
                Iterator<String> keys=o.keys();
                while(keys.hasNext()){Object v=o.opt(keys.next());if(v instanceof JSONObject||v instanceof JSONArray)queue.addLast(v);}
            }else if(node instanceof JSONArray){
                JSONArray a=(JSONArray)node;
                for(int i=0;i<a.length()&&i<5000;i++){Object v=a.opt(i);if(v instanceof JSONObject||v instanceof JSONArray)queue.addLast(v);}
            }
        }
        throw new IOException("Public Spotify metadata unavailable for requested resource");
    }
    private static JSONObject readPage(String url,SpotifyLink l)throws Exception{
        try(Response r=HTTP.newCall(new Request.Builder().url(url).header("Accept","text/html").header("Accept-Language","en-US,en;q=0.8").build()).execute()){
            if(!r.isSuccessful()||r.body()==null)throw new IOException("Spotify public metadata HTTP "+r.code());
            ByteArrayOutputStream out=new ByteArrayOutputStream();
            try(InputStream in=r.body().byteStream()){byte[] b=new byte[8192];int n;while((n=in.read(b))!=-1){if(out.size()+n>16*1024*1024)throw new IOException("Spotify page too large");out.write(b,0,n);}}
            Matcher m=NEXT.matcher(out.toString(StandardCharsets.UTF_8.name()));
            if(!m.find())throw new IOException("Spotify public metadata unavailable");
            return findEntity(new JSONObject(m.group(1)),l);
        }
    }
    private static JSONObject entity(SpotifyLink l)throws Exception{
        try{return readPage("https://open.spotify.com/embed/"+l.type+"/"+l.id,l);}
        catch(Exception first){
            // A public canonical page may expose a different metadata layout.
            // No account login, access token, private endpoint or restriction bypass.
            return readPage(l.url(),l);
        }
    }
    private static MusicCatalog.Song metadata(JSONObject o,SpotifyLink fallback){
        if(o==null)return null;
        JSONObject nested=o.optJSONObject("track");
        if(nested==null)nested=object(object(o,"item"),"data");
        if(nested==null)nested=o.optJSONObject("item");
        if(nested==null)nested=o.optJSONObject("data");
        if(nested!=null)o=nested;
        SpotifyLink l=SpotifyLink.parse(o.optString("uri"));
        if(l==null)l=SpotifyLink.parse(o.optString("id").matches("[A-Za-z0-9]{22}")?"spotify:track:"+o.optString("id"):"");
        if(l==null)l=fallback;
        if(l==null||l.isPlaylist())return null;
        String title=o.optString("title",o.optString("name")).trim(),artist="";
        JSONArray artists=o.optJSONArray("artists");if(artists==null){JSONObject group=o.optJSONObject("artists");if(group!=null)artists=group.optJSONArray("items");}
        if(artists!=null){ArrayList<String> names=new ArrayList<>();for(int i=0;i<artists.length();i++){JSONObject a=artists.optJSONObject(i);if(a!=null){JSONObject data=a.optJSONObject("data");if(data!=null)a=data;String n=a.optString("name");JSONObject profile=a.optJSONObject("profile");if(n.isEmpty()&&profile!=null)n=profile.optString("name");if(!n.isEmpty())names.add(n);}}artist=String.join(", ",names);}
        if(artist.isEmpty())artist=o.optString("subtitle").replace('\u00a0',' ').trim();
        long duration=o.optLong("duration",o.optLong("durationMs",o.optLong("duration_ms",0)));JSONObject d=o.optJSONObject("duration");if(duration<=0&&d!=null)duration=d.optLong("totalMilliseconds",d.optLong("milliseconds",0));
        if(title.isEmpty()||artist.isEmpty()||duration<=0||duration>86400000)return null;
        JSONObject album=o.optJSONObject("album");JSONObject ids=o.optJSONObject("external_ids");
        String isrc=o.optString("isrc",ids==null?"":ids.optString("isrc"));if(!isrc.matches("[A-Za-z0-9]{12}"))isrc=null;
        return new MusicCatalog.Song(l.trackKey(),title,artist,l.url(),"",duration,album==null?"":album.optString("name"),isrc,l.id);
    }
    static MusicCatalog.Song track(SpotifyLink l) throws Exception{
        MusicCatalog.Song cached=CACHE.get(l.id);if(cached!=null)return cached;
        JSONObject e=entity(l);MusicCatalog.Song t=metadata(e,l);
        if(t==null){JSONArray rows=rows(e);if(rows!=null&&rows.length()>0)t=metadata(rows.optJSONObject(0),l);}
        if(t==null)throw new IOException("Spotify song metadata incomplete");
        return match(t);
    }
    static MusicCatalog.Song match(MusicCatalog.Song t) throws Exception{
        String key=t.spotifyId;
        MusicCatalog.Song cached=CACHE.get(key);if(cached!=null)return cached;
        String first=t.artist.split(",\\s*",2)[0];
        List<MusicCatalog.Song> candidates=new ArrayList<>(MusicCatalog.searchCandidates(t.title+" "+first));
        MusicCatalog.Song best=null;int score=-1;
        for(MusicCatalog.Song y:candidates){int s=RecordingMatcher.scoreWithMetadata(t.title,t.artist,t.durationMs,t.album,t.isrc,y.title,y.artist,y.durationMs,y.album,y.isrc);if(s>score){best=y;score=s;}}
        if(best==null||score<0)throw new IOException("No reliable YouTube match for "+t.title);
        MusicCatalog.Song result=new MusicCatalog.Song(best.id,t.title,t.artist,"https://www.youtube.com/watch?v="+best.id,best.art,best.durationMs,t.album,t.isrc,key);
        if(!key.isEmpty())CACHE.put(key,result);
        return result;
    }
    static MusicCatalog.ImportedPlaylist playlist(SpotifyLink l) throws Exception {
        JSONObject e=entity(l);JSONArray rows=rows(e);
        if(rows==null||rows.length()==0)throw new IOException("No public Spotify playlist tracks");
        int n=Math.min(MAX,rows.length());
        List<MusicCatalog.Song> input=new ArrayList<>();
        for(int i=0;i<n;i++){MusicCatalog.Song t=metadata(rows.optJSONObject(i),null);if(t!=null)input.add(t);}
        // Parallel but bounded, preserve original order and do not mutate search state.
        ExecutorService pool=Executors.newFixedThreadPool(3);
        List<Callable<MusicCatalog.Song>> jobs=new ArrayList<>();
        for(MusicCatalog.Song t:input)jobs.add(()->{try{return match(t);}catch(Exception e2){return null;}});
        List<MusicCatalog.Song> result=new ArrayList<>();Set<String> seen=new HashSet<>();
        boolean timedOut=false;
        try{
            for(Future<MusicCatalog.Song> f:pool.invokeAll(jobs,180,TimeUnit.SECONDS)){
                if(f.isCancelled()){timedOut=true;continue;}
                try{MusicCatalog.Song t=f.get();if(t!=null&&seen.add(t.id))result.add(t);}catch(ExecutionException ignored){}
            }
        }finally{pool.shutdownNow();}
        if(result.isEmpty())throw new IOException("No reliable YouTube matches in this playlist");
        return new MusicCatalog.ImportedPlaylist(e.optString("name",e.optString("title","Spotify playlist")),result,n,n-result.size(),timedOut||rows.length()>MAX||e.optInt("totalCount",n)>n||result.size()<n);
    }
}
