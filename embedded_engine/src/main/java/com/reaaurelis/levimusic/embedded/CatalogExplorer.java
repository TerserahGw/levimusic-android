package com.reaaurelis.levimusic.embedded;
import java.util.*;
import org.json.*;
/** Typed public catalog with bounded independent continuations. No playback URL access. */
final class CatalogExplorer {
    private final InnerTubeClient client;
    private final LinkedHashMap<String,Session> sessions=new LinkedHashMap<>(8,.75f,true);
    private static final class Session {
        final JSONArray rows=new JSONArray();final Set<String> seen=new HashSet<>();
        String cursor="",title="",subtitle="",art="";long time=System.nanoTime();
    }
    CatalogExplorer(InnerTubeClient client){this.client=client;}
    static String filter(String category){
        switch(category){
            case "songs":return "EgWKAQIIAWoMEA4QChADEAQQCRAF";
            case "videos":return "EgWKAQIQAWoMEA4QChADEAQQCRAF";
            case "albums":return "EgWKAQIYAWoMEA4QChADEAQQCRAF";
            case "artists":return "EgWKAQIgAWoMEA4QChADEAQQCRAF";
            case "playlists":return "Eg-KAQwIABAAGAAgACgBMABqChAEEAMQCRAFEAo%3D";
            default:return "";
        }
    }
    synchronized void invalidate(String input){sessions.remove(input);}
    synchronized String query(String input,boolean more)throws Exception{
        boolean browse=input.startsWith("@browse:");String kind,term;
        if(browse){kind="browse";term=input.substring(8);if(InnerTubeCatalog.entityKind(term).isEmpty())return empty("Invalid collection");}
        else {
            if(!input.startsWith("@cat:"))return empty("Invalid category");
            int at=input.indexOf(':',5);if(at<0)return empty("Invalid category");
            kind=input.substring(5,at);term=input.substring(at+1).trim();
            if(filter(kind).isEmpty()||term.isEmpty()||term.length()>512)return empty("Invalid search");
        }
        Session cached=sessions.get(input);
        if(!more&&cached!=null&&cached.rows.length()>0&&System.nanoTime()-cached.time<java.util.concurrent.TimeUnit.MINUTES.toNanos(2))return response(cached);
        Session x=more?cached:new Session();
        if(x==null||more&&(x.cursor.isEmpty()||System.nanoTime()-x.time>java.util.concurrent.TimeUnit.MINUTES.toNanos(10)))return empty("Search expired; refresh");
        String cursor=x.cursor;
        JSONObject request;
        if(browse){int split=term.indexOf('~');request=new JSONObject().put("browseId",split<0?term:term.substring(0,split));if(split>=0)request.put("params",term.substring(split+1));}
        else request=new JSONObject().put("query",term).put("params",filter(kind));
        InnerTubeCatalog.Page page=InnerTubeCatalog.parse(client.request(browse?"browse":"search",request,more?cursor:null),kind);
        if(Thread.currentThread().isInterrupted())return "";
        int old=x.rows.length();
        for(int i=0;i<page.tracks.length()&&x.rows.length()<2000;i++){
            JSONObject row=page.tracks.optJSONObject(i);if(row!=null&&x.seen.add(row.optString("id")))x.rows.put(row);
        }
        if(!page.title.isEmpty())x.title=page.title;
        if(!page.subtitle.isEmpty())x.subtitle=page.subtitle;if(!page.art.isEmpty())x.art=page.art;
        x.cursor=page.continuation;
        if(!x.cursor.isEmpty()&&(cursor.equals(x.cursor)||old==x.rows.length()||x.rows.length()>=2000)){sessions.remove(input);return empty("Collection continuation incomplete; refresh to retry");}
        x.time=System.nanoTime();
        sessions.put(input,x);
        long cutoff=System.nanoTime()-java.util.concurrent.TimeUnit.MINUTES.toNanos(10);
        sessions.entrySet().removeIf(e->!e.getKey().equals(input)&&e.getValue().time<cutoff);
        int total=0;for(Session s:sessions.values())total+=s.rows.length();
        while(sessions.size()>1&&(sessions.size()>6||total>4000)){
            String oldest=sessions.keySet().iterator().next();if(oldest.equals(input))break;
            total-=sessions.remove(oldest).rows.length();
        }
        return response(x);
    }
    private static String response(Session x)throws Exception{return new JSONObject().put("ok",true).put("tracks",x.rows).put("name",x.title)
            .put("subtitle",x.subtitle).put("art",x.art).put("source","ytmusic").put("hasMore",!x.cursor.isEmpty()).toString();
    }
    static String empty(String error)throws Exception{return new JSONObject().put("ok",false).put("tracks",new JSONArray()).put("error",error).put("hasMore",false).toString();}
}
