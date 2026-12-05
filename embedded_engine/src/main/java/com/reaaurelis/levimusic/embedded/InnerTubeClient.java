package com.reaaurelis.levimusic.embedded;

import java.io.IOException;
import java.util.concurrent.TimeUnit;
import okhttp3.OkHttpClient;
import okhttp3.RequestBody;
import okhttp3.MediaType;
import org.json.JSONObject;

/** Anonymous public music catalog transport, never a player or credential provider. */
final class InnerTubeClient {
    private static final String ORIGIN="https://music.youtube.com";
    // WEB_REMIX protocol revision; a rejected revision fails closed to NewPipe.
    private static final String VERSION="1.20250219.01.00";
    private final OkHttpClient http;
    InnerTubeClient(){
        http=new OkHttpClient.Builder().connectTimeout(3,TimeUnit.SECONDS)
            .readTimeout(4,TimeUnit.SECONDS).callTimeout(6,TimeUnit.SECONDS)
            .followRedirects(false).followSslRedirects(false).retryOnConnectionFailure(false)
            .connectionPool(new okhttp3.ConnectionPool(2,1,TimeUnit.MINUTES)).build();
    }
    JSONObject request(String endpoint,JSONObject payload,String continuation)throws Exception{
        if(Thread.currentThread().isInterrupted())throw new IOException("Cancelled");
        if(!endpoint.equals("search")&&!endpoint.equals("next")&&!endpoint.equals("browse")&&!endpoint.equals("music/get_search_suggestions"))
            throw new IOException("Unsupported catalog endpoint");
        if(continuation!=null&&continuation.length()>8192)throw new IOException("Invalid continuation");
        JSONObject client=new JSONObject().put("clientName","WEB_REMIX").put("clientVersion",VERSION).put("hl","en");
        payload.put("context",new JSONObject().put("client",client));
        okhttp3.HttpUrl.Builder url=okhttp3.HttpUrl.get(ORIGIN+"/youtubei/v1/"+endpoint).newBuilder()
            .addQueryParameter("prettyPrint","false");
        if(continuation!=null&&!continuation.isEmpty()){
            url.addQueryParameter("continuation",continuation).addQueryParameter("ctoken",continuation);
        }
        okhttp3.Request request=new okhttp3.Request.Builder().url(url.build())
            .header("Origin",ORIGIN).header("Referer",ORIGIN+"/")
            .header("X-YouTube-Client-Name","67").header("X-YouTube-Client-Version",VERSION)
            .post(RequestBody.create(payload.toString(),MediaType.get("application/json; charset=utf-8"))).build();
        try(okhttp3.Response response=http.newCall(request).execute()){
            if(!response.isSuccessful()||response.body()==null)throw new IOException("Catalog HTTP "+response.code());
            if(response.body().contentLength()>2_000_000||response.body().source().request(2_000_001L))
                throw new IOException("Catalog response too large");
            if(Thread.currentThread().isInterrupted())throw new IOException("Cancelled");
            return new JSONObject(response.body().string());
        }
    }
    void cancel(){http.dispatcher().cancelAll();}
    void close(){cancel();http.connectionPool().evictAll();http.dispatcher().executorService().shutdown();}
}
