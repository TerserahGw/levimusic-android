package com.reaaurelis.levimusic.embedded;
import org.junit.Test;
import static org.junit.Assert.*;
import org.json.*;
public class DiscoveryTest {
    static JSONObject row(String id,String title)throws Exception {
        return new JSONObject().put("musicResponsiveListItemRenderer",new JSONObject()
            .put("playlistItemData",new JSONObject().put("videoId",id))
            .put("flexColumns",new JSONArray().put(new JSONObject().put("musicResponsiveListItemFlexColumnRenderer",
                new JSONObject().put("text",new JSONObject().put("runs",new JSONArray().put(new JSONObject().put("text",title))))))));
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
}
