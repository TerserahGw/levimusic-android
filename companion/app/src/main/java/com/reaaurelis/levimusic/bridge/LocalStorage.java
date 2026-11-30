package com.reaaurelis.levimusic.bridge;

import android.Manifest;
import android.content.ContentUris;
import android.content.Context;
import android.content.pm.PackageManager;
import android.database.Cursor;
import android.net.Uri;
import android.os.Build;
import android.os.SystemClock;
import android.provider.MediaStore;
import java.util.*;

/** Read-only MediaStore library. Never copy or delete the user's original audio. */
final class LocalStorage {
    static final String ROOT="Local Storage";
    static final String PREFIX=ROOT+" / ";
    private static final int PAGE=300, MAX=12000;
    private static volatile Map<String,List<MusicCatalog.Song>> playlists=Collections.emptyMap();
    private static volatile Map<String,MusicCatalog.Song> index=Collections.emptyMap();
    private static volatile Map<String,String> sourceFolders=Collections.emptyMap();
    static boolean unknown(String artist){return artist==null||artist.trim().isEmpty()||artist.equalsIgnoreCase("Unknown artist")||artist.equalsIgnoreCase("<unknown>")||artist.equalsIgnoreCase("Unknown");}
    static String source(MusicCatalog.Song song){
        if(isId(song.id))return PREFIX+sourceFolders.getOrDefault(song.id,"Device music");
        return SpotifyLink.isTrackKey(song.id)?"Spotify":"YouTube";
    }
    static String subtitle(MusicCatalog.Song song){
        String source=source(song);
        return unknown(song.artist)?source:isId(song.id)?song.artist+" · "+source:song.artist;
    }
    private static long scanned;
    static String permission(){return Build.VERSION.SDK_INT>=33?"android.permission.READ_MEDIA_AUDIO":Manifest.permission.READ_EXTERNAL_STORAGE;}
    static boolean allowed(Context c){return c.checkSelfPermission(permission())==PackageManager.PERMISSION_GRANTED;}
    static boolean reserved(String name){return name!=null&&(name.startsWith(PlaylistStore.SEARCH_PREFIX)||ROOT.equalsIgnoreCase(name)||name.toLowerCase(Locale.ROOT).startsWith(PREFIX.toLowerCase(Locale.ROOT)));}
    static boolean isId(String id){return id!=null&&id.matches("local_[A-Za-z0-9_-]{16,60}");}
    static void invalidate(){synchronized(LocalStorage.class){scanned=0;}}
    private static String value(Cursor c,int i){String s=c.getString(i);return s==null?"":s.trim();}
    private static String tidy(String s,int n){s=s.replaceAll("[\\p{Cntrl}]"," ").trim();return s.length()>n?s.substring(0,n):s;}
    private static String key(String uri){try{
        byte[] digest=java.security.MessageDigest.getInstance("SHA-256").digest(uri.getBytes(java.nio.charset.StandardCharsets.UTF_8));
        return "local_"+android.util.Base64.encodeToString(digest,android.util.Base64.URL_SAFE|android.util.Base64.NO_PADDING|android.util.Base64.NO_WRAP);
    }catch(Exception e){throw new IllegalStateException(e);}}
    static synchronized void refresh(Context c){
        if(!allowed(c)){playlists=Collections.emptyMap();index=Collections.emptyMap();sourceFolders=Collections.emptyMap();scanned=0;return;}
        long now=SystemClock.elapsedRealtime();
        if(scanned!=0&&now-scanned<15000)return;
        Map<String,MusicCatalog.Song> fresh=new HashMap<>();
        Map<String,String> origins=new HashMap<>();
        TreeMap<String,List<MusicCatalog.Song>> folders=new TreeMap<>(String.CASE_INSENSITIVE_ORDER);
        Uri base=MediaStore.Audio.Media.EXTERNAL_CONTENT_URI;
        String folderColumn=Build.VERSION.SDK_INT>=29?MediaStore.Audio.Media.RELATIVE_PATH:MediaStore.Audio.Media.DATA;
        String[] fields={MediaStore.Audio.Media._ID,MediaStore.Audio.Media.TITLE,MediaStore.Audio.Media.ARTIST,
            MediaStore.Audio.Media.DURATION,MediaStore.Audio.Media.DISPLAY_NAME,folderColumn,MediaStore.Audio.Media.ALBUM};
        try(Cursor cursor=c.getContentResolver().query(base,fields,MediaStore.Audio.Media.IS_MUSIC+"!=0",null,MediaStore.Audio.Media.TITLE+" ASC")){
            if(cursor!=null)while(cursor.moveToNext()&&fresh.size()<MAX){
                long duration=cursor.getLong(3);if(duration<=0)continue;
                Uri uri=ContentUris.withAppendedId(base,cursor.getLong(0));String id=key(uri.toString());
                String title=tidy(value(cursor,1),200);if(title.isEmpty())title=tidy(value(cursor,4),200);if(title.isEmpty())continue;
                String artist=tidy(value(cursor,2),160);if(artist.isEmpty()||artist.equalsIgnoreCase("<unknown>"))artist="Unknown artist";
                String folder=value(cursor,5);
                if(Build.VERSION.SDK_INT<29){int slash=folder.lastIndexOf('/');folder=slash<0?"Music":folder.substring(0,slash);folder=folder.replaceFirst("^/storage/emulated/0/","").replaceFirst("^/sdcard/","");}
                folder=tidy(folder.replaceAll("^/+|/+$",""),140);if(folder.isEmpty())folder="Music";
                MusicCatalog.Song song=new MusicCatalog.Song(id,title,artist,uri.toString(),"",duration,tidy(value(cursor,6),160),null);
                fresh.put(id,song);origins.put(id,folder);folders.computeIfAbsent(folder,k->new ArrayList<>()).add(song);
            }
        }catch(Exception e){android.util.Log.w("LeviMusicLocal","MediaStore scan unavailable");return;}
        Comparator<MusicCatalog.Song> order=Comparator.comparing((MusicCatalog.Song s)->s.title,String.CASE_INSENSITIVE_ORDER).thenComparing(s->s.artist,String.CASE_INSENSITIVE_ORDER).thenComparing(s->s.id);
        LinkedHashMap<String,List<MusicCatalog.Song>> grouped=new LinkedHashMap<>();
        if(!fresh.isEmpty()){
            ArrayList<MusicCatalog.Song> all=new ArrayList<>(fresh.values());all.sort(order);pages(grouped,ROOT,all);
            for(Map.Entry<String,List<MusicCatalog.Song>> entry:folders.entrySet()){entry.getValue().sort(order);pages(grouped,PREFIX+entry.getKey(),entry.getValue());}
        }
        sourceFolders=Collections.unmodifiableMap(origins);index=Collections.unmodifiableMap(fresh);playlists=Collections.unmodifiableMap(grouped);scanned=now;
    }
    private static void pages(Map<String,List<MusicCatalog.Song>> dest,String name,List<MusicCatalog.Song> songs){
        for(int i=0;i<songs.size();i+=PAGE){
            String label=i==0?name:(name.equals(ROOT)?PREFIX+"All songs":name)+" ("+(i/PAGE+1)+")";
            while(dest.containsKey(label))label+=" ";
            dest.put(label,Collections.unmodifiableList(new ArrayList<>(songs.subList(i,Math.min(i+PAGE,songs.size())))));
        }
    }
    static Map<String,List<MusicCatalog.Song>> playlists(Context c){refresh(c);return playlists;}
    static List<MusicCatalog.Song> songs(Context c,String name){refresh(c);List<MusicCatalog.Song> s=playlists.get(name);return s==null?Collections.emptyList():new ArrayList<>(s);}
    static MusicCatalog.Song find(String id){return index.get(id);}
    static String address(Context c,MusicCatalog.Song song)throws java.io.IOException{
        if(!allowed(c))throw new java.io.IOException("Allow music access in Bridge settings");
        if(!isId(song.id)||!song.url.startsWith("content://media/"))throw new java.io.IOException("Invalid local audio");
        return song.url;
    }
}
