package com.reaaurelis.levimusic.embedded;

import java.util.*;
import java.util.concurrent.TimeUnit;
import org.json.JSONArray;
import org.json.JSONObject;

/** One native-facing search session; no provider lock is held by playback resolution. */
final class MusicSourceManager {
    interface Fallback { String search(String query,boolean more)throws Exception; }
    private final MusicSource primary;
    private final Fallback fallback;
    private String query="",continuation="",active="";
    private JSONArray accumulated=new JSONArray();
    private final Set<String> seen=new HashSet<>();
    private volatile long retryAt;
    private volatile int mode; // 0 Auto, 1 prefer music explicitly, 2 prefer video
    private int failures;
    private volatile boolean closed;
    MusicSourceManager(MusicSource primary,Fallback fallback){this.primary=primary;this.fallback=fallback;}
    private boolean healthy(){return !closed&&System.nanoTime()>=retryAt;}
    private synchronized void failed(){failures=Math.min(4,failures+1);retryAt=System.nanoTime()+TimeUnit.SECONDS.toNanos(10L*failures);}
    private synchronized void recovered(){failures=0;retryAt=0;}
    private void add(JSONArray rows){
        for(int i=0;i<rows.length()&&accumulated.length()<5000;i++){
            JSONObject t=rows.optJSONObject(i);if(t==null)continue;String id=t.optString("id");
            if(id.isEmpty()||!seen.add(id))continue;
            accumulated.put(t);
        }
    }
    private String result(boolean more,String error)throws Exception{
        return new JSONObject().put("ok",error.isEmpty()).put("tracks",accumulated)
            .put("hasMore",more&&accumulated.length()<5000).put("source",active).put("error",error).toString();
    }
    void mode(int value){int next=Math.max(0,Math.min(2,value));if(mode==next)return;synchronized(this){if(mode!=next){mode=next;query="";active="";continuation="";accumulated=new JSONArray();seen.clear();}}}
    int preference(){return mode;}
    synchronized String search(String input,boolean more)throws Exception{
        if(closed||Thread.currentThread().isInterrupted())return "";
        if(!more){query=input;continuation="";active="";accumulated=new JSONArray();seen.clear();}
        else if(!query.equals(input)||active.isEmpty())return result(false,"stale search");
        if(!more&&mode==2){
            try{
                String raw=fallback.search(input,false);
                if(raw!=null&&!raw.isEmpty()){
                    JSONObject page=new JSONObject(raw);JSONArray tracks=page.optJSONArray("tracks");
                    if(tracks!=null&&tracks.length()>0){active="newpipe";add(tracks);return result(page.optBoolean("hasMore"),"");}
                }
            }catch(Exception|LinkageError ignored){}
        }
        if((!more&&(mode==1||healthy()))||(more&&active.equals(primary.name())&&!continuation.isEmpty())){
            try{
                String previous=continuation;
                InnerTubeCatalog.Page page=primary.search(input,more?continuation:null);
                if(closed||Thread.currentThread().isInterrupted())return "";
                if(page.tracks.length()==0&&!more)throw new java.io.IOException("No music rows");
                int before=accumulated.length();add(page.tracks);active=primary.name();continuation=page.continuation;
                recovered();
                if(continuation.equals(previous)||before==accumulated.length())continuation="";
                return result(!continuation.isEmpty(),"");
            }catch(Exception|LinkageError e){
                if(closed||Thread.currentThread().isInterrupted())return "";
                failed();
                // Start an independent NewPipe session on a failed music continuation.
                active="newpipe";continuation="";
                more=false;
            }
        }else if(more&&active.equals(primary.name()))return result(false,"");
        try{
            String raw=fallback.search(input,more);
            if(raw==null||raw.isEmpty())return result(false,"fallback unavailable");
            JSONObject page=new JSONObject(raw);active="newpipe";
            JSONArray tracks=page.optJSONArray("tracks");int before=accumulated.length();if(tracks!=null)add(tracks);
            // A repeated or empty continuation must terminate; otherwise scrolling can loop forever.
            return result(page.optBoolean("hasMore")&&accumulated.length()>before,"");
        }catch(Exception|LinkageError e){return result(false,"fallback unavailable");}
    }
    JSONArray radio(String seed){
        if(closed||mode==2||!healthy()||Thread.currentThread().isInterrupted())return new JSONArray();
        try{
            JSONArray raw=primary.radio(seed).tracks, out=new JSONArray();
            Set<String> unique=new HashSet<>();unique.add(seed);
            for(int i=0;i<raw.length()&&out.length()<24;i++){JSONObject row=raw.optJSONObject(i);if(row!=null&&unique.add(row.optString("id")))out.put(row);}
            if(out.length()>0)recovered();
            return out;
        }catch(Exception|LinkageError e){if(!closed&&!Thread.currentThread().isInterrupted())failed();return new JSONArray();}
    }
    JSONArray musicCandidates(String input){
        if(closed||mode==2||!healthy()||Thread.currentThread().isInterrupted())return new JSONArray();
        try{return primary.search(input,null).tracks;}
        catch(Exception|LinkageError e){if(!closed&&!Thread.currentThread().isInterrupted())failed();return new JSONArray();}
    }
    void close(){closed=true;}
}
