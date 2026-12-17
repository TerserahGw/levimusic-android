package com.reaaurelis.levimusic.embedded;
import org.junit.Test;
import static org.junit.Assert.*;
import java.util.*;
public class StreamCandidatePolicyTest {
    private static final long NOW=1_797_000_000_000L;
    @Test public void rejectsExpiredAndRetainsUnsigned(){
        assertFalse(StreamCandidatePolicy.fresh("https://example.org/a?expire=1796999999",NOW));
        assertFalse(StreamCandidatePolicy.fresh("https://example.org/a?expire=1797000015",NOW));
        assertTrue(StreamCandidatePolicy.fresh("https://example.org/a?expire=1797000016",NOW));
        assertTrue(StreamCandidatePolicy.fresh("https://example.org/a?foo=1",NOW));
        assertTrue(StreamCandidatePolicy.fresh("https://example.org/a?expire=abc",NOW));
        assertFalse(StreamCandidatePolicy.fresh("http://example.org/a",NOW));
    }
    @Test public void selectsOriginalThenDifferentFormatAndDistinctUrl(){
        List<StreamCandidatePolicy.Candidate> c=Arrays.asList(
            new StreamCandidatePolicy.Candidate("https://example.org/dub","AAC",0,999),
            new StreamCandidatePolicy.Candidate("https://example.org/expired?expire=100","AAC",3,999),
            new StreamCandidatePolicy.Candidate("https://example.org/a","AAC",3,100),
            new StreamCandidatePolicy.Candidate("https://example.org/b","AAC",3,90),
            new StreamCandidatePolicy.Candidate("https://example.org/c","OPUS",3,80),
            new StreamCandidatePolicy.Candidate("https://example.org/a","AAC",3,99));
        assertEquals(Arrays.asList("https://example.org/a","https://example.org/c","https://example.org/b"),StreamCandidatePolicy.select(c,NOW));
    }
}
