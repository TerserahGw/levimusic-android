package com.reaaurelis.levimusic.embedded;

import java.util.LinkedHashMap;
import java.util.Map;

/** Pure stream-reliability policy (Beta15): short signed-URL cache, timeouts,
 * slow-network detection and temporary quality drop. No Android or I/O here,
 * so every decision is unit-testable with explicit monotonic timestamps.
 *
 * Quality modes (see AudioTuning.quality): 0=auto(~128k), 1=low(~64k),
 * 2=balanced(~128k), 3=max. A temporary drop never rewrites the user's
 * setting; it only changes the effective mode for one recovery attempt.
 */
final class StreamReliability {
    private StreamReliability(){}

    /** Signed URLs live for hours, but a cached reply is only trusted
     * briefly: long enough for prefetch -> play, back-skip and resume,
     * short enough that a stale/blocked URL is re-resolved quickly. */
    static final long CACHE_TTL_MS=90_000L;
    static final int CACHE_LIMIT=8;
    /** Resolve or first-sound at/above this marks the network slow, so the
     * next recovery re-resolves directly at dropped quality. */
    static final long SLOW_RESOLVE_MS=6_000L;
    static final long SLOW_FIRST_SOUND_MS=9_000L;
    /** Hard cap for one generation that has not produced sound yet,
     * across the initial attempt plus all bounded recoveries. */
    static final long LOADING_BUDGET_MS=75_000L;
    /** Same cap measured from the start of a mid-playback recovery. */
    static final long RECOVERY_BUDGET_MS=45_000L;
    static final long STALL_MS=12_000L;
    /** After a long pause the signed URL/buffer may be dead; surface a
     * stall (and recover at the saved position) sooner. */
    static final long LONG_PAUSE_MS=120_000L;
    static final long STALL_AFTER_LONG_PAUSE_MS=6_000L;
    static final long PREFETCH_THROTTLE_MS=5_000L;
    /** Beta16 join-prefetch: when play joins an in-flight prefetch for
     * the same track, wait briefly and recheck the stream cache before
     * paying for a duplicate resolve (the prefetch result may land
     * just after the first cache check). Bounded so a stuck/cancelled
     * prefetch never delays play for long. */
    static final long JOIN_PREFETCH_WAIT_MS=2_500L;
    static boolean joinPrefetchRecheck(long waitedMs,boolean prefetchDone,
                                       boolean cachedFresh){
        return !cachedFresh&&!prefetchDone&&waitedMs>=0
            &&waitedMs<JOIN_PREFETCH_WAIT_MS;
    }

    static int clampQuality(int mode){return Math.max(0,Math.min(3,mode));}
    /** One step down: max->balanced, auto/balanced->low, low stays low. */
    static int droppedQuality(int mode){
        int m=clampQuality(mode);
        return m==3?2:1;
    }
    static boolean slowResolve(long resolveMs){return resolveMs>=SLOW_RESOLVE_MS;}
    static boolean slowFirstSound(long firstSoundMs){return firstSoundMs>=SLOW_FIRST_SOUND_MS;}

    /** Per-candidate prepare timeout: first candidate gets the longest
     * chance, fallbacks fail faster; never past the prepare deadline. */
    static long prepareTimeoutMs(int candidateIndex,long remainingMs){
        long cap=candidateIndex<=0?9_000L:6_500L;
        return Math.max(1L,Math.min(cap,remainingMs));
    }
    static boolean loadingExpired(long requestedAt,long now,boolean hasPlayed){
        if(requestedAt<=0||now<requestedAt)return false;
        return now-requestedAt>=(hasPlayed?RECOVERY_BUDGET_MS:LOADING_BUDGET_MS);
    }
    /** A retry is only worth starting if some budget remains for it. */
    static boolean canRetry(long requestedAt,long now,boolean hasPlayed){
        // Mid-playback recoveries are bounded by route count plus the
        // per-recovery tick budget, not by the original request time.
        if(hasPlayed||requestedAt<=0)return true;
        return now-requestedAt<LOADING_BUDGET_MS-4_000L;
    }
    static long stallThresholdMs(boolean resumedAfterLongPause){
        return resumedAfterLongPause?STALL_AFTER_LONG_PAUSE_MS:STALL_MS;
    }
    static boolean longPause(long pausedAt,long now){
        return pausedAt>0&&now>=pausedAt&&now-pausedAt>=LONG_PAUSE_MS;
    }

    enum Prefetch { START, JOIN_INFLIGHT, ALREADY_CACHED, THROTTLED }
    /** Dedupe decision for prefetch requests: identical in-flight work is
     * joined (its result lands in the cache), a fresh cache entry needs
     * no work, and repeat attempts for the same id are throttled. */
    static Prefetch prefetchDecision(boolean sameIdInflight,boolean cachedFresh,
                                     long lastAttemptAt,long now){
        if(sameIdInflight)return Prefetch.JOIN_INFLIGHT;
        if(cachedFresh)return Prefetch.ALREADY_CACHED;
        if(lastAttemptAt>0&&now>=lastAttemptAt&&now-lastAttemptAt<PREFETCH_THROTTLE_MS)
            return Prefetch.THROTTLED;
        return Prefetch.START;
    }

    /** Bounded LRU of resolved stream replies, keyed by id+effective
     * quality so a quality change or a dropped-quality recovery never
     * reuses URLs ranked for another mode. Session-only, never persisted. */
    static final class StreamUrlCache {
        static final class Entry {
            final String reply,origin;final long storedAt;
            Entry(String reply,String origin,long storedAt){
                this.reply=reply;this.origin=origin;this.storedAt=storedAt;
            }
            long ageMs(long now){return now-storedAt;}
        }
        private final LinkedHashMap<String,Entry> entries=
            new LinkedHashMap<>(16,.75f,true);
        private long hits,misses;
        private static String key(String id,int quality){
            return id+"#"+clampQuality(quality);
        }
        synchronized Entry get(String id,int quality,long now){
            if(id==null||id.isEmpty()){misses++;return null;}
            String k=key(id,quality);
            Entry e=entries.get(k);
            if(e==null){misses++;return null;}
            if(now<e.storedAt||now-e.storedAt>=CACHE_TTL_MS
                    ||!PlaybackRecovery.hasCandidates(e.reply)){
                entries.remove(k);misses++;return null;
            }
            hits++;return e;
        }
        /** Freshness check without counting a hit/miss (prefetch dedupe). */
        synchronized boolean fresh(String id,int quality,long now){
            if(id==null||id.isEmpty())return false;
            Entry e=entries.get(key(id,quality));
            return e!=null&&now>=e.storedAt&&now-e.storedAt<CACHE_TTL_MS
                &&PlaybackRecovery.hasCandidates(e.reply);
        }
        synchronized boolean put(String id,int quality,String reply,String origin,long now){
            if(id==null||id.isEmpty()||!PlaybackRecovery.hasCandidates(reply))return false;
            entries.put(key(id,quality),new Entry(reply,origin==null?"resolve":origin,now));
            while(entries.size()>CACHE_LIMIT){
                Map.Entry<String,Entry> eldest=entries.entrySet().iterator().next();
                entries.remove(eldest.getKey());
            }
            return true;
        }
        /** Drop every quality variant of one track (its URLs just failed). */
        synchronized void invalidate(String id){
            if(id==null)return;
            entries.keySet().removeIf(k->k.startsWith(id+"#"));
        }
        synchronized void clear(){entries.clear();}
        synchronized int size(){return entries.size();}
        synchronized long hits(){return hits;}
        synchronized long misses(){return misses;}
    }
}
