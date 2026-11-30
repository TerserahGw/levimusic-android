package com.reaaurelis.levimusic.bridge;

import android.content.Context;
import org.json.JSONArray;
import org.json.JSONObject;
import java.util.ArrayList;
import java.util.List;

final class PlaybackRecovery {
    private static final String PREF="playback_recovery_v1";
    static final class State {
        MusicCatalog.Song song;
        long position;
        String repeat="all";
        boolean autoplay=true,playlist,shuffle;
        List<MusicCatalog.Song> queue=new ArrayList<>(),original=new ArrayList<>();
    }
    private static JSONObject pack(MusicCatalog.Song s)throws Exception{
        // Store metadata only, never resolved stream URLs, tokens, or cookies.
        return new JSONObject().put("id",s.id).put("title",s.title).put("artist",s.artist)
            .put("art",s.art).put("duration",s.durationMs).put("album",s.album)
            .put("isrc",s.isrc).put("spotify",s.spotifyId);
    }
    private static MusicCatalog.Song unpack(JSONObject j){
        if(j==null)return null;
        String id=j.optString("id"),spotify=j.optString("spotify");
        if(!id.matches("[A-Za-z0-9_-]{11}")&&!id.matches("spotify:[A-Za-z0-9]{22}"))return null;
        String url=id.startsWith("spotify:")?"https://open.spotify.com/track/"+id.substring(8):"https://www.youtube.com/watch?v="+id;
        return new MusicCatalog.Song(id,j.optString("title"),j.optString("artist"),url,j.optString("art"),Math.max(0,j.optLong("duration")),j.optString("album"),j.optString("isrc"),spotify);
    }
    private static JSONArray packList(List<MusicCatalog.Song> items)throws Exception{
        JSONArray a=new JSONArray();for(MusicCatalog.Song s:items){if(a.length()>=120)break;a.put(pack(s));}return a;
    }
    private static List<MusicCatalog.Song> unpackList(JSONArray a){
        List<MusicCatalog.Song> items=new ArrayList<>();if(a!=null)for(int i=0;i<Math.min(120,a.length());i++){MusicCatalog.Song s=unpack(a.optJSONObject(i));if(s!=null)items.add(s);}return items;
    }
    static void save(Context c,MusicCatalog.Song song,long position,String repeat,boolean autoplay){
        if(song==null)return;
        try{
            JSONObject j=new JSONObject().put("song",pack(song)).put("position",Math.max(0,position))
                .put("repeat",repeat).put("autoplay",autoplay).put("playlist",MusicCatalog.isPlaylistQueue())
                .put("shuffle",MusicCatalog.isShuffle()).put("queue",packList(MusicCatalog.queueSnapshot()))
                .put("original",packList(MusicCatalog.originalPlaylistSnapshot()));
            c.getSharedPreferences(PREF,Context.MODE_PRIVATE).edit().putString("state",j.toString()).apply();
        }catch(Exception ignored){}
    }
    static State load(Context c){
        try{
            JSONObject j=new JSONObject(c.getSharedPreferences(PREF,Context.MODE_PRIVATE).getString("state",""));
            State s=new State();s.song=unpack(j.optJSONObject("song"));if(s.song==null)return null;
            s.position=Math.max(0,j.optLong("position"));if(s.song.durationMs>0)s.position=Math.min(s.position,Math.max(0,s.song.durationMs-1000));
            s.repeat=j.optString("repeat","all");if(!s.repeat.equals("one")&&!s.repeat.equals("off"))s.repeat="all";
            s.autoplay=j.optBoolean("autoplay",true);s.playlist=j.optBoolean("playlist");s.shuffle=j.optBoolean("shuffle");
            s.queue=unpackList(j.optJSONArray("queue"));s.original=unpackList(j.optJSONArray("original"));
            if(s.queue.stream().noneMatch(x->x.id.equals(s.song.id)))s.queue.add(0,s.song);
            return s;
        }catch(Exception e){return null;}
    }
}
