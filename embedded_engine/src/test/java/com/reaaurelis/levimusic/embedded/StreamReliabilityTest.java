package com.reaaurelis.levimusic.embedded;
import org.junit.Test;
import static org.junit.Assert.*;
public class StreamReliabilityTest {
    private static String reply(String url){return "{\"urls\":[\""+url+"\"]}";}

    @Test public void cacheHitWithinTtlAndMissAfter(){
        StreamReliability.StreamUrlCache cache=new StreamReliability.StreamUrlCache();
        assertTrue(cache.put("abcdefghijk",2,reply("https://example.org/a"),"prefetch",1000));
        StreamReliability.StreamUrlCache.Entry hit=cache.get("abcdefghijk",2,1000);
        assertNotNull(hit);assertEquals("prefetch",hit.origin);
        assertNotNull(cache.get("abcdefghijk",2,1000+StreamReliability.CACHE_TTL_MS-1));
        assertNull(cache.get("abcdefghijk",2,1000+StreamReliability.CACHE_TTL_MS));
        assertEquals(2,cache.hits());assertEquals(1,cache.misses());
        assertEquals(0,cache.size()); // expired entry evicted on access
    }
    @Test public void cacheIsQualityKeyedAndRejectsEmptyReplies(){
        StreamReliability.StreamUrlCache cache=new StreamReliability.StreamUrlCache();
        assertFalse(cache.put("abcdefghijk",2,"{\"urls\":[]}","resolve",0));
        assertFalse(cache.put("abcdefghijk",2,"","resolve",0));
        assertFalse(cache.put("",2,reply("https://example.org/a"),"resolve",0));
        assertTrue(cache.put("abcdefghijk",3,reply("https://example.org/max"),"resolve",0));
        assertNull(cache.get("abcdefghijk",1,1)); // dropped quality must re-resolve
        assertNotNull(cache.get("abcdefghijk",3,1));
        assertTrue(cache.fresh("abcdefghijk",3,1));
        assertFalse(cache.fresh("abcdefghijk",2,1));
    }
    @Test public void cacheIsBoundedLruAndInvalidatesAllQualities(){
        StreamReliability.StreamUrlCache cache=new StreamReliability.StreamUrlCache();
        for(int i=0;i<StreamReliability.CACHE_LIMIT+3;i++)
            assertTrue(cache.put("id"+i,2,reply("https://example.org/"+i),"resolve",i));
        assertEquals(StreamReliability.CACHE_LIMIT,cache.size());
        assertNull(cache.get("id0",2,100)); // eldest evicted
        assertNotNull(cache.get("id"+(StreamReliability.CACHE_LIMIT+2),2,100));
        cache.put("abcdefghijk",1,reply("https://example.org/low"),"recovery",200);
        cache.put("abcdefghijk",3,reply("https://example.org/max"),"resolve",200);
        cache.invalidate("abcdefghijk");
        assertNull(cache.get("abcdefghijk",1,201));
        assertNull(cache.get("abcdefghijk",3,201));
    }
    @Test public void qualityDropIsOneStepAndNeverBelowLow(){
        assertEquals(2,StreamReliability.droppedQuality(3));
        assertEquals(1,StreamReliability.droppedQuality(2));
        assertEquals(1,StreamReliability.droppedQuality(0));
        assertEquals(1,StreamReliability.droppedQuality(1));
        assertEquals(1,StreamReliability.droppedQuality(-5));
        assertEquals(2,StreamReliability.droppedQuality(99));
    }
    @Test public void slowThresholdsAndPrepareTimeouts(){
        assertFalse(StreamReliability.slowResolve(StreamReliability.SLOW_RESOLVE_MS-1));
        assertTrue(StreamReliability.slowResolve(StreamReliability.SLOW_RESOLVE_MS));
        assertFalse(StreamReliability.slowFirstSound(StreamReliability.SLOW_FIRST_SOUND_MS-1));
        assertTrue(StreamReliability.slowFirstSound(StreamReliability.SLOW_FIRST_SOUND_MS));
        assertEquals(9000,StreamReliability.prepareTimeoutMs(0,60000));
        assertEquals(6500,StreamReliability.prepareTimeoutMs(1,60000));
        assertEquals(3000,StreamReliability.prepareTimeoutMs(0,3000));
        assertEquals(1,StreamReliability.prepareTimeoutMs(2,-10));
    }
    @Test public void loadingBudgetBoundsRetries(){
        long start=100000;
        assertFalse(StreamReliability.loadingExpired(start,start+StreamReliability.LOADING_BUDGET_MS-1,false));
        assertTrue(StreamReliability.loadingExpired(start,start+StreamReliability.LOADING_BUDGET_MS,false));
        assertTrue(StreamReliability.canRetry(start,start+1000,false));
        assertFalse(StreamReliability.canRetry(start,start+StreamReliability.LOADING_BUDGET_MS,false));
        // Mid-playback recovery budget is per-recovery, not from request.
        assertTrue(StreamReliability.canRetry(start,start+3600000,true));
        assertTrue(StreamReliability.loadingExpired(start,start+StreamReliability.RECOVERY_BUDGET_MS,true));
        assertFalse(StreamReliability.loadingExpired(0,start+999999,false));
    }
    @Test public void prefetchDedupeDecisions(){
        long now=50000;
        assertEquals(StreamReliability.Prefetch.JOIN_INFLIGHT,
            StreamReliability.prefetchDecision(true,false,now,now));
        assertEquals(StreamReliability.Prefetch.ALREADY_CACHED,
            StreamReliability.prefetchDecision(false,true,now,now));
        assertEquals(StreamReliability.Prefetch.THROTTLED,
            StreamReliability.prefetchDecision(false,false,now-1000,now));
        assertEquals(StreamReliability.Prefetch.START,
            StreamReliability.prefetchDecision(false,false,now-StreamReliability.PREFETCH_THROTTLE_MS,now));
        assertEquals(StreamReliability.Prefetch.START,
            StreamReliability.prefetchDecision(false,false,0,now));
    }
    @Test public void longPauseStallThreshold(){
        assertFalse(StreamReliability.longPause(1000,1000+StreamReliability.LONG_PAUSE_MS-1));
        assertTrue(StreamReliability.longPause(1000,1000+StreamReliability.LONG_PAUSE_MS));
        assertFalse(StreamReliability.longPause(0,9999999));
        assertEquals(StreamReliability.STALL_MS,StreamReliability.stallThresholdMs(false));
        assertEquals(StreamReliability.STALL_AFTER_LONG_PAUSE_MS,StreamReliability.stallThresholdMs(true));
    }

