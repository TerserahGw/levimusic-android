package com.reaaurelis.levimusic.embedded;
import org.junit.Test;
import static org.junit.Assert.*;
import org.json.*;
import java.util.*;
public class SearchFallbackTest {
    @Test public void emptyResultsKeepRealError()throws Exception{
        assertFalse(SearchFallback.hasRows(""));
        assertFalse(SearchFallback.hasRows("{\"tracks\":[]}"));
        assertTrue(SearchFallback.hasRows("{\"tracks\":[{\"id\":\"abcdefghijk\"}]}"));
        JSONObject empty=new JSONObject(SearchFallback.ensureError(
            "{\"tracks\":[],\"error\":\"InnerTube: Catalog HTTP 403\"}","fallback"));
        assertFalse(empty.getBoolean("ok"));
        assertTrue(empty.getString("error").contains("403"));
        JSONObject bare=new JSONObject(SearchFallback.ensureError("","Discovery unavailable"));
        assertEquals("Discovery unavailable",bare.getString("error"));
        String rows="{\"tracks\":[{\"id\":\"abcdefghijk\"}]}";
        assertEquals(rows,SearchFallback.ensureError(rows,"unused"));
    }
    @Test public void describeStripsUrlsAndBoundsMessage(){
        String text=SearchFallback.describe("NewPipe",
            new java.io.IOException("failed https://example.org/watch?v=secret "+ "x".repeat(300)));
        assertTrue(text.startsWith("NewPipe: IOException: failed <url>"));
        assertFalse(text.contains("secret"));
        assertTrue(text.length()<180);
        assertEquals("InnerTube unavailable",SearchFallback.describe("InnerTube",null));
    }
    @Test public void combineDedupesAndBounds(){
        assertEquals("a | b",SearchFallback.combine("a","b","a","",null));
        assertTrue(SearchFallback.combine("x".repeat(500)).length()<=400);
    }
    @Test public void typedAlternateSelection(){
        assertEquals("@cat:songs:hello",SearchFallback.typedAlternate("hello",0));
        assertEquals("@cat:songs:hello",SearchFallback.typedAlternate("hello",1));
        assertEquals("@cat:videos:hello",SearchFallback.typedAlternate("hello",2));
        assertEquals("",SearchFallback.typedAlternate("@cat:songs:hello",0));
        assertEquals("",SearchFallback.typedAlternate("https://example.org",0));
        assertEquals("",SearchFallback.typedAlternate("spotify:track:x",0));
        assertEquals("@cat:videos:hello",SearchFallback.typedCategoryAlternate("@cat:songs:hello"));
        assertEquals("@cat:songs:hello",SearchFallback.typedCategoryAlternate("@cat:videos:hello"));
        assertEquals("",SearchFallback.typedCategoryAlternate("@cat:albums:hello"));
        assertEquals("",SearchFallback.typedCategoryAlternate("@browse:VLtest"));
    }
    @Test public void providerOrderAlternateAndContinuation(){
        assertEquals(Arrays.asList("ytmusic","newpipe"),
            SearchFallback.providerOrder(false,false,null,false));
        assertEquals(Arrays.asList("newpipe","ytmusic"),
            SearchFallback.providerOrder(false,true,null,false));
        assertEquals(Arrays.asList("newpipe","ytmusic"),
            SearchFallback.providerOrder(true,false,null,false));
        assertEquals(Arrays.asList("ytmusic","newpipe"),
            SearchFallback.providerOrder(true,true,null,false));
        // Continuation prefers its own provider but still tries both.
        assertEquals(Arrays.asList("newpipe","ytmusic"),
            SearchFallback.providerOrder(false,false,"newpipe",true));
        assertEquals(Arrays.asList("ytmusic","newpipe"),
            SearchFallback.providerOrder(true,false,"ytmusic",true));
        // Lost continuation state still tries both providers.
        assertEquals(2,SearchFallback.providerOrder(false,false,null,true).size());
    }
}
