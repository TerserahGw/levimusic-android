package com.reaaurelis.levimusic.embedded;

import okhttp3.HttpUrl;
import org.json.JSONArray;
import org.json.JSONObject;
import java.util.*;
import java.util.concurrent.TimeUnit;

/** Declarative HTTPS catalog endpoints or v1 JSON manifests, not arbitrary executable plug-ins.
 * Explicitly enabled by the user; receive only the public text search query.
 * Separate explicit audio consent is required for the optional same-origin playback fallback.
 * Credentials, local files and game state stay outside.
 */
final class CatalogExtensions {
    private static final Map<String,Long> retryAt=new LinkedHashMap<>();
    private static final Set<String> verified=new LinkedHashSet<>();
    private static final Map<String,String> trackOrigins=new LinkedHashMap<>(16,.75f,true);
    private static synchronized void rememberTracks(String url,JSONArray rows){
        for(int i=0;i<Math.min(24,rows.length());i++){
            JSONObject row=rows.optJSONObject(i);if(row==null)continue;
            String id=row.optString("id");if(id.matches("[A-Za-z0-9_-]{11}"))trackOrigins.put(id,url);
        }
        while(trackOrigins.size()>256)trackOrigins.remove(trackOrigins.keySet().iterator().next());
    }
    static String resolve(String id,JSONArray enabled){
        if(enabled==null||Thread.currentThread().isInterrupted())return "";
        String provider;synchronized(CatalogExtensions.class){provider=trackOrigins.get(id);}
        if(provider==null)return "";
        for(int i=0;i<Math.min(3,enabled.length());i++){
            if(provider.equals(endpoint(enabled.optString(i))))return CatalogExtensionClient.resolveExtension(provider,id);
        }
        return "";
    }
    static synchronized void clearOrigins(){trackOrigins.clear();}
    private CatalogExtensions(){}
    static String endpoint(String input){
        if(input==null||input.length()>300)return "";
        HttpUrl url=HttpUrl.parse(input);
        if(url==null||!url.isHttps()||!url.username().isEmpty()||!url.password().isEmpty()||
            url.query()!=null||url.fragment()!=null||input.indexOf('@')>=0||input.indexOf('\\')>=0)return "";
        String host=url.host();
        if(host.equals("localhost")||host.endsWith(".localhost")||host.endsWith(".local")||
            host.indexOf(':')>=0||host.matches("[0-9.]+")||!host.contains("."))return "";
        return url.toString();
    }
    private static synchronized boolean available(String url){
        return System.nanoTime()>=retryAt.getOrDefault(url,Long.MIN_VALUE);
    }
    private static synchronized void failed(String url){
        verified.remove(url);CatalogManifest.invalidate(url);retryAt.put(url,System.nanoTime()+TimeUnit.SECONDS.toNanos(60));
        while(retryAt.size()>16)retryAt.remove(retryAt.keySet().iterator().next());
    }
    static synchronized String status(String value){
        String url=endpoint(value);if(url.isEmpty())return "Invalid HTTPS URL";
        if(!available(url))return "Cooldown (no valid results)";
        return verified.contains(url)?"Catalog response verified":"Not tested";
    }
    static String report(String raw,JSONArray slots){
        try{
            if(slots==null||slots.length()==0)return raw;
            JSONObject root=raw==null||raw.isEmpty()?new JSONObject():new JSONObject(raw);
            JSONArray results=new JSONArray();
            for(int i=0;i<Math.min(3,slots.length());i++){
                String url=slots.optString(i);
                results.put(new JSONObject().put("url",url).put("status",status(url)));
            }
            return root.put("extensionHealth",results).toString();
        }catch(Exception e){return raw;}
    }
    // Explicit manual probe uses a fixed public sample, never the user's search history.
    static String probe(String input){
        String url=endpoint(input);if(url.isEmpty())return "Invalid HTTPS URL";
        CatalogManifest.invalidate(url);
        String original="{\"tracks\":[]}";
        String result=CatalogExtensionClient.searchWithin("music",url,original,System.nanoTime()+TimeUnit.SECONDS.toNanos(12));
        if(Thread.currentThread().isInterrupted())return "Cancelled";
        if(!Objects.equals(result,original))try{
            JSONArray rows=new JSONObject(result).optJSONArray("tracks");
            if(rows!=null&&rows.length()>0){
                synchronized(CatalogExtensions.class){retryAt.remove(url);verified.add(url);while(verified.size()>16)verified.remove(verified.iterator().next());}
                JSONObject spec=CatalogManifest.cached(url,System.nanoTime());
                String version=spec==null?"":spec.optString("version");
                if(!version.matches("[A-Za-z0-9._+-]{1,32}"))version="";
                return spec==null?"Catalog response verified":version.isEmpty()?"Manifest refreshed; catalog verified":"Refreshed v"+version+"; catalog verified";
            }
        }catch(Exception ignored){}
        failed(url);return "No valid results or unavailable";
    }
    static String search(String query,JSONArray slots,String original){
        if(query==null||query.isEmpty()||query.length()>512||query.startsWith("@")||
            query.contains("://")||query.startsWith("spotify:")||slots==null)return original;
        Set<String> seen=new HashSet<>();
        // Try at most two sources in priority order; bound total extra latency.
        int attempts=0;long deadline=System.nanoTime()+TimeUnit.SECONDS.toNanos(12);
        for(int i=0;i<Math.min(3,slots.length());i++){
            if(Thread.currentThread().isInterrupted())return original;
            String url=endpoint(slots.optString(i));
            if(url.isEmpty()||!seen.add(url)||!available(url))continue;
            if(attempts>=2||System.nanoTime()>=deadline)break;
            attempts++;
            String result=CatalogExtensionClient.searchWithin(query,url,original,deadline);
            if(Thread.currentThread().isInterrupted())return original;
            if(!Objects.equals(result,original))try{
                JSONObject response=new JSONObject(result);
                JSONArray rows=response.optJSONArray("tracks");
                if(rows!=null&&rows.length()>0){
                    response.put("source","extension");rememberTracks(url,rows);
                    synchronized(CatalogExtensions.class){retryAt.remove(url);verified.add(url);while(verified.size()>16)verified.remove(verified.iterator().next());}
                    return response.toString();
                }
            }catch(Exception ignored){}
            // A provider that inherited an exhausted shared budget is not necessarily unhealthy.
            if(System.nanoTime()>=deadline)break;
            failed(url);
        }
        return original;
    }
}
