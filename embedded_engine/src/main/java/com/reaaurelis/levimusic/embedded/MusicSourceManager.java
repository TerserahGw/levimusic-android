package com.reaaurelis.levimusic.embedded;

import java.util.*;
import java.util.concurrent.TimeUnit;
import org.json.JSONArray;
import org.json.JSONObject;

/** One native-facing search session; no provider lock is held by playback resolution.
 *
 * Beta16 search resilience: an explicit new query resets the InnerTube
 * failure cooldown (the user just asked again; a stale cooldown must
 * not silently skip the music catalog), both providers are always
 * tried before an empty result is returned, and provider errors are
 * surfaced in the result "error" field instead of a bare empty list.
 * The cooldown still gates background radio/candidate lookups. */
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
    private String primaryError="",fallbackError="";
    private boolean fallbackHasMore;
    MusicSourceManager(MusicSource primary,Fallback fallback){this.primary=primary;this.fallback=fallback;}
    private boolean healthy(){return !closed&&System.nanoTime()>=retryAt;}
    private synchronized void failed(){failures=Math.min(4,failures+1);retryAt=System.nanoTime()+TimeUnit.SECONDS.toNanos(10L*failures);}
    private synchronized void recovered(){failures=0;retryAt=0;}
    /** Explicit user query: forget the failure cooldown so InnerTube is
     * tried again immediately instead of being skipped for up to 40s. */
    synchronized void resetCooldown(){failures=0;retryAt=0;}
    private void add(JSONArray rows){
        for(int i=0;i<rows.length()&&accumulated.length()<5000;i++){
            JSONObject t=rows.optJSONObject(i);if(t==null)continue;String id=t.optString("id");
            if(id.isEmpty()||!seen.add(id))continue;
            accumulated.put(t);
        }
    }
    private String result(boolean more,String error)throws Exception{
        if(accumulated.length()==0&&error.isEmpty())
            error=SearchFallback.combine(primaryError,fallbackError,
                "No results from InnerTube or NewPipe");
        return new JSONObject().put("ok",error.isEmpty()).put("tracks",accumulated)
            .put("hasMore",more&&accumulated.length()<5000).put("source",active).put("error",error).toString();
    }
    private String emptyError(){
        return SearchFallback.combine(primaryError,fallbackError,
            "No results from InnerTube or NewPipe");
    }
    void mode(int value){int next=Math.max(0,Math.min(2,value));if(mode==next)return;synchronized(this){if(mode!=next){mode=next;query="";active="";continuation="";accumulated=new JSONArray();seen.clear();}}}
    int preference(){return mode;}
    /** Try the NewPipe fallback. Returns true when it produced rows. */
    private boolean tryFallback(String input,boolean more){
        try{
            String raw=fallback.search(input,more);
            if(raw==null||raw.isEmpty()){
                fallbackError="NewPipe: empty reply";return false;
            }
            JSONObject page=new JSONObject(raw);
            JSONArray tracks=page.optJSONArray("tracks");
            int before=accumulated.length();
            if(tracks!=null)add(tracks);
            if(accumulated.length()>before){active="newpipe";fallbackError="";fallbackHasMore=page.optBoolean("hasMore");return true;}
            String pageError=page.optString("error","");
            fallbackError=pageError.isEmpty()?"NewPipe: no rows":pageError;
            return false;
        }catch(Exception|LinkageError e){
            if(closed||Thread.currentThread().isInterrupted())return false;
            fallbackError=SearchFallback.describe("NewPipe",e);
            return false;
        }
    }
    /** Try the InnerTube primary. Returns true when it produced rows
     * (or a valid continuation page for an existing session). */
    private boolean tryPrimary(String input,boolean more){
        try{
            String previous=continuation;
            InnerTubeCatalog.Page page=primary.search(input,more?continuation:null);
            if(closed||Thread.currentThread().isInterrupted())return false;
            if(page.tracks.length()==0&&!more)
                throw new java.io.IOException("InnerTube returned no rows");
            int before=accumulated.length();add(page.tracks);active=primary.name();continuation=page.continuation;
            recovered();primaryError="";
            if(continuation.equals(previous)||before==accumulated.length())continuation="";
            if(accumulated.length()==before&&accumulated.length()==0){
                primaryError="InnerTube: no usable rows";return false;
            }
            return true;
        }catch(Exception|LinkageError e){
            if(closed||Thread.currentThread().isInterrupted())return false;
            failed();
            primaryError=SearchFallback.describe("InnerTube",e);
            // Start an independent NewPipe session on a failed music continuation.
            active="newpipe";continuation="";
            return false;
        }
    }
    synchronized String search(String input,boolean more)throws Exception{
        if(closed||Thread.currentThread().isInterrupted())return "";
        if(!more){
            query=input;continuation="";active="";accumulated=new JSONArray();seen.clear();
            primaryError="";fallbackError="";
            // Beta16: explicit new query bypasses/resets the cooldown.
            resetCooldown();
        }
        else if(!query.equals(input)||active.isEmpty())return result(false,"stale search");
        if(more){
            if(active.equals(primary.name())){
                if(continuation.isEmpty())return result(false,"");
                if(tryPrimary(input,true))
                    return result(!continuation.isEmpty(),"");
                // Failed music continuation: fresh NewPipe session below.
                more=false;
            }else{
                boolean grew=tryFallback(input,true);
                // Empty continuation ends paging; rows already shown stay.
                return result(grew&&fallbackHasMore,"");
            }
        }
        // Fresh search: preferred provider first, the other provider
        // second -- never return empty without trying both.
        if(mode==2){
            if(tryFallback(input,false))return result(fallbackHasMore,"");
            if(closed||Thread.currentThread().isInterrupted())return "";
            if(tryPrimary(input,false))return result(!continuation.isEmpty(),"");
            return result(false,emptyError());
        }
        if(tryPrimary(input,false))return result(!continuation.isEmpty(),"");
        if(closed||Thread.currentThread().isInterrupted())return "";
        if(tryFallback(input,false))return result(fallbackHasMore,"");
        return result(false,emptyError());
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
