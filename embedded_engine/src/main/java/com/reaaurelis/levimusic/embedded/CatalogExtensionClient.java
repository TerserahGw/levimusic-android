package com.reaaurelis.levimusic.embedded;
import org.json.*;
import okhttp3.*;
import java.util.*;
import java.util.concurrent.TimeUnit;
/** User-enabled catalog extensions only (Beta15): declarative HTTPS
 * endpoints and v1 JSON manifests with SSRF/origin guards. The former
 * hosted Aurelis API fallback (server-supplied api/v1 search/import)
 * was removed; no hosted endpoint is contacted by default. */
final class CatalogExtensionClient {
    private static final OkHttpClient BASE_CLIENT=new OkHttpClient.Builder().connectTimeout(4,TimeUnit.SECONDS).readTimeout(5,TimeUnit.SECONDS).callTimeout(8,TimeUnit.SECONDS).followRedirects(false).retryOnConnectionFailure(false).build();
    private static final OkHttpClient EXTENSION_CLIENT=BASE_CLIENT.newBuilder()
        .dns(host->{
            List<java.net.InetAddress> addresses=Dns.SYSTEM.lookup(host);
            if(addresses.isEmpty())throw new java.net.UnknownHostException("No public address");
            for(java.net.InetAddress address:addresses)if(!publicAddress(address))throw new java.net.UnknownHostException("Non-public extension endpoint");
            return addresses;
        }).proxy(java.net.Proxy.NO_PROXY).connectionPool(new ConnectionPool(2,1,TimeUnit.MINUTES)).build();
    static OkHttpClient audioClient(HttpUrl origin){
        return EXTENSION_CLIENT.newBuilder().callTimeout(0,TimeUnit.SECONDS).readTimeout(15,TimeUnit.SECONDS)
            .addInterceptor(chain->{
                if(!sameOrigin(origin,chain.request().url()))throw new java.io.IOException("External audio origin rejected");
                return chain.proceed(chain.request());
            }).build();
    }
    static boolean sameOrigin(HttpUrl origin,HttpUrl url){
        return origin!=null&&url!=null&&origin.isHttps()&&url.isHttps()&&origin.host().equals(url.host())&&origin.port()==url.port()&&url.username().isEmpty()&&url.password().isEmpty()&&url.fragment()==null;
    }
    static HttpUrl manifestStreamUrl(HttpUrl manifest,JSONObject spec,String id){
        if(!CatalogManifest.valid(spec)||manifest==null||!manifest.isHttps()||id==null||!id.matches("[A-Za-z0-9_-]{11}"))return null;
        String path=spec.optString("streamPath"),param=spec.optString("streamIdParameter","id");
        if(path.length()>180||!path.matches("/[A-Za-z0-9_-]+(?:/[A-Za-z0-9_-]+)*")||!param.matches("[A-Za-z][A-Za-z0-9_]{0,31}"))return null;
        return manifest.newBuilder().encodedPath(path).query(null).fragment(null).addQueryParameter(param,id).build();
    }
    static String streamCandidate(HttpUrl manifest,JSONObject reply){
        if(reply==null||!reply.optBoolean("authorized",false))return "";
        String mime=reply.optString("mime");
        if(!Set.of("audio/mpeg","audio/mp4","audio/aac","audio/ogg","audio/flac","audio/wav","audio/x-wav","audio/webm").contains(mime))return "";
        String raw=reply.optString("url");if(raw.length()>4096)return "";
        HttpUrl audio=HttpUrl.parse(raw);
        if(!sameOrigin(manifest,audio))return "";
        return "lyra-extension:"+audio.toString();
    }
    static String resolveExtension(String manifestUrl,String id){
        try{
            HttpUrl manifest=HttpUrl.parse(manifestUrl);if(manifest==null||!manifest.encodedPath().endsWith(".json"))return "";
            JSONObject spec=CatalogManifest.cached(manifestUrl,System.nanoTime());
            if(spec==null){spec=get(manifest,32768L);CatalogManifest.remember(manifestUrl,spec,System.nanoTime());}
            HttpUrl endpoint=manifestStreamUrl(manifest,spec,id);
            if(endpoint==null||Thread.currentThread().isInterrupted())return "";
            return streamCandidate(manifest,get(endpoint,32768L));
        }catch(Exception|LinkageError e){return "";}
    }
    static boolean publicAddress(java.net.InetAddress a){
        if(a.isAnyLocalAddress()||a.isLoopbackAddress()||a.isLinkLocalAddress()||a.isSiteLocalAddress()||a.isMulticastAddress())return false;
        byte[] b=a.getAddress();
        if(b.length==4){int x=b[0]&255,y=b[1]&255;
            return x>0&&x<224&&x!=10&&x!=127&&!(x==100&&y>=64&&y<=127)&&!(x==169&&y==254)&&!(x==172&&y>=16&&y<=31)&&!(x==192&&y==168)&&!(x==198&&(y==18||y==19))&&!(x==192&&y==0)&&!(x==192&&y==2)&&!(x==198&&y==51&&(b[2]&255)==100)&&!(x==203&&y==0&&(b[2]&255)==113);
        }
        // Require IPv6 global-unicast rather than ULA, link-local, mapped or special-use space.
        return b.length==16&&(b[0]&0xe0)==0x20
            &&!((b[0]&255)==0x20&&(b[1]&255)==0x01&&((b[2]&255)<2||((b[2]&255)==0x0d&&(b[3]&255)==0xb8)))
            &&!((b[0]&255)==0x20&&(b[1]&255)==0x02);
    }
    private static final java.util.concurrent.ConcurrentHashMap<Thread,Call> CALLS=new java.util.concurrent.ConcurrentHashMap<>();
    static void cancelThread(Thread thread){if(thread!=null){Call c=CALLS.get(thread);if(c!=null)c.cancel();}}
    private static final Set<String> YT=Set.of("youtube.com","www.youtube.com","m.youtube.com","music.youtube.com","youtu.be");
    private static String video(HttpUrl url){
        if(url==null||!url.isHttps()||!YT.contains(url.host()))return "";
        String id=url.queryParameter("v");List<String> parts=url.pathSegments();
        if(id==null&&url.host().equals("youtu.be")&&!parts.isEmpty())id=parts.get(0);
        if(id==null&&parts.size()>1&&Set.of("shorts","live","embed").contains(parts.get(0)))id=parts.get(1);
        return id!=null&&id.matches("[A-Za-z0-9_-]{11}")?id:"";
    }
    static String artwork(String id,String supplied,boolean extension){
        // Never let an extension cause the game/WebView to request an arbitrary artwork host.
        if(extension)return id.matches("[A-Za-z0-9_-]{11}")?"https://i.ytimg.com/vi/"+id+"/hqdefault.jpg":"";
        return supplied.startsWith("https://")?supplied:"";
    }
    private static final ThreadLocal<Long> searchDeadline=new ThreadLocal<>();
    static JSONObject get(HttpUrl url,long maxBytes)throws Exception{
        Thread t=Thread.currentThread();if(t.isInterrupted())throw new java.io.IOException("Cancelled");
        Call call=EXTENSION_CLIENT.newCall(new Request.Builder().url(url).get().build());
        Long deadline=searchDeadline.get();
        if(deadline!=null){
            long remaining=deadline-System.nanoTime();
            if(remaining<=0)throw new java.io.IOException("Extension search budget exhausted");
            call.timeout().timeout(Math.min(remaining,TimeUnit.SECONDS.toNanos(8)),TimeUnit.NANOSECONDS);
        }
        CALLS.put(t,call);
        try{if(t.isInterrupted())throw new java.io.IOException("Cancelled");
            try(Response res=call.execute()){
                if(!res.isSuccessful()||res.body()==null||res.body().source().request(maxBytes+1L)||t.isInterrupted())throw new java.io.IOException("Catalog unavailable");
                return new JSONObject(res.body().string());
            }
        }finally{CALLS.remove(t,call);}
    }
    // Manifest v1 is declarative. The search route stays on the exact HTTPS origin;
    // there are no executable expressions, headers, credentials or stream resolvers.
    static HttpUrl manifestSearchUrl(HttpUrl manifest,JSONObject spec,String query){
        if(manifest==null||!manifest.isHttps()||!CatalogManifest.valid(spec))return null;
        String path=spec.optString("searchPath"),param=spec.optString("queryParameter","q");
        if(path.length()>180||!path.matches("/[A-Za-z0-9_-]+(?:/[A-Za-z0-9_-]+)*")||
           !param.matches("[A-Za-z][A-Za-z0-9_]{0,31}")||param.equals("limit"))return null;
        return manifest.newBuilder().encodedPath(path).query(null).fragment(null)
            .addQueryParameter(param,query).addQueryParameter("limit","24").build();
    }
    static String searchWithin(String query,String server,String original,long deadline){
        Long previous=searchDeadline.get();searchDeadline.set(deadline);
        try{return search(query,server,original);}
        finally{if(previous==null)searchDeadline.remove();else searchDeadline.set(previous);}
    }
    // Extension search only: "server" is a user-enabled HTTPS catalog
    // endpoint or .json manifest (validated by CatalogExtensions.endpoint
    // before this is called), never a default hosted service.
    private static String search(String query,String server,String original){
        try{
            if(Thread.currentThread().isInterrupted())return original;
            HttpUrl base=HttpUrl.parse(server);
            if(base==null||!base.isHttps()||!base.username().isEmpty()||!base.password().isEmpty()||base.fragment()!=null||base.query()!=null)return original;
            if(query.startsWith("http://")||query.startsWith("https://"))return original;
            JSONObject root;JSONArray rows;
            HttpUrl url;JSONObject spec=null;
            if(base.encodedPath().endsWith(".json")){
                spec=CatalogManifest.cached(base.toString(),System.nanoTime());
                boolean fresh=spec==null;
                if(fresh)spec=get(base,32768L);
                url=manifestSearchUrl(base,spec,query);
                if(url==null){CatalogManifest.invalidate(base.toString());return original;}
                if(fresh)CatalogManifest.remember(base.toString(),spec,System.nanoTime());
            }else url=base.newBuilder().addPathSegments("api/v1/search").addQueryParameter("provider","youtube").addQueryParameter("q",query).addQueryParameter("limit","24").build();
            root=get(url,2_000_000L);
            rows=spec==null?root.optJSONArray("tracks"):CatalogManifest.rows(spec,root);
            JSONArray out=new JSONArray();Set<String> seen=new HashSet<>();
            if(rows!=null)for(int i=0;i<Math.min(24,rows.length());i++){
                JSONObject row=rows.optJSONObject(i);if(row==null)continue;String id=row.optString("id"),title=row.optString("title",row.optString("name")),artist=row.optString("artist",row.optString("author")),art=row.optString("artwork",row.optString("thumbnail"));
                if(!id.matches("[A-Za-z0-9_-]{11}"))id=video(HttpUrl.parse(row.optString("url")));
                if(id.matches("[A-Za-z0-9_-]{11}")&&!title.isEmpty()&&title.length()<=400&&artist.length()<=350&&art.length()<=1000&&seen.add(id))out.put(new JSONObject().put("id",id).put("title",title).put("artist",artist).put("art",artwork(id,art,true)));
            }
            return out.length()==0?original:new JSONObject().put("ok",true).put("tracks",out).put("name","").put("source","extension").put("hasMore",false).put("partial",rows!=null&&rows.length()>out.length()).toString();
        }catch(Exception|LinkageError e){return original;}
    }
}
