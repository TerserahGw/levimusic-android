package com.reaaurelis.levimusic.embedded;
import org.junit.Test;
import static org.junit.Assert.*;
public class PlaybackRecoveryTest {
    @Test public void boundedRetriesAndNoOfflineNetwork(){
        // Routes: 1 same-quality re-resolve, 2 dropped-quality, 3 external.
        PlaybackRecovery r=new PlaybackRecovery();
        assertEquals(0,r.next(false,true));
        assertEquals(1,r.next(true,true));
        assertEquals(2,r.next(true,true));
        assertEquals(3,r.next(true,true));
        assertEquals(0,r.next(true,true));
        r.reset();r.usedExternal();
        assertEquals(1,r.next(true,true));assertEquals(2,r.next(true,true));
        assertEquals(0,r.next(true,true)); // external already tried
        r.reset();assertEquals(1,r.next(true,false));assertEquals(2,r.next(true,false));
        assertEquals(0,r.next(true,false));
    }
    @Test public void slowNetworkSkipsToDroppedQuality(){
        PlaybackRecovery r=new PlaybackRecovery();
        assertEquals(2,r.next(true,true,true));
        assertEquals(3,r.next(true,true,true));
        assertEquals(0,r.next(true,true,true));
        r.reset();assertEquals(2,r.next(true,false,true));assertEquals(0,r.next(true,false,true));
    }
    @Test public void stallNeedsContinuousBufferingWithoutProgress(){
        PlaybackRecovery.StallWatch w=new PlaybackRecovery.StallWatch();
        assertFalse(w.stalled(1000,true,true,5000));
        assertFalse(w.stalled(12999,true,true,5000));
        assertTrue(w.stalled(13000,true,true,5000));
        assertFalse(w.stalled(13001,true,false,5000));
        assertFalse(w.stalled(14000,true,true,5000));
        assertFalse(w.stalled(26000,true,true,5300));
        assertFalse(w.stalled(27000,false,true,5300));
        assertFalse(w.stalled(50000,true,true,5300));
        assertTrue(w.stalled(62000,true,true,5300));
        // Shorter threshold after a long pause.
        w.reset();
        assertFalse(w.stalled(100000,true,true,7000,StreamReliability.STALL_AFTER_LONG_PAUSE_MS));
        assertFalse(w.stalled(105999,true,true,7000,StreamReliability.STALL_AFTER_LONG_PAUSE_MS));
        assertTrue(w.stalled(106000,true,true,7000,StreamReliability.STALL_AFTER_LONG_PAUSE_MS));
    }
    @Test public void resolverDeadlineAndPrefetchValidation(){
        long deadline=PlaybackRecovery.resolveDeadline(1000);
        assertFalse(PlaybackRecovery.resolveExpired(0,99999));
        assertEquals(36000,deadline);
        assertFalse(PlaybackRecovery.resolveExpired(deadline,35999));
        assertTrue(PlaybackRecovery.resolveExpired(deadline,36000));
        assertTrue(PlaybackRecovery.resolveAcceptable(deadline,35999));
        assertFalse(PlaybackRecovery.resolveAcceptable(deadline,36000));
        assertFalse(PlaybackRecovery.resolveAcceptable(0,1000));
        assertEquals(21000,PlaybackRecovery.prepareDeadline(1000));
        assertFalse(PlaybackRecovery.hasCandidates(""));
        assertFalse(PlaybackRecovery.hasCandidates("{\"urls\":[]}"));
        assertFalse(PlaybackRecovery.hasCandidates("{\"error\":\"network\"}"));
        assertTrue(PlaybackRecovery.hasCandidates("{\"urls\":[\"https://example.org/audio\"]}"));
    }
    @Test public void resumePreservesPosition(){
        assertEquals(34567,PlaybackRecovery.resume(34567,180000));
        assertEquals(0,PlaybackRecovery.resume(-10,100));
        assertEquals(99750,PlaybackRecovery.resume(120000,100000));
        assertEquals(1200,PlaybackRecovery.resume(1200,0));
    }
}
