package com.reaaurelis.levimusic.embedded;
import org.junit.Test;
import static org.junit.Assert.*;
import org.json.*;
public class DiscoveryTest {
    static JSONObject row(String id,String title)throws Exception {
        JSONObject run=new JSONObject().put("text",title);
        JSONObject text=new JSONObject().put("runs",new JSONArray().put(run));
        JSONObject col=new JSONObject().put("musicResponsiveListItemFlexColumnRenderer",new JSONObject().put("text",text));
        return new JSONObject().put("musicResponsiveListItemRenderer",new JSONObject()
            .put("playlistItemData",new JSONObject().put("videoId",id))
            .put("flexColumns",new JSONArray().put(col)));
    }
    @Test public void parseOnlyTrackRowsAndDeduplicate()throws Exception{
        JSONObject shelf=new JSONObject().put("contents",new JSONArray().put(row("abcdefghijk","Song")).put(row("abcdefghijk","Duplicate")).put(row("bad","Invalid")))
            .put("continuations",new JSONArray().put(new JSONObject().put("nextContinuationData",new JSONObject().put("continuation","cursor"))));
        InnerTubeCatalog.Page page=InnerTubeCatalog.parse(new JSONObject().put("contents",new JSONObject().put("musicShelfRenderer",shelf)));
        assertEquals(1,page.tracks.length());assertEquals("Song",page.tracks.getJSONObject(0).getString("title"));assertEquals("cursor",page.continuation);
    }
    @Test public void fallbackAndSessionIsolation()throws Exception{
        MusicSource provider=new MusicSource(){
            public String name(){return "ytmusic";}
            public InnerTubeCatalog.Page search(String q,String c)throws Exception{throw new java.io.IOException("Unavailable");}
            public InnerTubeCatalog.Page radio(String id){return new InnerTubeCatalog.Page(new JSONArray(),"");}
        };
        MusicSourceManager manager=new MusicSourceManager(provider,(q,more)->new JSONObject().put("tracks",new JSONArray().put(new JSONObject().put("id","abcdefghijk"))).put("hasMore",!more).toString());
        JSONObject result=new JSONObject(manager.search("test",false));assertEquals("newpipe",result.getString("source"));assertTrue(result.getBoolean("hasMore"));
        assertEquals(1,new JSONObject(manager.search("test",true)).getJSONArray("tracks").length());
        assertFalse(new JSONObject(manager.search("other",true)).getBoolean("hasMore"));
        manager.close();assertEquals("",manager.search("test",false));
    }
    @Test public void preferenceAndMusicContinuation()throws Exception{
        MusicSource provider=new MusicSource(){
            public String name(){return "ytmusic";}
            public InnerTubeCatalog.Page search(String q,String c)throws Exception{
                return new InnerTubeCatalog.Page(new JSONArray().put(new JSONObject().put("id",c==null?"abcdefghijk":"lmnopqrstuv")),c==null?"next":"");
            }
            public InnerTubeCatalog.Page radio(String id){return new InnerTubeCatalog.Page(new JSONArray(),"");}
        };
        MusicSourceManager manager=new MusicSourceManager(provider,(q,more)->new JSONObject().put("tracks",new JSONArray().put(new JSONObject().put("id","12345678901"))).put("hasMore",false).toString());
        assertEquals("ytmusic",new JSONObject(manager.search("song",false)).getString("source"));
        assertEquals(2,new JSONObject(manager.search("song",true)).getJSONArray("tracks").length());
        manager.mode(2);assertEquals("newpipe",new JSONObject(manager.search("song",false)).getString("source"));
        manager.mode(1);assertEquals("ytmusic",new JSONObject(manager.search("song",false)).getString("source"));
    }
    @Test public void typedEntitiesNeverBecomePlayableTracks()throws Exception{
        JSONObject title=new JSONObject().put("runs",new JSONArray().put(new JSONObject().put("text","Album")));
        JSONObject tile=new JSONObject().put("title",title).put("navigationEndpoint",new JSONObject().put("browseEndpoint",new JSONObject().put("browseId","MPREb_test")));
        JSONObject root=new JSONObject().put("contents",new JSONArray().put(new JSONObject().put("musicTwoRowItemRenderer",tile)).put(row("abcdefghijk","Song")));
        assertEquals("browse:MPREb_test",InnerTubeCatalog.parse(root,"albums").tracks.getJSONObject(0).getString("id"));
        assertEquals(1,InnerTubeCatalog.parse(root,"songs").tracks.length());
        assertEquals(2,InnerTubeCatalog.parse(root,"browse").tracks.length());
        assertEquals("",InnerTubeCatalog.entityKind("https://evil.example"));
    }
    @Test public void suggestionsBoundAndDedup()throws Exception{
        JSONObject r=new JSONObject().put("searchSuggestionRenderer",new JSONObject().put("navigationEndpoint",new JSONObject().put("searchEndpoint",new JSONObject().put("query","hello world"))));
        JSONObject root=new JSONObject().put("contents",new JSONArray().put(r).put(r));
        assertEquals(1,InnerTubeCatalog.suggestions(root).length());
        assertEquals("hello world",InnerTubeCatalog.suggestions(root).getString(0));
    }
}
