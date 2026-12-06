package com.reaaurelis.levimusic.embedded;
import org.json.*;
import okhttp3.HttpUrl;
import java.util.*;
/** Explicitly requested index fetch; never installs or enables a provider automatically. */
final class CatalogRepository {
    private static Thread worker;
    private static String ready="";
    private static long generation;
    private CatalogRepository(){}
    static JSONArray entries(JSONObject root)throws Exception{
        JSONArray result=new JSONArray();
        if(root==null||!"aurelis.repository.v1".equals(root.optString("schema")))return result;
        JSONArray list=root.optJSONArray("extensions");if(list==null)return result;
        Set<String> seen=new HashSet<>();
        for(int i=0;i<Math.min(100,list.length())&&result.length()<8;i++){
            JSONObject row=list.optJSONObject(i);if(row==null)continue;
            String url=CatalogExtensions.endpoint(row.optString("manifest"));
            String name=row.optString("name").trim(),description=row.optString("description").trim();
            HttpUrl parsed=HttpUrl.parse(url);
            if(parsed==null||!parsed.encodedPath().endsWith(".json")||name.isEmpty()||name.length()>80||description.length()>200||!seen.add(url))continue;
            String version=row.optString("version").trim(),category=row.optString("category").trim();
            result.put(new JSONObject().put("id",url).put("title",name).put("artist",description)
                .put("album",version.length()<=32?version:"").put("kind",category.length()<=40?category:""));
        }
        return result;
    }
    static synchronized String start(String input){return start(input,false);}
    static synchronized String startProbe(String input){return start(input,true);}
    private static synchronized String start(String input,boolean probe){
        String url=CatalogExtensions.endpoint(input);
        if(url.isEmpty()||worker!=null)return "";
        ready="";final long ticket=++generation;
        worker=new Thread(()->{
            String result;
            try{
                if(probe)result=new JSONObject().put("health",CatalogExtensions.probe(url)).toString();
                else{
                    JSONArray rows=entries(HostedCatalogFallback.get(HttpUrl.get(url),true,65536L));
                    result=new JSONObject().put("tracks",rows).put("error",rows.length()==0?"No compatible extensions":"").toString();
                }
            }catch(Exception|LinkageError e){result="{\"tracks\":[],\"error\":\"Repository unavailable\"}";}
            synchronized(CatalogRepository.class){if(ticket==generation){ready=result;worker=null;}}
        },"LyraExtensionRepository");
        worker.setDaemon(true);worker.start();return "started";
    }
    static synchronized String poll(){String out=ready;ready="";return out;}
    static synchronized void cancel(){
        ++generation;ready="";
        if(worker!=null){worker.interrupt();HostedCatalogFallback.cancelThread(worker);worker=null;}
    }
}