    @Test public void cacheNeverStoresOrServesEmptyReplies(){
        StreamReliability.StreamUrlCache cache=new StreamReliability.StreamUrlCache();
        for(String bad:new String[]{null,"","not json","{\"urls\":[]}",
                "{\"urls\":[\"\"]}","{\"urls\":[\"http://example.org/a\"]}",
                "{\"error\":\"network\"}",
                "{\"urls\":[\"https://example.org/a?expire=1\"]}"})
            assertFalse(String.valueOf(bad),cache.put("abcdefghijk",2,bad,"resolve",0));
        assertEquals(0,cache.size());
        assertNull(cache.get("abcdefghijk",2,1));
        assertFalse(cache.fresh("abcdefghijk",2,1));
    }
    @Test public void joinPrefetchRecheckIsBounded(){
        assertTrue(StreamReliability.joinPrefetchRecheck(0,false,false));
        assertTrue(StreamReliability.joinPrefetchRecheck(
            StreamReliability.JOIN_PREFETCH_WAIT_MS-1,false,false));
        assertFalse(StreamReliability.joinPrefetchRecheck(
            StreamReliability.JOIN_PREFETCH_WAIT_MS,false,false));
        assertFalse(StreamReliability.joinPrefetchRecheck(0,true,false));
        assertFalse(StreamReliability.joinPrefetchRecheck(0,false,true));
    }
}
