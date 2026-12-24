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
        JSONObject repeated=new JSONObject(manager.search("test",true));
        assertEquals(1,repeated.getJSONArray("tracks").length());
        assertFalse(repeated.getBoolean("hasMore"));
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
    @Test public void latestRequestWins()throws Exception{
        java.util.concurrent.CountDownLatch entered=new java.util.concurrent.CountDownLatch(1);
        DiscoveryDispatcher d=new DiscoveryDispatcher((q,mode,extensions)->{
            if(q.equals("old")){entered.countDown();try{Thread.sleep(2000);}catch(InterruptedException e){Thread.currentThread().interrupt();}}
            return new JSONObject().put("query",q).toString();
        },thread->{},q->new JSONArray());
        try{
            d.start("{\"query\":\"old\"}");assertTrue(entered.await(1,java.util.concurrent.TimeUnit.SECONDS));
            String ticket=d.start("{\"query\":\"new\"}"),result="";
            for(int i=0;i<100&&result.isEmpty();i++){Thread.sleep(10);result=d.poll();}
            JSONObject r=new JSONObject(result);assertEquals(ticket,r.getString("ticket"));assertEquals("new",r.getJSONObject("result").getString("query"));
        }finally{d.close();}
    }
    @Test public void largeResultFitsNativeEnvelope()throws Exception{
        JSONArray rows=new JSONArray();
        for(int i=0;i<5000;i++)rows.put(new JSONObject().put("id","id"+i).put("title","x".repeat(400)));
        JSONObject result=DiscoveryDispatcher.bounded(new JSONObject().put("tracks",rows).put("hasMore",true).toString());
        assertTrue(result.toString().getBytes(java.nio.charset.StandardCharsets.UTF_8).length<900000);
        assertTrue(result.getBoolean("partial"));assertFalse(result.getBoolean("hasMore"));
    }
    @Test public void extensionUrlsAndScopeAreRestricted()throws Exception{
        assertEquals("https://catalog.example/",CatalogExtensions.endpoint("https://catalog.example"));
        for(String invalid:new String[]{"http://catalog.example","https://user:pw@catalog.example","https://catalog.example?q=x","https://catalog.example/#x","https://127.0.0.1","https://localhost","https://test.local"})
            assertEquals(invalid,"",CatalogExtensions.endpoint(invalid));
        JSONArray slots=new JSONArray().put("https://catalog.example");
        String original="{\"tracks\":[]}";
        assertEquals(original,CatalogExtensions.search("@browse:VLtest",slots,original));
        assertEquals(original,CatalogExtensions.search("https://example.com",slots,original));
        assertEquals(original,CatalogExtensions.search("spotify:track:test",slots,original));
        assertEquals(original,CatalogExtensions.search("song",new JSONArray(),original));
    }
    @Test public void extensionNetworkBoundariesAndHealth()throws Exception{
        for(String address:new String[]{"127.0.0.1","10.0.0.1","192.168.1.1","172.16.0.1","100.64.0.1","169.254.1.1","::1","fc00::1","fe80::1","192.0.0.1","192.0.2.1","198.51.100.1","203.0.113.1","2001:db8::1","2002:7f00:1::1"})
            assertFalse(address,CatalogExtensionClient.publicAddress(java.net.InetAddress.getByName(address)));
        assertTrue(CatalogExtensionClient.publicAddress(java.net.InetAddress.getByName("8.8.8.8")));
        JSONArray slots=new JSONArray().put("https://catalog.example");
        JSONObject response=new JSONObject(CatalogExtensions.report("{\"tracks\":[]}",slots));
        assertEquals("Not tested",response.getJSONArray("extensionHealth").getJSONObject(0).getString("status"));
    }
    @Test public void declarativeManifestCannotEscapeOrigin()throws Exception{
        okhttp3.HttpUrl origin=okhttp3.HttpUrl.get("https://catalog.example/extensions/source.json");
        JSONObject spec=new JSONObject().put("schema","aurelis.catalog.v1").put("searchPath","/catalog/find").put("queryParameter","keyword");
        okhttp3.HttpUrl url=CatalogExtensionClient.manifestSearchUrl(origin,spec,"song & title");
        assertNotNull(url);assertEquals("catalog.example",url.host());assertEquals("/catalog/find",url.encodedPath());
        assertEquals("song & title",url.queryParameter("keyword"));assertEquals("24",url.queryParameter("limit"));
        for(String path:new String[]{"//evil.example","https://evil.example/search","/a/../b","/a%2fb","/a?x=1","/a#b"})
            assertNull(path,CatalogExtensionClient.manifestSearchUrl(origin,spec.put("searchPath",path),"song"));
        spec.put("searchPath","/search").put("queryParameter","limit");
        assertNull(CatalogExtensionClient.manifestSearchUrl(origin,spec,"song"));
        spec.put("queryParameter","q").put("schema","unknown");
        assertNull(CatalogExtensionClient.manifestSearchUrl(origin,spec,"song"));
    }
    @Test public void declarativeMappingAndCacheAreBounded()throws Exception{
        JSONObject spec=new JSONObject().put("schema","aurelis.catalog.v1").put("resultsPath","data.items")
            .put("idField","videoId").put("titleField","name").put("artistField","creator");
        JSONArray raw=new JSONArray();
        for(int i=0;i<100;i++)raw.put(new JSONObject().put("videoId","abcdefghijk").put("name","Song").put("creator","Artist"));
        JSONObject response=new JSONObject().put("data",new JSONObject().put("items",raw));
        JSONArray mapped=CatalogManifest.rows(spec,response);
        assertEquals(24,mapped.length());assertEquals("abcdefghijk",mapped.getJSONObject(0).getString("id"));
        assertEquals("Song",mapped.getJSONObject(0).getString("title"));
        assertEquals("Artist",mapped.getJSONObject(0).getString("artist"));
        assertNull(CatalogManifest.rows(spec,new JSONObject()));
        assertFalse(CatalogManifest.valid(new JSONObject(spec.toString()).put("resultsPath","data..items")));
        assertFalse(CatalogManifest.valid(new JSONObject(spec.toString()).put("idField","a.b")));
        assertFalse(CatalogManifest.valid(new JSONObject(spec.toString()).put("titleField",new JSONObject())));
        String key="https://cache.example/source.json";
        CatalogManifest.remember(key,spec,100L);
        assertSame(spec,CatalogManifest.cached(key,101L));
        assertNull(CatalogManifest.cached(key,100L+java.util.concurrent.TimeUnit.MINUTES.toNanos(5)));
        CatalogManifest.remember(key,spec,200L);
        for(int i=0;i<4;i++)CatalogManifest.remember(key+i,spec,200L);
        assertNull(CatalogManifest.cached(key,201L));
        CatalogManifest.invalidate(key+"3");assertNull(CatalogManifest.cached(key+"3",201L));
    }
    @Test public void repositoryEntriesAreValidatedAndBounded()throws Exception{
        JSONArray rows=new JSONArray();
        rows.put(new JSONObject().put("name","Bad").put("manifest","http://private.example/source.json"));
        rows.put(new JSONObject().put("name","Bad").put("manifest","https://127.0.0.1/source.json"));
        rows.put(new JSONObject().put("name","Bad").put("manifest","https://catalog.example/not-a-manifest"));
        for(int i=0;i<20;i++)rows.put(new JSONObject().put("name","Provider "+i).put("manifest","https://catalog.example/"+i+".json"));
        JSONObject root=new JSONObject().put("schema","aurelis.repository.v1").put("extensions",rows);
        JSONArray entries=CatalogRepository.entries(root);
        assertEquals(8,entries.length());assertEquals("Provider 0",entries.getJSONObject(0).getString("title"));
        assertEquals("https://catalog.example/0.json",entries.getJSONObject(0).getString("id"));
        assertEquals(0,CatalogRepository.entries(root.put("schema","unknown")).length());
        assertEquals("",CatalogRepository.start("http://private.example"));
    }
    @Test public void boundedScriptsTransformOnlyMetadata()throws Exception{
        JSONObject spec=new JSONObject().put("schema","aurelis.catalog.v1");
        JSONArray script=new JSONArray().put(new JSONObject().put("op","trim").put("field","title"))
            .put(new JSONObject().put("op","replace").put("field","title").put("from","OLD").put("to","New"))
            .put(new JSONObject().put("op","dropIfContains").put("field","artist").put("value","Spam"));
        spec.put("script",script);
        JSONObject row=new JSONObject().put("id","abcdefghijk").put("title"," OLD ").put("artist","Artist");
        assertTrue(CatalogScript.run(spec,row));assertEquals("New",row.getString("title"));assertEquals("abcdefghijk",row.getString("id"));
        assertFalse(CatalogScript.run(spec,row.put("artist","Spam")));
        script.put(new JSONObject().put("op","replace").put("field","url").put("from","x").put("to","y"));
        assertFalse(CatalogManifest.valid(spec));
    }
    @Test public void streamCandidatesAreAuthorizedAndSameOrigin()throws Exception{
        okhttp3.HttpUrl origin=okhttp3.HttpUrl.get("https://catalog.example/source.json");
        JSONObject spec=new JSONObject().put("schema","aurelis.catalog.v1").put("streamPath","/media/resolve");
        assertEquals("abcdefghijk",CatalogExtensionClient.manifestStreamUrl(origin,spec,"abcdefghijk").queryParameter("id"));
        assertNull(CatalogExtensionClient.manifestStreamUrl(origin,spec.put("streamPath","//evil.example"),"abcdefghijk"));
        JSONObject result=new JSONObject().put("url","https://catalog.example/audio.mp3").put("mime","audio/mpeg");
        assertEquals("",CatalogExtensionClient.streamCandidate(origin,result));
        result.put("authorized",true);
        assertEquals("lyra-extension:https://catalog.example/audio.mp3",CatalogExtensionClient.streamCandidate(origin,result));
        for(String url:new String[]{"https://other.example/a.mp3","http://catalog.example/a.mp3","https://catalog.example:8443/a.mp3","https://user@catalog.example/a.mp3"})
            assertEquals("",CatalogExtensionClient.streamCandidate(origin,result.put("url",url)));
        assertEquals("",CatalogExtensionClient.streamCandidate(origin,result.put("url","https://catalog.example/a.m3u8").put("mime","application/vnd.apple.mpegurl")));
    }
    @Test public void extensionArtworkNeverUsesProviderHost(){
        assertEquals("https://i.ytimg.com/vi/abcdefghijk/hqdefault.jpg",CatalogExtensionClient.artwork("abcdefghijk","https://private.example/cover",true));
        assertEquals("",CatalogExtensionClient.artwork("bad","https://private.example/cover",true));
        assertEquals("https://example.org/cover",CatalogExtensionClient.artwork("abcdefghijk","https://example.org/cover",false));
    }
    @Test public void browseSectionKeysAreStrict()throws Exception{
        assertEquals("artist",InnerTubeCatalog.entityKind("UCabcdefgh~EgWKAQ%3D"));
        assertEquals("",InnerTubeCatalog.entityKind("UCabcdefgh~https://bad"));
        assertEquals("",InnerTubeCatalog.entityKind("UCabcdefgh~x y"));
    }

    @Test public void explicitQueryResetsCooldownAndTriesBothProviders()throws Exception{
        java.util.List<String> order=new java.util.ArrayList<>();
        MusicSource provider=new MusicSource(){
            public String name(){return "ytmusic";}
            public InnerTubeCatalog.Page search(String q,String c)throws Exception{
                order.add("ytmusic");
                throw new java.io.IOException("Catalog HTTP 403");
            }
            public InnerTubeCatalog.Page radio(String id){return new InnerTubeCatalog.Page(new JSONArray(),"");}
        };
        MusicSourceManager manager=new MusicSourceManager(provider,(q,more)->{
            order.add("newpipe");
            return new JSONObject().put("tracks",new JSONArray()).put("hasMore",false).toString();
        });
        JSONObject first=new JSONObject(manager.search("one",false));
        assertEquals(java.util.Arrays.asList("ytmusic","newpipe"),order);
        assertEquals(0,first.getJSONArray("tracks").length());
        assertFalse(first.getBoolean("ok"));
        // Real provider errors surface instead of a bare empty result.
        assertTrue(first.getString("error").contains("403"));
        assertTrue(first.getString("error").contains("NewPipe"));
        // Beta16: a new explicit query resets the failure cooldown, so
        // InnerTube is tried again immediately (Beta15 skipped it).
        order.clear();
        JSONObject second=new JSONObject(manager.search("two",false));
        assertEquals(java.util.Arrays.asList("ytmusic","newpipe"),order);
        assertTrue(second.getString("error").contains("403"));
    }
    @Test public void videoPreferenceTriesFallbackThenPrimary()throws Exception{
        java.util.List<String> order=new java.util.ArrayList<>();
        MusicSource provider=new MusicSource(){
            public String name(){return "ytmusic";}
            public InnerTubeCatalog.Page search(String q,String c)throws Exception{
                order.add("ytmusic");
                return new InnerTubeCatalog.Page(
                    new JSONArray().put(new JSONObject().put("id","abcdefghijk")),"");
            }
            public InnerTubeCatalog.Page radio(String id){return new InnerTubeCatalog.Page(new JSONArray(),"");}
        };
        MusicSourceManager manager=new MusicSourceManager(provider,(q,more)->{
            order.add("newpipe");
            throw new java.io.IOException("extractor blocked");
        });
        manager.mode(2);
        JSONObject result=new JSONObject(manager.search("song",false));
        assertEquals(java.util.Arrays.asList("newpipe","ytmusic"),order);
        assertEquals("ytmusic",result.getString("source"));
        assertEquals(1,result.getJSONArray("tracks").length());
        assertEquals("",result.getString("error"));
    }
}
