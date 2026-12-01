package com.reaaurelis.levimusic.bridge;
import android.content.Context;
import java.util.*;
import org.json.JSONObject;
/** Single background worker; bounded queue, one active download, retry and pause between tracks. */
final class DownloadQueue {
    private static final java.util.concurrent.ExecutorService IO=java.util.concurrent.Executors.newSingleThreadExecutor();
    private static final ArrayDeque<MusicCatalog.Song> pending=new ArrayDeque<>();
    private static final Set<String> ids=new HashSet<>();
    private static boolean running,paused; private static int done,failed,total; private static String title="",message="Idle";
    static synchronized int add(Context ctx,List<MusicCatalog.Song> songs){
        if(!running&&pending.isEmpty()){done=failed=total=0;message="Queued";}
        int accepted=0;for(MusicCatalog.Song s:songs){if(s!=null&&!LocalStorage.isId(s.id)&&OfflineLibrary.file(ctx,s.id)!=null&&pending.size()<5000&&ids.add(s.id)){pending.add(s);accepted++;total++;}}
        if(!running&&!paused&&!pending.isEmpty()){running=true;Context app=ctx.getApplicationContext();IO.execute(()->work(app==null?ctx:app));}
        return accepted;
    }
    private static void work(Context ctx){
        while(true){MusicCatalog.Song song;synchronized(DownloadQueue.class){if(paused||pending.isEmpty()){running=false;title="";message=paused?"Paused":failed==0?"Completed":"Completed with errors";return;}song=pending.removeFirst();title=song.title;message="Downloading";}
            boolean ok=false;for(int attempt=0;attempt<2;attempt++){try{OfflineLibrary.save(ctx,song);ok=true;break;}catch(Exception e){synchronized(DownloadQueue.class){message="Retrying";}}}
            synchronized(DownloadQueue.class){ids.remove(song.id);if(ok)done++;else failed++;}
        }
    }
    static synchronized void pause(){paused=true;message="Pausing after current track";}
    static synchronized void resume(Context ctx){paused=false;if(!running&&!pending.isEmpty()){running=true;Context app=ctx.getApplicationContext();IO.execute(()->work(app));}}
    static synchronized void cancelPending(){for(MusicCatalog.Song s:pending)ids.remove(s.id);total-=pending.size();pending.clear();paused=false;message=running?"Finishing current track":"Cancelled";}
    static synchronized JSONObject status(){JSONObject j=new JSONObject();try{j.put("state",running?"running":paused?"paused":"done").put("busy",running||!pending.isEmpty()).put("title",title).put("message",message+" · "+(done+failed)+"/"+total+" · "+failed+" failed").put("progress",total==0?0:(done+failed)*100/total).put("pending",pending.size());}catch(Exception ignored){}return j;}
}
