package com.reaaurelis.levimusic.embedded;
import org.junit.Test;
import static org.junit.Assert.*;
public class PlaybackRecoveryTest {
    @Test public void boundedRetriesAndNoOfflineNetwork(){
        PlaybackRecovery r=new PlaybackRecovery();
        assertEquals(0,r.next(false,true));
        assertEquals(1,r.next(true,true));
        assertEquals(2,r.next(true,true));
        assertEquals(0,r.next(true,true));
        r.reset();r.usedExternal();
        assertEquals(1,r.next(true,true));assertEquals(0,r.next(true,true));
        r.reset();assertEquals(1,r.next(true,false));assertEquals(0,r.next(true,false));
    }
    @Test public void stallNeedsContinuousBufferingWithoutProgress(){
        PlaybackRecovery.StallWatch w=new PlaybackRecovery.StallWatch();
        assertFalse(w.stalled(1000,true,true,5000));
        assertFalse(w.stalled(15999,true,true,5000));
        assertTrue(w.stalled(16000,true,true,5000));
        assertFalse(w.stalled(16001,true,false,5000));
        assertFalse(w.stalled(17000,true,true,5000));
        assertFalse(w.stalled(31000,true,true,5300));
        assertFalse(w.stalled(32000,false,true,5300));
        assertFalse(w.stalled(50000,true,true,5300));
        assertTrue(w.stalled(65000,true,true,5300));
    }
    @Test public void resolverDeadlineAndPrefetchValidation(){
        assertTrue(PlaybackRecovery.prefetchFresh(1000,45999));
        assertFalse(PlaybackRecovery.prefetchFresh(1000,46000));
        assertFalse(PlaybackRecovery.prefetchFresh(1000,999));
        assertFalse(PlaybackRecovery.prefetchFresh(0,1000));
        long deadline=PlaybackRecovery.resolveDeadline(1000);
        assertFalse(PlaybackRecovery.resolveExpired(0,99999));
        assertFalse(PlaybackRecovery.resolveExpired(deadline,35999));
        assertTrue(PlaybackRecovery.resolveExpired(deadline,36000));
        assertTrue(PlaybackRecovery.resolveAcceptable(deadline,35999));
        assertFalse(PlaybackRecovery.resolveAcceptable(deadline,36000));
        assertFalse(PlaybackRecovery.resolveAcceptable(0,1000));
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
