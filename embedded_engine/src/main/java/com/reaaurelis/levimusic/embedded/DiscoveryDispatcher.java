package com.reaaurelis.levimusic.embedded;
import java.util.concurrent.*;
import org.json.*;
/** Latest-request-wins discovery. Never wait for network on the native playback worker. */
final class DiscoveryDispatcher {
    interface Search {String run(String query,int mode,JSONArray extensions)throws Exception;}
    interface Cancel {void cancel(Thread thread);}
    interface Hints {JSONArray run(String query)throws Exception;}
    private static ThreadPoolExecutor latestWorker(String name){
        return new ThreadPoolExecutor(1,1,0L,TimeUnit.MILLISECONDS,new ArrayBlockingQueue<>(1),r->{Thread t=new Thread(r,name);t.setDaemon(true);return t;});
    }
    private final ThreadPoolExecutor worker=latestWorker("LyraDiscovery");
    private final ThreadPoolExecutor hints=latestWorker("LyraSuggestions");
    private final InnerTubeClient suggestionClient=new InnerTubeClient();
    private final Search search;private final Cancel cancel;private final Hints fallbackHints;
    private volatile Thread searchThread;
    private Future<?> current,suggestion;
    private volatile long generation,hintGeneration;
    private volatile String result="",hintResult="";
    // Beta14 in-flight dedupe: identical request already running joins it
    // (same ticket) instead of cancelling and restarting the network call.
    private String inFlightInput="";private long inFlightTicket;
    private String inFlightHint="";
    private volatile boolean closed;
    DiscoveryDispatcher(Search search,Cancel cancel,Hints fallbackHints){this.search=search;this.cancel=cancel;this.fallbackHints=fallbackHints;}
    synchronized String start(String input)throws Exception{
        if(closed)return "";
        JSONObject req=new JSONObject(input);String q=req.optString("query");int mode=req.optInt("mode");JSONArray slots=req.optJSONArray("extensions"); // legacy "server" field ignored: hosted fallback removed (Beta15)
        final JSONArray extensions=slots==null?new JSONArray():slots;
        if(q.isEmpty()||q.length()>2048)return "";
        if(input.equals(inFlightInput)&&current!=null&&!current.isDone())
            return Long.toString(inFlightTicket);
        long ticket=++generation;result="";inFlightInput=input;inFlightTicket=ticket;
        if(current!=null){current.cancel(true);cancel.cancel(searchThread);worker.purge();}
        current=worker.submit(()->{
            searchThread=Thread.currentThread();
            String data="";
            try{if(!Thread.currentThread().isInterrupted())data=search.run(q,mode,extensions);}catch(Exception|LinkageError ignored){}finally{searchThread=null;}
            synchronized(this){
                if(closed||ticket!=generation||Thread.currentThread().isInterrupted())return;
                try{result=new JSONObject().put("ticket",Long.toString(ticket)).put("result",bounded(data)).toString();}
                catch(Exception e){result="{\"ticket\":"+ticket+",\"result\":{}}";}
            }
        });
        return Long.toString(ticket);
    }
    static JSONObject bounded(String data)throws Exception{
        JSONObject root=data==null||data.isEmpty()?new JSONObject():new JSONObject(data);
        JSONArray rows=root.optJSONArray("tracks");if(rows==null)return root;
        int bytes=0;JSONArray safe=new JSONArray();
        for(int i=0;i<rows.length();i++){JSONObject row=rows.optJSONObject(i);if(row==null)continue;int n=row.toString().getBytes(java.nio.charset.StandardCharsets.UTF_8).length+1;if(bytes+n>850000){root.put("hasMore",false).put("partial",true).put("error","Result size limit reached");break;}safe.put(row);bytes+=n;}
        return root.put("tracks",safe);
    }
    synchronized String poll(){String r=result;result="";return r;}
    synchronized String suggest(String q){
        if(closed||q.length()>180)return "";
        if(q.equals(inFlightHint)&&suggestion!=null&&!suggestion.isDone())return "ok";
        long ticket=++hintGeneration;hintResult="";inFlightHint=q;
        if(suggestion!=null)suggestion.cancel(true);hints.purge();suggestionClient.cancel();
        if(q.trim().length()<2)return "ok";
        suggestion=hints.submit(()->{
            JSONArray rows=new JSONArray();
            try{rows=InnerTubeCatalog.suggestions(suggestionClient.request("music/get_search_suggestions",new JSONObject().put("input",q),null));}catch(Exception|LinkageError ignored){}
            if(rows.length()==0&&!Thread.currentThread().isInterrupted())try{rows=fallbackHints.run(q);}catch(Exception|LinkageError ignored){}
            synchronized(this){if(!closed&&ticket==hintGeneration&&!Thread.currentThread().isInterrupted())try{hintResult=new JSONObject().put("query",q).put("suggestions",rows).toString();}catch(Exception ignored){}}
        });
        return "ok";
    }
    synchronized String pollHints(){String r=hintResult;hintResult="";return r;}
    synchronized void close(){closed=true;++generation;++hintGeneration;if(current!=null){current.cancel(true);cancel.cancel(searchThread);}if(suggestion!=null)suggestion.cancel(true);suggestionClient.close();worker.shutdownNow();hints.shutdownNow();}
}
