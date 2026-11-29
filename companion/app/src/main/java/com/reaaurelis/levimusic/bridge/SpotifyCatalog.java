package com.reaaurelis.levimusic.bridge;

import java.io.IOException;
import java.util.ArrayList;
import java.util.List;
import java.util.LinkedHashMap;
import java.util.concurrent.TimeUnit;
import okhttp3.OkHttpClient;
import okhttp3.HttpUrl;
import okhttp3.Request;
import okhttp3.Response;
import org.json.JSONArray;
import org.json.JSONObject;

/**
 * Experimental Spotify metadata adapter. Never returns a direct audio URL.
 * The caller supplies a valid, authorized Spotify Web API access token.
 * This is independent of the future Myspoti Web Player transport.
 */
final class SpotifyCatalog {
    private static final int MAX_TRACKS=300;
    private static final long MAX_BODY=2_000_000;
    private final OkHttpClient http=new OkHttpClient.Builder()
        .connectTimeout(8,TimeUnit.SECONDS).readTimeout(10,TimeUnit.SECONDS)
        .callTimeout(15,TimeUnit.SECONDS).followRedirects(false)
        .followSslRedirects(false).build();

    static final class Track {
        final SpotifyLink link;
        final String title,artist,cover;
        final long durationMs;
        Track(SpotifyLink link,String title,String artist,String cover,long durationMs){
            this.link=link;this.title=title;this.artist=artist;this.cover=cover;this.durationMs=durationMs;
        }
    }
    static final class Playlist {
        final String name;
        final List<Track> tracks;
        final boolean truncated;
        Playlist(String name,List<Track> tracks,boolean truncated){
            this.name=name;this.tracks=java.util.Collections.unmodifiableList(new ArrayList<>(tracks));
            this.truncated=truncated;
        }
    }
    private JSONObject get(HttpUrl url,String token) throws Exception {
        if(token==null||token.isEmpty()||token.length()>8192||!token.matches("[A-Za-z0-9._~+/=-]+"))
            throw new IOException("Spotify authorization required");
        Request req=new Request.Builder().url(url).header("Authorization","Bearer "+token)
            .header("Accept","application/json").build();
        try(Response response=http.newCall(req).execute()){
            int code=response.code();
            if(code==401)throw new IOException("Spotify session expired; authorize again");
            if(code==403)throw new IOException("Spotify account or app lacks permission");
            if(code==429)throw new IOException("Spotify rate limit reached; try later");
            if(!response.isSuccessful()||response.body()==null)throw new IOException("Spotify catalog HTTP "+code);
            byte[] data=response.peekBody(MAX_BODY+1).bytes();
            if(data.length>MAX_BODY)throw new IOException("Spotify response too large");
            return new JSONObject(new String(data,java.nio.charset.StandardCharsets.UTF_8));
        }
    }
    private static HttpUrl.Builder api(String... segments){
        HttpUrl.Builder b=new HttpUrl.Builder().scheme("https").host("api.spotify.com").addPathSegment("v1");
        for(String s:segments)b.addPathSegment(s);
        return b;
    }
    static Track parseTrack(JSONObject item){
        if(item==null||item.optBoolean("is_local")||!item.optBoolean("is_playable",true)||
            !"track".equals(item.optString("type","track")))return null;
        SpotifyLink link=SpotifyLink.parse("spotify:track:"+item.optString("id"));
        if(link==null||item.optString("name").isEmpty())return null;
        StringBuilder artist=new StringBuilder();
        JSONArray artists=item.optJSONArray("artists");
        if(artists!=null)for(int i=0;i<artists.length();i++){
            JSONObject a=artists.optJSONObject(i);
            if(a==null||a.optString("name").isEmpty())continue;
            if(artist.length()>0)artist.append(", ");
            artist.append(a.optString("name"));
        }
        String cover="";
        JSONObject album=item.optJSONObject("album");
        JSONArray images=album==null?null:album.optJSONArray("images");
        if(images!=null&&images.optJSONObject(0)!=null){
            String candidate=images.optJSONObject(0).optString("url");
            if(candidate.startsWith("https://"))cover=candidate;
        }
        return new Track(link,item.optString("name"),artist.toString(),cover,
            Math.max(0,item.optLong("duration_ms")));
    }
    Track track(SpotifyLink link,String token) throws Exception {
        if(link==null||link.isPlaylist())throw new IllegalArgumentException("Spotify track required");
        Track result=parseTrack(get(api("tracks",link.id).build(),token));
        if(result==null)throw new IOException("Spotify track unavailable");
        return result;
    }
    List<Track> search(String query,String token) throws Exception {
        if(query==null||query.trim().isEmpty())return java.util.Collections.emptyList();
        if(query.length()>160)throw new IllegalArgumentException("Search query too long");
        JSONObject result=get(api("search").addQueryParameter("q",query.trim())
            .addQueryParameter("type","track").addQueryParameter("limit","10").build(),token);
        JSONObject page=result.optJSONObject("tracks");
        JSONArray items=page==null?null:page.optJSONArray("items");
        ArrayList<Track> found=new ArrayList<>();
        if(items!=null)for(int i=0;i<items.length();i++){
            Track t=parseTrack(items.optJSONObject(i));if(t!=null)found.add(t);
        }
        return found;
    }
    Playlist playlist(SpotifyLink link,String token) throws Exception {
        if(link==null||!link.isPlaylist())throw new IllegalArgumentException("Spotify playlist required");
        JSONObject info=get(api("playlists",link.id).addQueryParameter("fields","name").build(),token);
        LinkedHashMap<String,Track> found=new LinkedHashMap<>();
        int offset=0;
        boolean more=true;
        // Bound pages even if every returned item is an unavailable or duplicate track.
        for(int page=0;page<6&&more;page++){
            JSONObject data=get(api("playlists",link.id,"items")
                .addQueryParameter("limit","50").addQueryParameter("offset",Integer.toString(offset)).build(),token);
            JSONArray items=data.optJSONArray("items");
            if(items==null)throw new IOException("Spotify playlist response missing items");
            for(int i=0;i<items.length();i++){
                JSONObject row=items.optJSONObject(i);
                if(row==null||row.optBoolean("is_local"))continue;
                JSONObject item=row.optJSONObject("item");
                if(item==null)item=row.optJSONObject("track");
                Track t=parseTrack(item);
                if(t!=null&&found.size()<MAX_TRACKS)found.putIfAbsent(t.link.id,t);
            }
            offset+=items.length();
            more=items.length()>0&&!data.isNull("next")&&!data.optString("next").isEmpty();
        }
        return new Playlist(info.optString("name","Spotify playlist"),new ArrayList<>(found.values()),more);
    }
}
