package com.reaaurelis.levimusic.bridge;

import android.content.Context;
import android.content.SharedPreferences;
import android.util.AtomicFile;
import org.json.JSONArray;
import org.json.JSONObject;
import java.util.ArrayList;
import java.util.List;
import java.util.Locale;
import java.util.Map;
import java.io.File;
import java.io.FileOutputStream;
import java.io.InputStream;
import java.io.ByteArrayOutputStream;
import java.nio.charset.StandardCharsets;

/** Local-only persistent playlists, independent of the current search result page. */
public final class PlaylistStore {
    static final String SEARCH_PREFIX="@library-search:";
    private static final String PREFS="levimusic_playlists";
    private static final String DATA="playlists_json";
    private static final int MAX_PLAYLISTS=500;
    private static final int MAX_TRACKS=5000;
    private PlaylistStore(){}

    private static AtomicFile file(Context context){
        return new AtomicFile(new File(context.getFilesDir(),"levimusic-playlists-v2.json"));
    }
    private static JSONArray read(Context context) {
        AtomicFile data=file(context);
        if(data.getBaseFile().exists()||new File(data.getBaseFile().getPath()+".bak").exists()){
            try(InputStream input=data.openRead()){
                ByteArrayOutputStream buffer=new ByteArrayOutputStream();
                byte[] chunk=new byte[8192];int n;
                while((n=input.read(chunk))!=-1){
                    if(buffer.size()+n>64_000_000)throw new IllegalStateException("Playlist data too large");
                    buffer.write(chunk,0,n);
                }
                return new JSONArray(new String(buffer.toByteArray(),StandardCharsets.UTF_8));
            }catch(Exception error){
                android.util.Log.e("LeviMusic","Playlist file unreadable; trying legacy backup",error);
            }
        }
        // Migrate existing SharedPreferences data without deleting the old copy.
        String legacy=context.getSharedPreferences(PREFS,Context.MODE_PRIVATE).getString(DATA,"[]");
        try{return new JSONArray(legacy);}catch(Exception error){return new JSONArray();}
    }
    private static boolean write(Context context,JSONArray playlists) {
        AtomicFile data=file(context);
        FileOutputStream output=null;
        try{
            byte[] bytes=playlists.toString().getBytes(StandardCharsets.UTF_8);
            if(bytes.length>64_000_000)return false;
            output=data.startWrite();output.write(bytes);
            data.finishWrite(output);
            return true;
        }catch(Exception error){
            if(output!=null)data.failWrite(output);
            android.util.Log.e("LeviMusic","Could not save playlists",error);
            return false;
        }
    }
    private static String cleanName(String name) {
        if(name==null)return "";
        String normalized=name.trim().replaceAll("[\\x00-\\x1f]","");
        if(normalized.length()>48)normalized=normalized.substring(0,48);
        return normalized;
    }
    private static int find(JSONArray data,String name) {
        for(int i=0;i<data.length();i++){
            JSONObject playlist=data.optJSONObject(i);
            if(playlist!=null&&name.equalsIgnoreCase(playlist.optString("name")))return i;
        }
        return -1;
    }
    static final String[] MIXES={"Smart / Daily Mix","Smart / Discover Mix","Smart / On Repeat","Smart / Forgotten Favorites"};
    private static boolean generated(String name){return smart(name)||"Recently Added".equalsIgnoreCase(name)||"Recently Played".equalsIgnoreCase(name)||"Most Played".equalsIgnoreCase(name);}
    static boolean smart(String name){if(name==null)return false;for(String n:MIXES)if(n.equalsIgnoreCase(name))return true;return false;}
    private static final java.util.LinkedHashMap<String,MusicCatalog.Song> discoveries=new java.util.LinkedHashMap<>();
    static synchronized void rememberDiscovery(List<MusicCatalog.Song> songs){for(MusicCatalog.Song s:songs)if(s!=null){discoveries.remove(s.id);discoveries.put(s.id,s);}while(discoveries.size()>100)discoveries.remove(discoveries.keySet().iterator().next());}
    static synchronized List<MusicCatalog.Song> mix(Context ctx,String name,JSONArray data){
        List<MusicCatalog.Song> recent=storedSongs(data,"Recently Played"),most=storedSongs(data,"Most Played"),favorites=storedSongs(data,"Favorites");
        java.util.Set<String> heard=new java.util.HashSet<>();for(MusicCatalog.Song s:recent)heard.add(s.id);for(MusicCatalog.Song s:most)heard.add(s.id);
        java.util.LinkedHashMap<String,MusicCatalog.Song> out=new java.util.LinkedHashMap<>();
        if(name.equals(MIXES[1])){for(MusicCatalog.Song s:discoveries.values())if(!heard.contains(s.id))out.putIfAbsent(s.id,s);}
        else if(name.equals(MIXES[2])){for(MusicCatalog.Song s:most)out.putIfAbsent(s.id,s);}
        else if(name.equals(MIXES[3])){java.util.Set<String> last=new java.util.HashSet<>();for(int i=0;i<Math.min(25,recent.size());i++)last.add(recent.get(i).id);for(MusicCatalog.Song s:favorites)if(!last.contains(s.id))out.putIfAbsent(s.id,s);}
        else{for(MusicCatalog.Song s:most)out.putIfAbsent(s.id,s);for(MusicCatalog.Song s:favorites)out.putIfAbsent(s.id,s);for(MusicCatalog.Song s:recent)out.putIfAbsent(s.id,s);}
        ArrayList<MusicCatalog.Song> result=new ArrayList<>(out.values());
        if(name.equals(MIXES[0])){if(result.size()>150)result=new ArrayList<>(result.subList(0,150));java.util.Collections.shuffle(result,new java.util.Random(System.currentTimeMillis()/86400000L));}
        return new ArrayList<>(result.subList(0,Math.min(50,result.size())));
    }
    public static synchronized JSONObject create(Context context,String name) {
        if(generated(name))return result(false,"Automatic collection");
        if("Recently Added".equalsIgnoreCase(name))return result(false,"Automatic collection");
        if(LocalStorage.reserved(name))return result(false,"Local Storage is managed automatically");
        name=cleanName(name);
        if(name.isEmpty())return result(false,"Enter a playlist name");
        JSONArray data=read(context);
        if(find(data,name)>=0)return result(false,"Playlist already exists");
        if(data.length()>=MAX_PLAYLISTS)return result(false,"Maximum 500 playlists");
        JSONObject item=new JSONObject();
        try{item.put("name",name).put("tracks",new JSONArray());}catch(Exception ignored){}
        data.put(item);
        boolean saved=write(context,data);
        return result(saved,saved?"Playlist created":"Could not save playlist");
    }
    static synchronized void recordRecent(Context context,MusicCatalog.Song song){
        if(song==null||LocalStorage.isId(song.id))return;
        JSONArray data=read(context);int index=find(data,"Recently Played");
        if(index<0){if(data.length()>=MAX_PLAYLISTS)return;try{data.put(new JSONObject().put("name","Recently Played").put("tracks",new JSONArray()));index=data.length()-1;}catch(Exception e){return;}}
        JSONObject item=data.optJSONObject(index);JSONArray old=item.optJSONArray("tracks"),next=new JSONArray();
        next.put(song.json());
        if(old!=null)for(int i=0;i<old.length()&&next.length()<500;i++){JSONObject entry=old.optJSONObject(i);if(entry!=null&&!song.id.equals(entry.optString("id")))next.put(entry);}
        try{item.put("tracks",next);
            int most=find(data,"Most Played");
            if(most<0&&data.length()<MAX_PLAYLISTS){data.put(new JSONObject().put("name","Most Played").put("tracks",new JSONArray()));most=data.length()-1;}
            if(most>=0){JSONObject m=data.optJSONObject(most);JSONArray previous=m.optJSONArray("tracks");ArrayList<JSONObject> ranked=new ArrayList<>();JSONObject entry=song.json();int count=1;
                if(previous!=null)for(int i=0;i<previous.length();i++){JSONObject v=previous.optJSONObject(i);if(v==null)continue;if(song.id.equals(v.optString("id")))count=Math.min(1000000,v.optInt("playCount",0)+1);else ranked.add(v);}
                entry.put("playCount",count);ranked.add(entry);ranked.sort((a,b)->Integer.compare(b.optInt("playCount"),a.optInt("playCount")));JSONArray sorted=new JSONArray();for(int i=0;i<Math.min(ranked.size(),MAX_TRACKS);i++)sorted.put(ranked.get(i));m.put("tracks",sorted);}
            write(context,data);
        }catch(Exception ignored){}
    }
    public static synchronized JSONObject add(Context context,String name,MusicCatalog.Song song) {
        if(generated(name))return result(false,"Automatic collection");
        if(LocalStorage.reserved(name)||song!=null&&LocalStorage.isId(song.id))return result(false,"Device tracks stay in Local Storage");
        if(song==null)return result(false,"Select a song first");
        JSONArray data=read(context);
        int index=find(data,cleanName(name));
        if(index<0)return result(false,"Playlist not found");
        JSONObject entry=data.optJSONObject(index);
        JSONArray tracks=entry.optJSONArray("tracks");
        if(tracks==null)tracks=new JSONArray();
        if(tracks.length()>=MAX_TRACKS)return result(false,"Playlist is full");
        JSONObject candidate=song.json();
        for(int i=0;i<tracks.length();i++){
            JSONObject existing=tracks.optJSONObject(i);
            if(existing!=null&&TrackIdentity.same(existing,candidate))
                return result(true,"Already in playlist");
        }
        JSONObject added=candidate;try{added.put("addedAt",System.currentTimeMillis());}catch(Exception ignored){}tracks.put(added);
        try{entry.put("tracks",tracks);}catch(Exception ignored){}
        boolean saved=write(context,data);
        return result(saved,saved?"Added to playlist":"Could not save playlist");
    }
    static synchronized JSONObject batch(Context context,String name,List<MusicCatalog.Song> songs,java.util.Set<String> removeIds){
        if(smart(name)||LocalStorage.reserved(name)||"Recently Added".equals(name)||"Most Played".equals(name)||"Recently Played".equals(name))return result(false,"Read-only collection");
        JSONArray data=read(context);int at=find(data,cleanName(name));if(at<0)return result(false,"Playlist not found");
        JSONObject p=data.optJSONObject(at);JSONArray old=p.optJSONArray("tracks"),next=new JSONArray();TrackIdentity.Index index=new TrackIdentity.Index();
        if(old!=null)for(int i=0;i<old.length();i++){JSONObject t=old.optJSONObject(i);if(t!=null&&!removeIds.contains(t.optString("id"))){next.put(t);index.add(t);}}
        for(MusicCatalog.Song s:songs){if(s==null||LocalStorage.isId(s.id)||next.length()>=MAX_TRACKS)continue;JSONObject t=s.json();if(!index.contains(t)){index.add(t);try{t.put("addedAt",System.currentTimeMillis());}catch(Exception ignored){}next.put(t);}}
        try{p.put("tracks",next);}catch(Exception error){return result(false,"Invalid playlist");}
        boolean saved=write(context,data);return result(saved,saved?"Playlist updated":"Could not save playlist");
    }
    public static synchronized JSONObject remove(Context context,String name,String id) {
        if(generated(name))return result(false,"Automatic collection");
        if(LocalStorage.reserved(name))return result(false,"Local Storage is read-only");
        JSONArray data=read(context);
        int index=find(data,cleanName(name));
        if(index<0)return result(false,"Playlist not found");
        JSONObject entry=data.optJSONObject(index);
        JSONArray original=entry.optJSONArray("tracks"), updated=new JSONArray();
        if(original!=null)for(int i=0;i<original.length();i++){
            JSONObject song=original.optJSONObject(i);
            if(song!=null&&!id.equals(song.optString("id")))updated.put(song);
        }
        try{entry.put("tracks",updated);}catch(Exception ignored){}
        boolean saved=write(context,data);
        return result(saved,saved?"Song removed":"Could not save playlist");
    }
    public static synchronized JSONObject delete(Context context,String name) {
        if(generated(name))return result(false,"Automatic collection");
        if("Recently Added".equalsIgnoreCase(name))return result(false,"Automatic collection");
        if(LocalStorage.reserved(name))return result(false,"Local Storage is read-only");
        JSONArray data=read(context), updated=new JSONArray();
        if(find(data,cleanName(name))<0)return result(false,"Playlist not found");
        for(int i=0;i<data.length();i++){
            JSONObject p=data.optJSONObject(i);
            if(p!=null&&!name.equalsIgnoreCase(p.optString("name")))updated.put(p);
        }
        boolean saved=write(context,updated);
        return result(saved,saved?"Playlist deleted":"Could not save playlist");
    }
    public static synchronized JSONObject rename(Context context,String oldName,String newName) {
        if(generated(oldName)||generated(newName)||"Offline".equalsIgnoreCase(oldName)||"Offline".equalsIgnoreCase(newName))return result(false,"Automatic collection");
        if(LocalStorage.reserved(oldName)||LocalStorage.reserved(newName))return result(false,"Local Storage is managed automatically");
        newName=cleanName(newName);
        if(newName.isEmpty())return result(false,"Enter a playlist name");
        JSONArray data=read(context);
        int index=find(data,cleanName(oldName));
        if(index<0)return result(false,"Playlist not found");
        int duplicate=find(data,newName);
        if(duplicate>=0&&duplicate!=index)return result(false,"Playlist already exists");
        try{data.getJSONObject(index).put("name",newName);}
        catch(Exception error){return result(false,"Unable to rename playlist");}
        boolean saved=write(context,data);
        return result(saved,saved?"Playlist renamed":"Could not save playlist");
    }
    public static synchronized JSONObject importSongs(Context context,String requestedName,List<MusicCatalog.Song> songs) {
        if(generated(requestedName)||"Offline".equalsIgnoreCase(requestedName))return result(false,"Automatic collection");
        if(LocalStorage.reserved(requestedName))return result(false,"Local Storage is managed automatically");
        String name=cleanName(requestedName);
        if(name.isEmpty())name="Imported playlist";
        JSONArray data=read(context);
        if(find(data,name)>=0)return result(false,"Playlist name already exists; rename it first");
        if(data.length()>=MAX_PLAYLISTS)return result(false,"Maximum 500 playlists");
        JSONArray tracks=new JSONArray();
        java.util.HashSet<String> seen=new java.util.HashSet<>();TrackIdentity.Index identities=new TrackIdentity.Index();
        for(MusicCatalog.Song song:songs){
            if(tracks.length()>=MAX_TRACKS)break;
            if(song!=null&&(song.id.matches("[A-Za-z0-9_-]{11}")||SpotifyLink.isTrackKey(song.id))&&seen.add(song.id)){
                JSONObject candidate=song.json();
                if(!identities.contains(candidate)){identities.add(candidate);try{candidate.put("addedAt",System.currentTimeMillis());}catch(Exception ignored){}tracks.put(candidate);}
            }
        }
        if(tracks.length()==0)return result(false,"No playable music entries found");
        JSONObject entry=new JSONObject();
        try{entry.put("name",name).put("tracks",tracks);}catch(Exception error){return result(false,"Invalid playlist");}
        data.put(entry);
        boolean saved=write(context,data);
        JSONObject response=result(saved,saved?"Imported "+tracks.length()+" tracks as "+name:"Could not save playlist");
        try{response.put("name",name);}catch(Exception ignored){}
        return response;
    }
    static synchronized List<MusicCatalog.Song> recentAdded(Context context){
        JSONArray all=read(context);java.util.LinkedHashMap<String,JSONObject> entries=new java.util.LinkedHashMap<>();
        for(int i=0;i<all.length();i++){JSONObject p=all.optJSONObject(i);if(p==null||p.optString("name").equals("Most Played")||p.optString("name").equals("Recently Played"))continue;
            JSONArray tracks=p.optJSONArray("tracks");if(tracks==null)continue;for(int j=0;j<tracks.length();j++){JSONObject t=tracks.optJSONObject(j);if(t==null)continue;JSONObject old=entries.get(t.optString("id"));if(old==null||old.optLong("addedAt")<t.optLong("addedAt"))entries.put(t.optString("id"),t);}}
        ArrayList<JSONObject> sorted=new ArrayList<>(entries.values());sorted.sort((a,b)->Long.compare(b.optLong("addedAt"),a.optLong("addedAt")));
        JSONArray tracks=new JSONArray();for(int i=0;i<Math.min(sorted.size(),MAX_TRACKS);i++)tracks.put(sorted.get(i));JSONArray tmp=new JSONArray();try{tmp.put(new JSONObject().put("name","Recently Added").put("tracks",tracks));}catch(Exception ignored){}return storedSongs(tmp,"Recently Added");
    }
    public static synchronized JSONObject list(Context context,String filter) {
        JSONArray data=read(context), items=new JSONArray();
        String q=filter==null?"":filter.toLowerCase(Locale.ROOT).trim();
        for(Map.Entry<String,List<MusicCatalog.Song>> entry:LocalStorage.playlists(context).entrySet()){
            if(!entry.getKey().toLowerCase(Locale.ROOT).contains(q))continue;
            try{items.put(new JSONObject().put("name",entry.getKey()).put("count",entry.getValue().size()).put("local",true));}catch(Exception ignored){}
        }
        for(int i=0;i<data.length();i++){
            JSONObject p=data.optJSONObject(i);
            if(p==null||LocalStorage.reserved(p.optString("name"))||!p.optString("name").toLowerCase(Locale.ROOT).contains(q))continue;
            JSONObject entry=new JSONObject();
            JSONArray songs=p.optJSONArray("tracks");
            try{entry.put("name",p.optString("name")).put("count",songs==null?0:songs.length());}
            catch(Exception ignored){}
            items.put(entry);
        }
        if("recently added".contains(q)&&find(data,"Recently Added")<0)try{items.put(new JSONObject().put("name","Recently Added").put("count",recentAdded(context).size()));}catch(Exception ignored){}
        for(String name:MIXES)if(name.toLowerCase(Locale.ROOT).contains(q)&&find(data,name)<0)try{items.put(new JSONObject().put("name",name).put("count",mix(context,name,data).size()));}catch(Exception ignored){}
        JSONObject result=result(true,"OK");
        try{result.put("playlists",items).put("count",items.length());}catch(Exception ignored){}
        return result;
    }
    public static synchronized List<MusicCatalog.Song> songs(Context context,String name) {
        if(smart(name)){JSONArray data=read(context);if(find(data,name)>=0)return storedSongs(data,name);return mix(context,name,data);}
        if("Recently Added".equals(name))return recentAdded(context);
        if(name!=null&&name.startsWith(SEARCH_PREFIX))return search(context,name.substring(SEARCH_PREFIX.length()));
        if(LocalStorage.reserved(name))return LocalStorage.songs(context,name);
        return storedSongs(read(context),name);
    }
    static synchronized String topSummary(Context ctx){JSONArray data=read(ctx);List<MusicCatalog.Song> most=storedSongs(data,"Most Played");if(most.isEmpty())return "No listening history yet";
        int at=find(data,"Most Played");JSONArray raw=at<0?null:data.optJSONObject(at).optJSONArray("tracks");java.util.Map<String,Integer> artistCounts=new java.util.HashMap<>();if(raw!=null)for(int i=0;i<raw.length();i++){JSONObject s=raw.optJSONObject(i);if(s!=null)artistCounts.merge(s.optString("artist"),s.optInt("playCount"),Integer::sum);}
        String top="";int count=0;for(java.util.Map.Entry<String,Integer> x:artistCounts.entrySet())if(!x.getKey().isEmpty()&&x.getValue()>count){top=x.getKey();count=x.getValue();}
        return "Top track: "+most.get(0).title+"\nTop artist: "+(top.isEmpty()?most.get(0).artist:top);}
    private static List<MusicCatalog.Song> storedSongs(JSONArray all,String name){
        List<MusicCatalog.Song> out=new ArrayList<>();
        int index=find(all,cleanName(name));
        if(index<0)return out;
        JSONArray tracks=all.optJSONObject(index).optJSONArray("tracks");
        if(tracks==null)return out;
        for(int i=0;i<tracks.length();i++){
            JSONObject song=tracks.optJSONObject(i);
            if(song==null)continue;
            String id=song.optString("id","");
            if(!id.matches("[A-Za-z0-9_-]{11}")&&!SpotifyLink.isTrackKey(id))continue;
            String url=SpotifyLink.isTrackKey(id)?"https://open.spotify.com/track/"+id.substring(8):"https://www.youtube.com/watch?v="+id;
            out.add(new MusicCatalog.Song(id,song.optString("title"),
                song.optString("artist"),url,song.optString("art"),
                Math.max(0,song.optLong("durationMs")),song.optString("album"),song.optString("isrc").isEmpty()?null:song.optString("isrc"),song.optString("spotifyId",SpotifyLink.isTrackKey(id)?id.substring(8):"")));
        }
        return out;
    }
    private static boolean matches(MusicCatalog.Song song,String q,String collection){
        String searchable=(song.title+" "+song.artist+" "+song.album+" "+LocalStorage.source(song)+" "+collection).toLowerCase(Locale.ROOT);
        for(String token:q.split("\\s+"))if(!searchable.contains(token))return false;
        return true;
    }
    private static List<MusicCatalog.Song> search(Context context,String query){
        String q=query.trim().toLowerCase(Locale.ROOT);
        if(q.isEmpty())return new ArrayList<>();
        java.util.LinkedHashMap<String,MusicCatalog.Song> found=new java.util.LinkedHashMap<>();
        for(Map.Entry<String,List<MusicCatalog.Song>> entry:LocalStorage.playlists(context).entrySet())
            for(MusicCatalog.Song song:entry.getValue())if(matches(song,q,entry.getKey()))found.putIfAbsent(song.id,song);
        JSONArray data=read(context);
        for(int i=0;i<data.length();i++){
            JSONObject item=data.optJSONObject(i);if(item==null)continue;
            String name=item.optString("name");
            if(LocalStorage.reserved(name))continue;
            for(MusicCatalog.Song song:storedSongs(data,name))if(matches(song,q,name))found.putIfAbsent(song.id,song);
        }
        List<MusicCatalog.Song> result=new ArrayList<>(found.values());
        result.sort(java.util.Comparator.comparing((MusicCatalog.Song song)->song.title,String.CASE_INSENSITIVE_ORDER).thenComparing(song->song.id));
        return result;
    }
    // Keep the exact read-only search snapshot used by the UI, so row indices do not drift.
    private static String lastSearchName="";
    private static List<MusicCatalog.Song> lastSearchSongs=new ArrayList<>();
    private static final java.util.Map<String,List<MusicCatalog.Song>> shownMixes=new java.util.HashMap<>();
    public static synchronized JSONObject tracks(Context context,String name) {
        List<MusicCatalog.Song> tracks=songs(context,name);
        if(smart(name))shownMixes.put(name,new ArrayList<>(tracks));
        JSONArray items=new JSONArray();
        if(name!=null&&name.startsWith(SEARCH_PREFIX)){lastSearchName=name;lastSearchSongs=new ArrayList<>(tracks);}
        for(MusicCatalog.Song song:tracks){
            JSONObject item=song.json();
            try{item.put("artist",LocalStorage.subtitle(song));}catch(Exception ignored){}
            items.put(item);
        }
        JSONObject result=result(true,"OK");
        try{result.put("name",LocalStorage.reserved(name)?name:cleanName(name)).put("tracks",items).put("count",items.length());}
        catch(Exception ignored){}
        return result;
    }

