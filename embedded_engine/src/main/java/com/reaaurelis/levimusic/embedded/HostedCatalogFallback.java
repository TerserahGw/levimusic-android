package com.reaaurelis.levimusic.embedded;
import org.json.*;
import okhttp3.*;
import java.util.*;
import java.util.concurrent.TimeUnit;
/** Optional existing Aurelis catalog fallback plus public direct-video metadata. */
final class HostedCatalogFallback {
    private static final OkHttpClient CLIENT=new OkHttpClient.Builder().connectTimeout(4,TimeUnit.SECONDS).readTimeout(5,TimeUnit.SECONDS).callTimeout(8,TimeUnit.SECONDS).followRedirects(false).retryOnConnectionFailure(false).build();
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
    private static JSONObject get(HttpUrl url)throws Exception{
        Thread t=Thread.currentThread();if(t.isInterrupted())throw new java.io.IOException("Cancelled");
        Call call=CLIENT.newCall(new Request.Builder().url(url).get().build());CALLS.put(t,call);
        try{if(t.isInterrupted())throw new java.io.IOException("Cancelled");
            try(Response res=call.execute()){
                if(!res.isSuccessful()||res.body()==null||res.body().source().request(2_000_001L)||t.isInterrupted())throw new java.io.IOException("Catalog unavailable");
                return new JSONObject(res.body().string());
            }
        }finally{CALLS.remove(t,call);}
    }
    static String search(String query,String server,String original){
        try{
            if(Thread.currentThread().isInterrupted())return original;
            HttpUrl base=HttpUrl.parse(server);if(base==null||!base.username().isEmpty()||!base.password().isEmpty()||base.fragment()!=null||base.query()!=null)return original;
            if(!base.isHttps()&&!base.host().equals("127.0.0.1")&&!base.host().equals("localhost"))return original;
            HttpUrl link=HttpUrl.parse(query);boolean direct=query.startsWith("http://")||query.startsWith("https://");
            if(direct&&(link==null||!link.isHttps()||!YT.contains(link.host())))return original;
            String list=direct?link.queryParameter("list"):null;
            JSONObject root;String name="";JSONArray rows;
            if(list!=null&&list.matches("[A-Za-z0-9_-]{10,100}")){
                HttpUrl url=base.newBuilder().addPathSegments("api/v1/playlists/import").addQueryParameter("url","https://www.youtube.com/playlist?list="+list).build();
                root=get(url);JSONObject metadata=root.optJSONObject("playlist");if(metadata!=null)name=metadata.optString("title");rows=root.optJSONArray("tracks");
            }else if(direct){
                String id=video(link);if(id.isEmpty())return original;
                HttpUrl url=HttpUrl.get("https://www.youtube.com/oembed").newBuilder().addQueryParameter("url","https://www.youtube.com/watch?v="+id).addQueryParameter("format","json").build();
                root=get(url);rows=new JSONArray().put(new JSONObject().put("id",id).put("title",root.optString("title")).put("artist",root.optString("author_name")).put("artwork",root.optString("thumbnail_url")));
            }else{
                HttpUrl url=base.newBuilder().addPathSegments("api/v1/search").addQueryParameter("provider","youtube").addQueryParameter("q",query).addQueryParameter("limit","24").build();
                root=get(url);rows=root.optJSONArray("tracks");
            }
            JSONArray out=new JSONArray();Set<String> seen=new HashSet<>();
            if(rows!=null)for(int i=0;i<Math.min(direct?2000:24,rows.length());i++){
                JSONObject row=rows.optJSONObject(i);if(row==null)continue;String id=row.optString("id"),title=row.optString("title",row.optString("name")),artist=row.optString("artist",row.optString("author")),art=row.optString("artwork",row.optString("thumbnail"));
                if(!id.matches("[A-Za-z0-9_-]{11}"))id=video(HttpUrl.parse(row.optString("url")));
                if(id.matches("[A-Za-z0-9_-]{11}")&&!title.isEmpty()&&title.length()<=400&&artist.length()<=350&&art.length()<=1000&&seen.add(id))out.put(new JSONObject().put("id",id).put("title",title).put("artist",artist).put("art",art.startsWith("https://")?art:""));
            }
            return out.length()==0?original:new JSONObject().put("ok",true).put("tracks",out).put("name",name).put("source","aurelis").put("hasMore",false).put("partial",rows!=null&&rows.length()>out.length()).toString();
        }catch(Exception|LinkageError e){return original;}
    }
}
