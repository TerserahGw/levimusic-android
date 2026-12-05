package com.reaaurelis.levimusic.embedded;
import java.util.*;
import org.json.JSONObject;

/** Small adapter for the shared Spotify converter; no Bridge server or APK required. */
final class MusicCatalog {
    static final class Song {
        final String id,title,artist,url,art,album,isrc,spotifyId;
        final long durationMs;
        Song(String id,String title,String artist,String url,String art,long durationMs){
            this(id,title,artist,url,art,durationMs,"",null,"");
        }
        Song(String id,String title,String artist,String url,String art,long durationMs,String album,String isrc,String spotifyId){
            this.id=id;this.title=title;this.artist=artist;this.url=url;this.art=art;
            this.durationMs=durationMs;this.album=album==null?"":album;this.isrc=isrc;this.spotifyId=spotifyId==null?"":spotifyId;
        }
        JSONObject json()throws Exception{return new JSONObject().put("id",id).put("title",title).put("artist",artist).put("art",art).put("durationMs",durationMs).put("album",album).put("spotifyId",spotifyId).put("isrc",isrc==null?"":isrc);}
    }
    static final class ImportedPlaylist{
        final String name;final List<Song> songs;final int scanned,skipped;final boolean partial;
        ImportedPlaylist(String name,List<Song> songs,int scanned,int skipped,boolean partial){
            this.name=name;this.songs=songs;this.scanned=scanned;this.skipped=skipped;this.partial=partial;
        }
    }
    static List<Song> searchCandidates(String query)throws Exception{return LocalEngine.spotifyCandidates(query);}
}
