package com.reaaurelis.levimusic.embedded;
import java.util.*;
import org.json.*;
/** Typed public catalog with bounded independent continuations. No playback URL access. */
final class CatalogExplorer {
    private final InnerTubeClient client;
    private final LinkedHashMap<String,Session> sessions=new LinkedHashMap<>(8,.75f,true);
    private static final class Session {
        final JSONArray rows=new JSONArray();final Set<String> seen=new HashSet<>();
        String cursor="",title="";long time=System.nanoTime();
    }
    CatalogExplorer(InnerTubeClient client){this.client=client;}
    static String filter(String category){
        switch(category){
            case "songs":return "EgWKAQIIAWoKEAkQChAFEAMQBA%3D%3D";
            case "videos":return "EgWKAQIQAWoKEAkQChAFEAMQBA%3D%3D";
            case "albums":return "EgWKAQIYAWoKEAkQChAFEAMQBA%3D%3D";
            case "artists":return "EgWKAQIgAWoKEAkQChAFEAMQBA%3D%3D";
            case "playlists":return "EgWKAQIoAWoKEAkQChAFEAMQBA%3D%3D";
            default:return "";
        }
    }
    synchronized String query(String input,boolean more)throws Exception{
        boolean browse=input.startsWith("@browse:");String kind,term;
        if(browse){kind="browse";term=input.substring(8);if(InnerTubeCatalog.entityKind(term).isEmpty())return empty("Invalid collection");}
        else {
            if(!input.startsWith("@cat:"))return empty("Invalid category");
            int at=input.indexOf(':',5);if(at<0)return empty("Invalid category");
            kind=input.substring(5,at);term=input.substring(at+1).trim();
            if(filter(kind).isEmpty()||term.isEmpty()||term.length()>512)return empty("Invalid search");
        }
        Session x=more?sessions.get(input):new Session();
        if(x==null||more&&(x.cursor.isEmpty()||System.nanoTime()-x.time>java.util.concurrent.TimeUnit.MINUTES.toNanos(10)))return empty("Search expired; refresh");
        String cursor=x.cursor;
        JSONObject request=browse?new JSONObject().put("browseId",term):new JSONObject().put("query",term).put("params",filter(kind));
        InnerTubeCatalog.Page page=InnerTubeCatalog.parse(client.request(browse?"browse":"search",request,more?cursor:null),kind);
        if(Thread.currentThread().isInterrupted())return "";
        int old=x.rows.length();
        for(int i=0;i<page.tracks.length()&&x.rows.length()<2000;i++){
            JSONObject row=page.tracks.optJSONObject(i);if(row!=null&&x.seen.add(row.optString("id")))x.rows.put(row);
        }
        if(!page.title.isEmpty())x.title=page.title;
        x.cursor=page.continuation;
        if(cursor.equals(x.cursor)||old==x.rows.length()||x.rows.length()>=2000)x.cursor="";
        x.time=System.nanoTime();
        sessions.put(input,x);while(sessions.size()>6)sessions.remove(sessions.keySet().iterator().next());
        return new JSONObject().put("ok",true).put("tracks",x.rows).put("name",x.title)
            .put("source","ytmusic").put("hasMore",!x.cursor.isEmpty()).toString();
    }
    static String empty(String error)throws Exception{return new JSONObject().put("ok",false).put("tracks",new JSONArray()).put("error",error).put("hasMore",false).toString();}
}
