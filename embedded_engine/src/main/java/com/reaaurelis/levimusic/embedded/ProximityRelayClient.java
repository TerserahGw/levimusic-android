package com.reaaurelis.levimusic.embedded;

import java.io.ByteArrayOutputStream;
import java.io.InputStream;
import java.net.URI;
import java.nio.charset.StandardCharsets;
import java.util.concurrent.TimeUnit;
import okhttp3.Call;
import okhttp3.MediaType;
import okhttp3.OkHttpClient;
import okhttp3.Request;
import okhttp3.RequestBody;
import okhttp3.Response;
import org.json.JSONObject;

/** One in-flight HTTPS request, isolated from the music playback HTTP client.
 * Endpoint and ticket must come from the trusted native session adapter.
 * No room UI, credentials on disk, cleartext connections, or redirects.
 */
final class ProximityRelayClient {
    private static final MediaType JSON=MediaType.get("application/json; charset=utf-8");
    private static final int MAX_REPLY=40000;
    private static OkHttpClient http;
    private static Call pending;
    private static String result="";
    private static long generation;
    private ProximityRelayClient(){}

    static boolean validEndpoint(String s){
        try{
            URI u=new URI(s);
            return "https".equalsIgnoreCase(u.getScheme())&&u.getHost()!=null
                &&u.getUserInfo()==null&&u.getFragment()==null&&u.getQuery()==null
                &&"/v1/poll".equals(u.getRawPath())&&s.length()<=512;
        }catch(Exception e){return false;}
    }
    static boolean validTicket(String s){return s.length()<=2048&&s.matches("[A-Za-z0-9_-]+\\.[A-Za-z0-9_-]+");}
    private static OkHttpClient client(){
        if(http==null)http=new OkHttpClient.Builder().followRedirects(false).followSslRedirects(false)
            .connectTimeout(2,TimeUnit.SECONDS).readTimeout(3,TimeUnit.SECONDS)
            .writeTimeout(2,TimeUnit.SECONDS).callTimeout(4,TimeUnit.SECONDS)
            .retryOnConnectionFailure(false).build();
        return http;
    }
    private static String status(int code,String data){
        try{return new JSONObject().put("status",code).put("body",data).toString();}
        catch(Exception e){return "";}
    }
    private static synchronized void finish(long g,Call call,int code,String body){
        if(g!=generation||pending!=call)return;
        pending=null;result=status(code,body);
    }
    static synchronized String command(String input){
        try{
            JSONObject j=new JSONObject(input);
            String cmd=j.optString("cmd");
            if("cancel".equals(cmd)){cancel();return "ok";}
            if("result".equals(cmd)){String out=result;result="";return out;}
            if(!"start".equals(cmd)||input.length()>18000)return "";
            if(pending!=null||!result.isEmpty())return "busy";
            String endpoint=j.optString("endpoint"),ticket=j.optString("ticket");
            JSONObject body=j.optJSONObject("body");
            if(!validEndpoint(endpoint)||!validTicket(ticket)||body==null)return "";
            byte[] bytes=body.toString().getBytes(StandardCharsets.UTF_8);
            if(bytes.length>12288)return "";
            Request request=new Request.Builder().url(endpoint).header("Authorization","Bearer "+ticket)
                .header("Accept","application/json").post(RequestBody.create(bytes,JSON)).build();
            final long g=++generation;
            Call call=client().newCall(request);pending=call;
            call.enqueue(new okhttp3.Callback(){
                @Override public void onFailure(Call c,java.io.IOException e){finish(g,c,0,"");}
                @Override public void onResponse(Call c,Response r){
                    try(Response response=r){
                        int code=response.code();
                        if(code!=200||response.body()==null){finish(g,c,code,"");return;}
                        long length=response.body().contentLength();
                        if(length>MAX_REPLY){finish(g,c,0,"");return;}
                        try(InputStream in=response.body().byteStream();ByteArrayOutputStream out=new ByteArrayOutputStream()){
                            byte[] buffer=new byte[4096];int n;
                            while((n=in.read(buffer))!=-1){
                                if(out.size()+n>MAX_REPLY){finish(g,c,0,"");return;}
                                out.write(buffer,0,n);
                            }
                            finish(g,c,code,new String(out.toByteArray(),StandardCharsets.UTF_8));
                        }
                    }catch(Exception e){finish(g,c,0,"");}
                }
            });
            return "ok";
        }catch(Exception e){cancel();return "";}
    }
    static synchronized void cancel(){
        ++generation;
        if(pending!=null)pending.cancel();
        pending=null;result="";
    }
    static synchronized void close(){
        cancel();
        if(http!=null){http.dispatcher().cancelAll();http.connectionPool().evictAll();http.dispatcher().executorService().shutdown();http=null;}
    }
}
