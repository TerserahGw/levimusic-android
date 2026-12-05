package com.reaaurelis.levimusic.embedded;
import org.json.*;
import okhttp3.*;
import java.util.concurrent.TimeUnit;
/** Optional existing Aurelis API catalog fallback; never fetch playback media. */
final class HostedCatalogFallback {
    private static final OkHttpClient CLIENT=new OkHttpClient.Builder().connectTimeout(4,TimeUnit.SECONDS).readTimeout(5,TimeUnit.SECONDS).callTimeout(8,TimeUnit.SECONDS).followRedirects(false).retryOnConnectionFailure(false).build();
    static String search(String query,String server,String original){
        try{
            if(Thread.currentThread().isInterrupted()||query.startsWith("http://")||query.startsWith("https://"))return original;
            HttpUrl base=HttpUrl.parse(server);if(base==null||!base.username().isEmpty()||!base.password().isEmpty()||base.fragment()!=null||base.query()!=null)return original;
            if(!base.isHttps()&&!base.host().equals("127.0.0.1")&&!base.host().equals("localhost"))return original;
            HttpUrl url=base.newBuilder().addPathSegments("api/v1/search").addQueryParameter("provider","youtube").addQueryParameter("q",query).addQueryParameter("limit","24").build();
            try(Response res=CLIENT.newCall(new Request.Builder().url(url).get().build()).execute()){
                if(!res.isSuccessful()||res.body()==null||res.body().source().request(500001L)||Thread.currentThread().isInterrupted())return original;
                JSONObject root=new JSONObject(res.body().string());JSONArray rows=root.optJSONArray("tracks"),out=new JSONArray();java.util.Set<String> seen=new java.util.HashSet<>();
                if(rows!=null)for(int i=0;i<Math.min(24,rows.length());i++){JSONObject row=rows.optJSONObject(i);if(row==null)continue;String id=row.optString("id"),title=row.optString("title"),artist=row.optString("artist"),art=row.optString("artwork");
                    if(id.matches("[A-Za-z0-9_-]{11}")&&!title.isEmpty()&&title.length()<=400&&artist.length()<=350&&art.length()<=1000&&seen.add(id))out.put(new JSONObject().put("id",id).put("title",title).put("artist",artist).put("art",art.startsWith("https://")?art:""));}
                return out.length()==0?original:new JSONObject().put("ok",true).put("tracks",out).put("source","aurelis").put("hasMore",false).toString();
            }
        }catch(Exception|LinkageError e){return original;}
    }
}
