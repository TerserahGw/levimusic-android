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
    @Test public void resumePreservesPosition(){
        assertEquals(34567,PlaybackRecovery.resume(34567,180000));
        assertEquals(0,PlaybackRecovery.resume(-10,100));
        assertEquals(99750,PlaybackRecovery.resume(120000,100000));
        assertEquals(1200,PlaybackRecovery.resume(1200,0));
    }
}