    /** Stable, explicit backup format for migration across APK signing changes. */
    public static synchronized String exportJson(Context context) {
        JSONObject root=new JSONObject();
        try{
            root.put("format","levimusic-playlists-1");
            root.put("playlists",read(context));
        }catch(Exception ignored){}
        return root.toString();
    }
    public static synchronized JSONObject importBackup(Context context,String json) {
        if(json==null || json.length()>64_000_000)
            return result(false,"Backup exceeds 4 MB limit");
        try {
            JSONObject root=new JSONObject(json);
            if(!"levimusic-playlists-1".equals(root.optString("format")))
                return result(false,"Unrecognized LeviMusic playlist backup format");
            JSONArray source=root.optJSONArray("playlists");
            if(source==null||source.length()>MAX_PLAYLISTS)
                return result(false,"Invalid playlist count");
            JSONArray clean=new JSONArray();
            java.util.HashSet<String> names=new java.util.HashSet<>();
            int totalSongs=0;
            for(int i=0;i<source.length();i++){
                JSONObject item=source.optJSONObject(i);
                if(item==null)return result(false,"Malformed playlist");
                String name=cleanName(item.optString("name"));
                if(name.isEmpty()||!names.add(name.toLowerCase(Locale.ROOT)))
                    return result(false,"Duplicate or invalid playlist name");
                JSONArray songs=item.optJSONArray("tracks");
                if(songs==null||songs.length()>MAX_TRACKS)
                    return result(false,"Playlist exceeds 5000 songs");
                JSONArray valid=new JSONArray();
                for(int j=0;j<songs.length();j++){
                    JSONObject song=songs.optJSONObject(j);
                    if(song==null)return result(false,"Invalid song data");
                    String id=song.optString("id");
                    if(!id.matches("[A-Za-z0-9_-]{11}")&&!SpotifyLink.isTrackKey(id))continue;
                    String title=song.optString("title");
                    String artist=song.optString("artist");
                    String art=song.optString("art");
                    if(title.length()>200||artist.length()>160||art.length()>600)
                        return result(false,"Invalid song metadata length");
                    if(!art.isEmpty()&&!art.startsWith("https://"))art="";
                    JSONObject cleanSong=new JSONObject();
                    cleanSong.put("id",id);
                    cleanSong.put("title",title);
                    cleanSong.put("artist",artist);
                    cleanSong.put("art",art);
                    cleanSong.put("album",song.optString("album").substring(0,Math.min(200,song.optString("album").length())));
                    cleanSong.put("spotifyId",song.optString("spotifyId").matches("[A-Za-z0-9]{22}")?song.optString("spotifyId"):SpotifyLink.isTrackKey(id)?id.substring(8):"");
                    cleanSong.put("isrc",song.optString("isrc").matches("[A-Za-z0-9]{12}")?song.optString("isrc"):"");
                    cleanSong.put("durationMs",Math.min(Math.max(0,song.optLong("durationMs")),86400000L));
                    cleanSong.put("addedAt",Math.max(0,song.optLong("addedAt")));cleanSong.put("playCount",Math.max(0,song.optInt("playCount")));valid.put(cleanSong);
                    totalSongs++;
                }
                JSONObject p=new JSONObject();
                p.put("name",name).put("tracks",valid);
                clean.put(p);
            }
            if(!write(context,clean))return result(false,"Could not save playlist backup");
            return result(true,"Imported "+clean.length()+" playlists / "+totalSongs+" tracks");
        } catch(Exception error) {
            return result(false,"Invalid JSON backup");
        }
    }

    public static synchronized JSONObject play(Context context,String name,int index) {
        List<MusicCatalog.Song> songs=smart(name)&&shownMixes.containsKey(name)?new ArrayList<>(shownMixes.get(name)):name!=null&&name.startsWith(SEARCH_PREFIX)&&name.equals(lastSearchName)?new ArrayList<>(lastSearchSongs):songs(context,name);
        if(!LocalStorage.allowed(context)&&songs.stream().anyMatch(song->LocalStorage.isId(song.id)))return result(false,"Music access changed; refresh Library");
        if(songs.isEmpty())return result(false,"Playlist is empty");
        if(index<0||index>=songs.size())return result(false,"Invalid track index");
        MusicCatalog.activatePlaylistQueue(songs);
        boolean accepted=PlayerService.play(context,songs.get(index));
        return result(accepted,accepted?"Playback requested":"Could not start player");
    }
    private static JSONObject result(boolean accepted,String message) {
        JSONObject reply=new JSONObject();
        try{reply.put("success",accepted).put("accepted",accepted).put("message",message);}
        catch(Exception ignored){}
        return reply;
    }
}
