package com.reaaurelis.levimusic.bridge;

import android.annotation.SuppressLint;
import android.app.Activity;
import android.content.Context;
import android.net.Uri;
import android.os.Handler;
import android.os.Looper;
import android.view.ViewGroup;
import android.webkit.*;
import androidx.webkit.WebViewCompat;
import androidx.webkit.WebViewFeature;
import org.json.*;
import java.io.*;
import java.nio.charset.StandardCharsets;
import java.util.*;
import java.util.concurrent.*;
import java.util.concurrent.atomic.AtomicInteger;

/** Process-local experimental Spotify Web Player host. No audio extraction or ad filtering. */
final class SpotifyWebEngine {
    private static final Handler MAIN=new Handler(Looper.getMainLooper());
    private static final AtomicInteger IDS=new AtomicInteger();
    private static final ConcurrentHashMap<Integer,CompletableFuture<Object>> PENDING=new ConcurrentHashMap<>();
    private static volatile boolean ready;
    private static volatile JSONObject state;
    private static volatile String error="Open Spotify in Bridge Settings and sign in.";
    private static WebView web;
    private static String script;
    private static volatile JSONObject operations;
    private SpotifyWebEngine(){}
    static boolean ready(){return ready;}
    static String message(){return error;}
    static JSONObject state(){return state;}
    private static String asset(Context c,String path) throws Exception{
        try(InputStream in=c.getAssets().open(path);ByteArrayOutputStream out=new ByteArrayOutputStream()){
            byte[] buf=new byte[8192];int n;
            while((n=in.read(buf))!=-1){if(out.size()+n>1_000_000)throw new IOException("Asset too large");out.write(buf,0,n);}
            return new String(out.toByteArray(),StandardCharsets.UTF_8);
        }
    }
    private static boolean origin(Uri u){
        return u!=null&&"https".equals(u.getScheme())&&"open.spotify.com".equals(u.getHost())&&
            (u.getPort()==-1||u.getPort()==443);
    }
    private static void reset(String note){
        ready=false;state=null;error=note;
        for(CompletableFuture<Object> f:PENDING.values())f.completeExceptionally(new IOException(note));
        PENDING.clear();
    }
    @SuppressLint("SetJavaScriptEnabled")
    static void show(Activity a,ViewGroup parent) throws Exception {
        if(Looper.myLooper()!=Looper.getMainLooper())throw new IllegalStateException("UI thread required");
        if(web==null){
            if(!WebViewFeature.isFeatureSupported(WebViewFeature.WEB_MESSAGE_LISTENER))
                throw new IOException("Update Android System WebView");
            Context c=a.getApplicationContext();
            script=asset(c,"spotify/player-bridge.js");
            operations=new JSONObject(asset(c,"spotify/operations.json"));
            web=new WebView(c);
            WebSettings s=web.getSettings();
            s.setJavaScriptEnabled(true);s.setDomStorageEnabled(true);
            s.setMediaPlaybackRequiresUserGesture(false);
            s.setAllowFileAccess(false);s.setAllowContentAccess(false);
            s.setMixedContentMode(WebSettings.MIXED_CONTENT_NEVER_ALLOW);
            s.setUseWideViewPort(true);s.setLoadWithOverviewMode(true);
            // Request desktop layout, since Spotify's mobile web player may offer the app only.
            String ua=s.getUserAgentString().replace(" Mobile","").replace("; wv","");
            s.setUserAgentString(ua);
            CookieManager.getInstance().setAcceptCookie(true);
            CookieManager.getInstance().setAcceptThirdPartyCookies(web,true);
            WebViewCompat.addWebMessageListener(web,"MyspotiHost",Collections.singleton("https://open.spotify.com"),
                (view,msg,source,isMain,reply)->{
                    if(view!=web||!isMain||!origin(source))return;
                    String raw=msg.getData();
                    if(raw==null||raw.length()>4_000_000)return;
                    try{
                        JSONObject j=new JSONObject(raw);
                        switch(j.optString("type")){
                            case "ready":ready=true;error="Spotify Web Player ready";break;
                            case "state":state=j.optJSONObject("state");break;
                            case "error":reset("Spotify player unavailable: "+j.optString("error"));break;
                            case "result":
                                CompletableFuture<Object> future=PENDING.remove(j.optInt("id",-1));
                                if(future!=null){
                                    if(j.optBoolean("ok"))future.complete(j.opt("value"));
                                    else future.completeExceptionally(new IOException(j.optString("error","Spotify rejected request")));
                                }break;
                        }
                    }catch(Exception ignored){}
                });
            web.setWebChromeClient(new WebChromeClient(){
                @Override public void onPermissionRequest(PermissionRequest request){
                    MAIN.post(()->{
                        if(origin(request.getOrigin())&&Arrays.asList(request.getResources()).contains(PermissionRequest.RESOURCE_PROTECTED_MEDIA_ID))
                            request.grant(new String[]{PermissionRequest.RESOURCE_PROTECTED_MEDIA_ID});
                        else request.deny();
                    });
                }
            });
            web.setWebViewClient(new WebViewClient(){
                @Override public boolean shouldOverrideUrlLoading(WebView v,WebResourceRequest req){
                    if(!req.isForMainFrame())return false;
                    Uri u=req.getUrl();String h=u.getHost();
                    return !"https".equals(u.getScheme())||h==null||
                        !(h.equals("spotify.com")||h.endsWith(".spotify.com"));
                }
                @Override public void onPageStarted(WebView v,String url,android.graphics.Bitmap icon){
                    reset("Loading Spotify; sign in if requested");
                }
                @Override public void onPageFinished(WebView v,String url){
                    if(v==web&&origin(Uri.parse(url)))v.evaluateJavascript("window.__mspReannounce=true;"+script,null);
                }
                @Override public boolean onRenderProcessGone(WebView v,RenderProcessGoneDetail detail){
                    reset("Spotify WebView stopped; reopen Settings");
                    if(v.getParent() instanceof ViewGroup)((ViewGroup)v.getParent()).removeView(v);
                    v.destroy();if(v==web)web=null;return true;
                }
            });
            web.loadUrl("https://open.spotify.com/");
        }
        if(web.getParent() instanceof ViewGroup)((ViewGroup)web.getParent()).removeView(web);
        parent.addView(web,new ViewGroup.LayoutParams(-1,-1));
    }
    static void detach(){
        if(web!=null&&web.getParent() instanceof ViewGroup)((ViewGroup)web.getParent()).removeView(web);
    }
    static void close(){
        MAIN.post(()->{
            reset("Spotify disconnected");
            if(web!=null){detach();web.destroy();web=null;}
        });
    }
    static Object call(String method,JSONObject args,int seconds) throws Exception{
        if(Looper.myLooper()==Looper.getMainLooper())throw new IllegalStateException("Use worker thread");
        if(!ready)throw new IOException(message());
        int id=IDS.incrementAndGet();
        CompletableFuture<Object> pending=new CompletableFuture<>();
        PENDING.put(id,pending);
        MAIN.post(()->{
            if(web==null||!ready||!origin(Uri.parse(web.getUrl()==null?"":web.getUrl()))){
                pending.completeExceptionally(new IOException("Spotify session not ready"));return;
            }
            web.evaluateJavascript("window.Myspoti.call("+id+","+JSONObject.quote(method)+","+args.toString()+").catch(()=>{})",null);
        });
        try{return pending.get(seconds,TimeUnit.SECONDS);}
        catch(ExecutionException e){throw new IOException(e.getCause().getMessage(),e.getCause());}
        catch(TimeoutException e){throw new IOException("Spotify request timed out",e);}
        finally{PENDING.remove(id);}
    }
    static void command(String method,JSONObject args){
        MAIN.post(()->{
            if(web!=null&&ready&&origin(Uri.parse(web.getUrl()==null?"":web.getUrl())))
                web.evaluateJavascript("window.Myspoti.call("+IDS.incrementAndGet()+","+JSONObject.quote(method)+","+args.toString()+").catch(()=>{})",null);
        });
    }
    private static JSONObject gql(String name,JSONObject variables) throws Exception{
        if(!ready||operations==null)throw new IOException(message());
        JSONObject op=operations.getJSONObject(name);
        Object result=call("gql.query",new JSONObject().put("name",name).put("hash",op.getString("hash")).put("variables",variables),18);
        if(!(result instanceof JSONObject))throw new IOException("Spotify catalog returned no data");
        JSONObject root=(JSONObject)result;
        if(root.optJSONArray("errors")!=null&&root.optJSONArray("errors").length()>0)
            throw new IOException("Spotify catalog rejected request; operation may have changed");
        return root;
    }
    private static JSONObject obj(JSONObject j,String... path){
        for(String k:path){if(j==null)return null;j=j.optJSONObject(k);}return j;
    }
    private static JSONArray arr(JSONObject j,String key){return j==null?null:j.optJSONArray(key);}
    private static void artists(StringBuilder a,JSONObject node){
        JSONArray list=arr(node,"items");
        if(list==null)return;
        for(int i=0;i<list.length();i++){
            JSONObject item=list.optJSONObject(i),profile=obj(item,"profile");
            String n=profile!=null?profile.optString("name"):item==null?"":item.optString("name");
            if(!n.isEmpty()){if(a.length()>0)a.append(", ");a.append(n);}
        }
    }
    private static MusicCatalog.Song track(JSONObject d){
        if(d==null)return null;
        SpotifyLink l=SpotifyLink.parse(d.optString("uri"));
        if(l==null||l.isPlaylist()||d.optString("name").isEmpty())return null;
        // Catalog availability is independent of the selected audio extension.
        StringBuilder a=new StringBuilder();artists(a,obj(d,"artists"));
        if(a.length()==0){artists(a,obj(d,"firstArtist"));artists(a,obj(d,"otherArtists"));}
        JSONObject duration=obj(d,"duration");if(duration==null)duration=obj(d,"trackDuration");
        JSONArray covers=arr(obj(d,"albumOfTrack","coverArt"),"sources");
        String cover=covers!=null&&covers.optJSONObject(0)!=null?covers.optJSONObject(0).optString("url"):"";
        if(!cover.startsWith("https://"))cover="";
        return new MusicCatalog.Song(l.trackKey(),d.optString("name"),a.toString(),l.url(),cover,
            duration==null?0:Math.max(0,duration.optLong("totalMilliseconds")),obj(d,"albumOfTrack")==null?"":obj(d,"albumOfTrack").optString("name"),d.optString("isrc","").matches("[A-Za-z0-9]{12}")?d.optString("isrc"):null);
    }
    static List<MusicCatalog.Song> search(String q) throws Exception{
        JSONObject v=new JSONObject().put("searchTerm",q).put("offset",0).put("limit",25).put("numberOfTopResults",25)
            .put("includeAudiobooks",true).put("includeAuthors",true).put("includePreReleases",false)
            .put("includeAlbumPreReleases",false).put("includeEpisodeContentRatingsV2",true);
        JSONArray items=arr(obj(gql("searchTracks",v),"data","searchV2","tracksV2"),"items");
        if(items==null)throw new IOException("Spotify search unavailable");
        ArrayList<MusicCatalog.Song> found=new ArrayList<>();
        for(int i=0;i<items.length();i++){MusicCatalog.Song t=track(obj(items.optJSONObject(i),"item","data"));if(t!=null)found.add(t);}
        return found;
    }
    static MusicCatalog.Song track(SpotifyLink l) throws Exception{
        MusicCatalog.Song t=track(obj(gql("getTrack",new JSONObject().put("uri",l.uri()).put("includeVideoAssociationItems",false)),"data","trackUnion"));
        if(t==null)throw new IOException("Spotify track unavailable");return t;
    }
    static MusicCatalog.ImportedPlaylist playlist(SpotifyLink l) throws Exception{
        JSONObject base=new JSONObject().put("uri",l.uri()).put("offset",0).put("limit",1)
            .put("enableWatchFeedEntrypoint",false).put("includeEpisodeContentRatingsV2",true);
        JSONObject data=obj(gql("fetchPlaylist",base),"data","playlistV2");
        if(data==null||data.optString("name").isEmpty())throw new IOException("Spotify playlist inaccessible");
        ArrayList<MusicCatalog.Song> found=new ArrayList<>();
        LinkedHashSet<String> seen=new LinkedHashSet<>();
        int total=300;
        for(int offset=0;offset<300&&offset<total;offset+=100){
            JSONObject v=new JSONObject().put("uri",l.uri()).put("offset",offset).put("limit",100).put("includeEpisodeContentRatingsV2",true);
            JSONObject content=obj(gql("fetchPlaylistContents",v),"data","playlistV2","content");
            JSONArray rows=arr(content,"items");
            if(rows==null)throw new IOException("Spotify playlist contents unavailable");
            total=content.optInt("totalCount",offset+rows.length());
            for(int i=0;i<rows.length();i++){MusicCatalog.Song t=track(obj(rows.optJSONObject(i),"itemV2","data"));if(t!=null&&seen.add(t.id)&&found.size()<300)found.add(t);}
            if(rows.length()==0)break;
        }
        if(found.isEmpty())throw new IOException("No available Spotify tracks");
        return new MusicCatalog.ImportedPlaylist(data.optString("name"),found);
    }
    static boolean isSpotify(String id){return id!=null&&id.matches("spotify_[A-Za-z0-9]{22}");}
    static String uri(String id){return "spotify:track:"+id.substring(8);}
    static long position(JSONObject s){
        if(s==null)return 0;
        JSONObject track=s.optJSONObject("track");
        if(track!=null&&"ad".equals(track.optString("kind")))return 0;
        long pos=Math.max(0,s.optLong("positionMs"));
        long stamp=s.optLong("timestamp");
        if(!s.optBoolean("isPaused",true)&&!s.optBoolean("isBuffering")&&stamp>0)
            pos+=Math.max(0,Math.min(5000,System.currentTimeMillis()-stamp))*Math.max(0,s.optDouble("speed",1));
        long dur=s.optLong("durationMs",0);return dur>0?Math.min(dur,pos):pos;
    }
}
