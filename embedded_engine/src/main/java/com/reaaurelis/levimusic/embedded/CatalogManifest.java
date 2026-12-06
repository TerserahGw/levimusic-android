package com.reaaurelis.levimusic.embedded;

import org.json.JSONArray;
import org.json.JSONObject;
import java.util.LinkedHashMap;
import java.util.Map;
import java.util.concurrent.TimeUnit;

/** Bounded declarative response mapping; no script execution, expressions or reflection. */
final class CatalogManifest {
    private static final int MAX_ROWS=24;
    private static final long TTL=TimeUnit.MINUTES.toNanos(5);
    private static final Map<String,Entry> CACHE=new LinkedHashMap<>(8,.75f,true);
    private static final class Entry {
        final JSONObject manifest;
        final long time;
        Entry(JSONObject manifest,long time){this.manifest=manifest;this.time=time;}
    }
    private CatalogManifest(){}
    private static boolean key(String s){return s.matches("[A-Za-z_][A-Za-z0-9_-]{0,63}");}
    private static String field(JSONObject spec,String name,String fallback){
        if(!spec.has(name))return fallback;
        Object value=spec.opt(name);
        return value instanceof String && key((String)value)?(String)value:"";
    }
    static boolean valid(JSONObject spec){
        if(spec==null||!"aurelis.catalog.v1".equals(spec.optString("schema"))||!CatalogScript.valid(spec))return false;
        String path=spec.optString("resultsPath","tracks");
        if(path.length()>195||!path.matches("[A-Za-z_][A-Za-z0-9_-]{0,63}(?:\\.[A-Za-z_][A-Za-z0-9_-]{0,63}){0,2}"))return false;
        return !field(spec,"idField","id").isEmpty()&&!field(spec,"titleField","title").isEmpty()
            &&!field(spec,"artistField","artist").isEmpty()&&!field(spec,"urlField","url").isEmpty();
    }
    static JSONArray rows(JSONObject spec,JSONObject response)throws Exception{
        if(!valid(spec)||response==null)return null;
        String[] path=spec.optString("resultsPath","tracks").split("\\.");
        JSONObject node=response;
        for(int i=0;i<path.length-1;i++){node=node.optJSONObject(path[i]);if(node==null)return null;}
        JSONArray input=node.optJSONArray(path[path.length-1]);
        if(input==null)return null;
        JSONArray result=new JSONArray();
        for(int i=0;i<Math.min(MAX_ROWS,input.length());i++){
            JSONObject row=input.optJSONObject(i);if(row==null)continue;
            String id=row.optString(field(spec,"idField","id"),"");
            String title=row.optString(field(spec,"titleField","title"),"");
            String artist=row.optString(field(spec,"artistField","artist"),"");
            String url=row.optString(field(spec,"urlField","url"),"");
            if(!spec.has("titleField")&&title.isEmpty())title=row.optString("name","");
            if(!spec.has("artistField")&&artist.isEmpty())artist=row.optString("author","");
            if(title.isEmpty()||title.length()>400||artist.length()>350||id.length()>100||url.length()>2048)continue;
            JSONObject mapped=new JSONObject().put("id",id).put("title",title).put("artist",artist).put("url",url);
            if(CatalogScript.run(spec,mapped))result.put(mapped);
        }
        return result;
    }
    static synchronized JSONObject cached(String url,long now){
        Entry e=CACHE.get(url);
        if(e==null)return null;
        if(now-e.time<0||now-e.time>=TTL){CACHE.remove(url);return null;}
        return e.manifest;
    }
    static synchronized void remember(String url,JSONObject manifest,long now){
        if(!valid(manifest))return;
        CACHE.put(url,new Entry(manifest,now));
        while(CACHE.size()>4)CACHE.remove(CACHE.keySet().iterator().next());
    }
    static synchronized void invalidate(String url){CACHE.remove(url);}
}
