package com.reaaurelis.levimusic.embedded;

import org.json.JSONArray;
import org.json.JSONObject;
import java.util.*;

/** Parse only recognized catalog rows; never interpret arbitrary watch endpoints as songs. */
final class InnerTubeCatalog {
    static final class Page {
        final JSONArray tracks;final String continuation;final String title,subtitle,art;
        Page(JSONArray tracks,String continuation){this(tracks,continuation,"");}
        Page(JSONArray tracks,String continuation,String title){this(tracks,continuation,title,"","");}
        Page(JSONArray tracks,String continuation,String title,String subtitle,String art){this.tracks=tracks;this.continuation=continuation;this.title=title;this.subtitle=subtitle;this.art=art;}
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
    private static String metadataId(JSONObject meta,String prefix){JSONArray a=runs(meta);if(a==null)return "";for(int i=0;i<Math.min(30,a.length());i++){String id=value(at(a.optJSONObject(i),"navigationEndpoint","browseEndpoint"),"browseId");if(id.startsWith(prefix)&&!entityKind(id).isEmpty())return id;}return "";}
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
            .put("art","https://i.ytimg.com/vi/"+id+"/hqdefault.jpg").put("durationMs",ms).put("album",album(meta)).put("albumId",metadataId(meta,"MPRE")).put("artistId",metadataId(meta,"UC")).put("source","ytmusic");
    }
    static String entityKind(String id){
        int split=id.indexOf('~');if(split>=0){String params=id.substring(split+1);if(!params.matches("[A-Za-z0-9_%+=/-]{1,900}"))return "";id=id.substring(0,split);}
        if(!id.matches("[A-Za-z0-9_-]{4,150}"))return "";
        if(id.startsWith("MPRE"))return "album";
        if(id.startsWith("MPAD")||id.startsWith("MPSP")||id.startsWith("MPSL"))return "collection";
        if(id.startsWith("UC")||id.startsWith("MPLA"))return "artist";
        if(id.startsWith("VL"))return "playlist";
        return "";
    }
    private static String artwork(JSONObject r){
        JSONObject thumb=at(r,"thumbnail","musicThumbnailRenderer","thumbnail");
        if(thumb==null)thumb=at(r,"thumbnailRenderer","musicThumbnailRenderer","thumbnail");
        if(thumb==null)thumb=at(r,"thumbnail","croppedSquareThumbnailRenderer","thumbnail");
        if(thumb==null)thumb=at(r,"thumbnail","musicThumbnailRenderer");
        JSONArray a=thumb==null?null:thumb.optJSONArray("thumbnails");
        if(a==null)return "";
        for(int i=Math.min(a.length(),16)-1;i>=0;i--){
            String u=value(a.optJSONObject(i),"url");
            if(u.startsWith("https://")&&u.length()<=1000)return u;
        }return "";
    }
    private static JSONObject entity(JSONObject r,boolean tile)throws Exception{
        JSONObject title=tile?obj(r,"title"):column(r,0),meta=tile?obj(r,"subtitle"):column(r,1);
        String id=value(at(r,"navigationEndpoint","browseEndpoint"),"browseId");
        if(id.isEmpty())id=value(at(first(runs(title)),"navigationEndpoint","browseEndpoint"),"browseId");
        String kind=entityKind(id), name=bound(text(title),400).trim();
        if(kind.isEmpty()||name.isEmpty())return null;
        return new JSONObject().put("id","browse:"+id).put("kind",kind).put("title",name)
            .put("artist",bound(text(meta),350)).put("art",artwork(r));
    }
    static JSONArray suggestions(JSONObject root)throws Exception{
        JSONArray out=new JSONArray();Set<String> seen=new HashSet<>();
        collectSuggestions(root,0,new int[]{0},seen,out);return out;
    }
    private static void collectSuggestions(Object node,int depth,int[] visits,Set<String> seen,JSONArray out)throws Exception{
        if(node==null||depth>18||visits[0]++>3000||out.length()>=8)return;
        if(node instanceof JSONArray){JSONArray a=(JSONArray)node;for(int i=0;i<a.length()&&out.length()<8;i++)collectSuggestions(a.opt(i),depth+1,visits,seen,out);return;}
        if(!(node instanceof JSONObject))return;JSONObject o=(JSONObject)node;
        JSONObject r=obj(o,"searchSuggestionRenderer");
        if(r!=null){
            String q=value(at(r,"navigationEndpoint","searchEndpoint"),"query");
            if(q.isEmpty())q=text(obj(r,"suggestion"));q=bound(q.trim(),180);
            if(!q.isEmpty()&&q.indexOf('\n')<0&&q.indexOf('\r')<0&&seen.add(q))out.put(q);
            return;
        }
        // Bounded generic walk: newer InnerTube layouts nest suggestion
        // renderers under keys other than contents/items (ytmusicapi lesson).
        java.util.Iterator<String> keys=o.keys();
        while(keys.hasNext()&&out.length()<8)collectSuggestions(o.opt(keys.next()),depth+1,visits,seen,out);
    }
    private static String continuation(JSONObject shelf){
        JSONArray c=shelf.optJSONArray("continuations");
        if(c!=null)for(int i=0;i<Math.min(8,c.length());i++){
            String token=value(obj(c.optJSONObject(i),"nextContinuationData"),"continuation");
            if(!token.isEmpty()&&token.length()<=8192)return token;
        }return "";
    }
    private static final class Walker {
        final JSONArray tracks=new JSONArray();final Set<String> ids=new HashSet<>();int visits;String token="",heading="",subtitle="",art="";final String category;
        Walker(String category){this.category=category;}
        void add(JSONObject item)throws Exception{if(item!=null&&ids.add(item.optString("id")))tracks.put(item);}
        void walk(Object node,int depth)throws Exception{
            if(node==null||depth>24||visits++>=16000||tracks.length()>=100)return;
            if(node instanceof JSONArray){JSONArray a=(JSONArray)node;for(int i=0;i<a.length()&&tracks.length()<100&&visits<16000;i++)walk(a.opt(i),depth+1);return;}
            if(!(node instanceof JSONObject))return;JSONObject o=(JSONObject)node;
            for(String key:new String[]{"musicResponsiveListItemRenderer","playlistPanelVideoRenderer","musicTwoRowItemRenderer"}){
                JSONObject r=obj(o,key);if(r!=null){
                    boolean tile=key.equals("musicTwoRowItemRenderer");
                    JSONObject e=entity(r,tile);
                    if(e!=null&&(category.equals("browse")||category.equals(e.optString("kind")+"s")))add(e);
                    if(e==null&&!tile&&(category.equals("songs")||category.equals("videos")||category.equals("browse")))add(row(r,key.equals("playlistPanelVideoRenderer")));
                    return;
                }
            }
            for(String key:new String[]{"musicDetailHeaderRenderer","musicImmersiveHeaderRenderer","musicResponsiveHeaderRenderer","musicVisualHeaderRenderer","musicEditablePlaylistDetailHeaderRenderer"}){
                JSONObject r=obj(o,key);
                if(r!=null&&heading.isEmpty()){heading=bound(text(obj(r,"title")),200);subtitle=bound(text(obj(r,"subtitle")),350);art=artwork(r);}
            }
            JSONObject carousel=obj(o,"musicCarouselShelfRenderer");
            if(carousel==null)carousel=obj(o,"musicImmersiveCarouselShelfRenderer");
            if(carousel!=null&&category.equals("browse")){
                JSONObject header=at(carousel,"header","musicCarouselShelfBasicHeaderRenderer");
                String label=bound(text(obj(header,"title")),100);
                JSONObject more=at(header,"moreContentButton","buttonRenderer","navigationEndpoint","browseEndpoint");
                if(more==null)more=at(header,"moreContentButton","buttonRenderer","command","browseEndpoint");
                String id=value(more,"browseId"),params=value(more,"params");
                if(!id.isEmpty()&&!params.isEmpty()&&!label.isEmpty()){
                    String key=id+"~"+params;
                    if(!entityKind(key).isEmpty())add(new JSONObject().put("id","browse:"+key).put("kind","collection").put("title","All "+label).put("artist","Browse full section").put("art",""));
                }
                walk(carousel.optJSONArray("contents"),depth+1);return;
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
                "singleColumnMusicWatchNextResultsRenderer","tabbedRenderer","watchNextTabbedResultsRenderer","musicQueueRenderer","playlistPanelVideoWrapperRenderer","primaryRenderer","musicCarouselShelfRenderer","musicCardShelfRenderer","gridRenderer","musicGridRenderer","musicImmersiveCarouselShelfRenderer","gridContinuation","musicShelfContinuation","sectionListContinuation","header","musicHeaderRenderer","musicResponsiveHeaderRenderer","musicImmersiveHeaderRenderer","musicDetailHeaderRenderer","musicEditablePlaylistDetailHeaderRenderer","musicShelfRenderer","musicTwoRowItemRenderer","items"})
                walk(o.opt(key),depth+1);
        }
    }
    static Page parse(JSONObject root)throws Exception{return parse(root,"songs");}
    static Page parse(JSONObject root,String category)throws Exception{Walker w=new Walker(category);w.walk(root,0);return new Page(w.tracks,w.token,w.heading,w.subtitle,w.art);}
}
