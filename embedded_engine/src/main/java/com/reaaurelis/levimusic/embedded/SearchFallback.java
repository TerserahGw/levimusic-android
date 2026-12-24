package com.reaaurelis.levimusic.embedded;

import java.util.ArrayList;
import java.util.LinkedHashSet;
import java.util.List;
import org.json.JSONArray;
import org.json.JSONObject;

/** Pure helpers for embedded search resilience (Beta16).
 *
 * Beta15 removed the hosted Aurelis fallback, which exposed that the
 * embedded path can return empty on a device (InnerTube rejected and/or
 * NewPipe extraction failing). Search must therefore never hand the UI
 * a bare empty result: both embedded providers are tried (in alternate
 * order on retry), a typed alternate is tried for plain queries, and
 * the real provider errors travel in the result's "error" field so the
 * failure is diagnosable instead of a silent "no results".
 *
 * No Android or I/O here, so every decision is unit-testable. */
final class SearchFallback {
    private SearchFallback(){}

    static boolean hasRows(String raw){
        if(raw==null||raw.isEmpty())return false;
        try{
            JSONArray rows=new JSONObject(raw).optJSONArray("tracks");
            return rows!=null&&rows.length()>0;
        }catch(Exception e){return false;}
    }

    static String errorOf(String raw){
        if(raw==null||raw.isEmpty())return "";
        try{return new JSONObject(raw).optString("error","").trim();}
        catch(Exception e){return "";}
    }

    /** Short, safe provider error: exception type + bounded message,
     * with any URL stripped (messages can embed request URLs). */
    static String describe(String provider,Throwable e){
        if(e==null)return provider+" unavailable";
        String message=e.getMessage();
        if(message==null)message="";
        message=message.replaceAll("https?://\\S+","<url>")
                       .replaceAll("\\s+"," ").trim();
        if(message.length()>140)message=message.substring(0,140);
        String type=e.getClass().getSimpleName();
        return provider+": "+type+(message.isEmpty()?"":": "+message);
    }

    /** Join distinct provider errors into one bounded diagnostics line. */
    static String combine(String... errors){
        LinkedHashSet<String> seen=new LinkedHashSet<>();
        if(errors!=null)for(String error:errors){
            if(error==null)continue;
            String trimmed=error.trim();
            if(!trimmed.isEmpty())seen.add(trimmed);
        }
        String joined=String.join(" | ",seen);
        return joined.length()>400?joined.substring(0,400):joined;
    }

    static String emptyResult(String error){
        try{
            return new JSONObject().put("ok",false).put("tracks",new JSONArray())
                .put("hasMore",false)
                .put("error",error==null||error.isEmpty()
                    ?"Search unavailable or no results":error).toString();
        }catch(Exception e){return "";}
    }

    /** Guarantee an empty result still carries a real error. A result
     * with rows is returned untouched. */
    static String ensureError(String raw,String fallbackError){
        if(hasRows(raw))return raw;
        String error=combine(errorOf(raw),fallbackError);
        return emptyResult(error);
    }

    /** Typed alternate for a plain query: songs for Auto/music modes,
     * videos when the user prefers video discovery (mode 2). The typed
     * route itself tries InnerTube and NewPipe, so this is a genuinely
     * different filter/endpoint pair from the plain manager search. */
    static String typedAlternate(String query,int mode){
        if(query==null)return "";
        String q=query.trim();
        if(q.isEmpty()||q.startsWith("@")||q.contains("://")
                ||q.startsWith("spotify:"))return "";
        return "@cat:"+(mode==2?"videos":"songs")+":"+q;
    }

    /** Alternate typed category for an already-typed query
     * (songs <-> videos); other categories have no safe alternate. */
    static String typedCategoryAlternate(String typedQuery){
        if(typedQuery==null)return "";
        if(typedQuery.startsWith("@cat:songs:"))
            return "@cat:videos:"+typedQuery.substring(11);
        if(typedQuery.startsWith("@cat:videos:"))
            return "@cat:songs:"+typedQuery.substring(12);
        return "";
    }

    /** Provider order for a typed search. The first pass follows the
     * user's preference; the alternate pass flips it so an empty first
     * pass is retried against the other provider first. Continuations
     * stay with the provider that produced the cursor when known, but
     * still try the other provider instead of returning empty. */
    static List<String> providerOrder(boolean preferPipe,boolean flipped,
                                      String previous,boolean more){
        List<String> order=new ArrayList<>(2);
        if(more&&previous!=null&&!previous.isEmpty()){
            order.add(previous);
            order.add(previous.equals("newpipe")?"ytmusic":"newpipe");
            return order;
        }
        boolean pipeFirst=preferPipe^flipped;
        order.add(pipeFirst?"newpipe":"ytmusic");
        order.add(pipeFirst?"ytmusic":"newpipe");
        return order;
    }
}
