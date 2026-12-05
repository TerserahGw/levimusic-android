package com.reaaurelis.levimusic.embedded;

import org.json.JSONArray;
import org.json.JSONObject;
import java.util.*;

/** Parse only recognized catalog rows; never interpret arbitrary watch endpoints as songs. */
final class InnerTubeCatalog {
    static final class Page {
        final JSONArray tracks;final String continuation;
        Page(JSONArray tracks,String continuation){this.tracks=tracks;this.continuation=continuation;}
    }
    private static JSONObject obj(JSONObject o,String key){return o==null?null:o.optJSONObject(key);}
    private static JSONObject at(JSONObject o,String... path){for(String key:path)o=obj(o,key);return o;}
    private static String value(JSONObject o,String key){return o==null?"":o.optString(key,"");}
    private static boolean video(String s){return s.matches("[A-Za-z0-9_-]{11}");}
    private static String bound(String s,int n){if(s==null)return "";return s.substring(0,Math.min(n,s.length()));}
    private static JSONArray runs(JSONObject o){return o==null?null:o.optJSONArray("runs");}
    private static String text(JSONObject o){
        if(o==null)return "";JSONArray a=runs(o);if(a==null)return o.optString("simpleText","");
        StringBuilder b=new StringBuilder();
        for(int i=0;i<Math.min(30,a.length());i++)b.append(value(a.optJSONObject(i),"text"));
        return b.toString();
    }
    private static JSONObject column(JSONObject r,int index){
        JSONArray a=r.optJSONArray("flexColumns");
        return a==null?null:at(a.optJSONObject(index),"musicResponsiveListItemFlexColumnRenderer","text");
    }
    private static JSONObject first(JSONArray a){return a==null?null:a.optJSONObject(0);}
    private static String artist(JSONObject metadata){
        JSONArray a=runs(metadata);if(a==null)return "";
        List<String> names=new ArrayList<>();
        for(int i=0;i<Math.min(30,a.length());i++){
            JSONObject run=a.optJSONObject(i);
            String browse=value(at(run,"navigationEndpoint","browseEndpoint"),"browseId");
            if(browse.startsWith("UC")){String name=value(run,"text").trim();if(!name.isEmpty())names.add(name);}
        }
        if(!names.isEmpty())return String.join(", ",names);
        for(int i=0;i<Math.min(30,a.length());i++){
            String candidate=value(a.optJSONObject(i),"text").trim();
            if(candidate.isEmpty()||candidate.equals("•")||candidate.equals("·")||candidate.matches("[0-9:., ]+")||
                candidate.matches("(?i)song|video|album|artist|single|ep|playlist|[0-9.]+[kmb]? views?"))continue;
            return candidate;
        }
        return "";
    }
    private static String album(JSONObject metadata){
        JSONArray a=runs(metadata);if(a==null)return "";
        for(int i=0;i<Math.min(a.length(),30);i++){
            JSONObject run=a.optJSONObject(i);String browse=value(at(run,"navigationEndpoint","browseEndpoint"),"browseId");
            if(browse.startsWith("MPRE"))return bound(value(run,"text"),200);
        }return "";
    }
    private static long duration(JSONObject metadata){
        JSONArray a=runs(metadata);if(a==null)return 0;
        for(int i=0;i<a.length();i++){String t=value(a.optJSONObject(i),"text").trim();if(!t.matches("(?:[0-9]{1,2}:)?[0-9]{1,2}:[0-9]{2}"))continue;
            try{long secs=0;for(String p:t.split(":"))secs=secs*60+Long.parseLong(p);if(secs>0&&secs<=86400)return secs*1000;}catch(NumberFormatException ignored){}
        }return 0;
    }
    private static JSONObject row(JSONObject r,boolean panel)throws Exception{
        JSONObject title=panel?obj(r,"title"):column(r,0), meta=panel?obj(r,"longBylineText"):column(r,1);
        String id=panel?value(r,"videoId"):value(obj(r,"playlistItemData"),"videoId");
        if(!video(id))id=value(at(first(runs(title)),"navigationEndpoint","watchEndpoint"),"videoId");
        if(!video(id))id=value(at(r,"overlay","musicItemThumbnailOverlayRenderer","content","musicPlayButtonRenderer","playNavigationEndpoint","watchEndpoint"),"videoId");
        String name=bound(text(title),400).trim(), by=bound(artist(meta),350);
        if(!video(id)||name.isEmpty())return null;
        long ms=duration(panel?obj(r,"lengthText"):meta);
        if(ms==0&&!panel){JSONArray fixed=r.optJSONArray("fixedColumns");ms=duration(at(first(fixed),"musicResponsiveListItemFixedColumnRenderer","text"));}
        return new JSONObject().put("id",id).put("title",name).put("artist",by)
            .put("art","https://i.ytimg.com/vi/"+id+"/hqdefault.jpg").put("durationMs",ms).put("album",album(meta)).put("source","ytmusic");
    }
    private static String continuation(JSONObject shelf){
        JSONArray c=shelf.optJSONArray("continuations");
        if(c!=null)for(int i=0;i<Math.min(8,c.length());i++){
            String token=value(obj(c.optJSONObject(i),"nextContinuationData"),"continuation");
            if(!token.isEmpty()&&token.length()<=8192)return token;
        }return "";
    }
    private static final class Walker {
        final JSONArray tracks=new JSONArray();final Set<String> ids=new HashSet<>();int visits;String token="";
        void walk(Object node,int depth)throws Exception{
            if(node==null||depth>24||visits++>=16000||tracks.length()>=100)return;
            if(node instanceof JSONArray){JSONArray a=(JSONArray)node;for(int i=0;i<a.length()&&tracks.length()<100&&visits<16000;i++)walk(a.opt(i),depth+1);return;}
            if(!(node instanceof JSONObject))return;JSONObject o=(JSONObject)node;
            for(String key:new String[]{"musicResponsiveListItemRenderer","playlistPanelVideoRenderer"}){
                JSONObject r=obj(o,key);if(r!=null){JSONObject song=row(r,key.equals("playlistPanelVideoRenderer"));
                    if(song!=null&&ids.add(song.optString("id")))tracks.put(song);return;}
            }
            for(String key:new String[]{"musicShelfRenderer","musicShelfContinuation","musicPlaylistShelfRenderer","musicPlaylistShelfContinuation","playlistPanelRenderer","playlistPanelContinuation"}){
                JSONObject shelf=obj(o,key);if(shelf!=null){if(token.isEmpty())token=continuation(shelf);walk(shelf.optJSONArray("contents"),depth+1);return;}
            }
            JSONObject ci=obj(o,"continuationItemRenderer");
            if(ci!=null&&token.isEmpty()){
                String t=value(at(ci,"continuationEndpoint","continuationCommand"),"token");
                if(t.length()<=8192)token=t;return;
            }
            // Follow content trees, not menus, badges or nested navigation endpoints.
            for(String key:new String[]{"contents","content","tabs","tabRenderer","tabbedSearchResultsRenderer","sectionListRenderer",
                "singleColumnBrowseResultsRenderer","twoColumnBrowseResultsRenderer","secondaryContents","continuationContents",
                "onResponseReceivedActions","onResponseReceivedCommands","appendContinuationItemsAction","continuationItems",
                "singleColumnMusicWatchNextResultsRenderer","tabbedRenderer","watchNextTabbedResultsRenderer","musicQueueRenderer","playlistPanelVideoWrapperRenderer","primaryRenderer","musicCarouselShelfRenderer"})
                walk(o.opt(key),depth+1);
        }
    }
    static Page parse(JSONObject root)throws Exception{Walker w=new Walker();w.walk(root,0);return new Page(w.tracks,w.token);}
}
