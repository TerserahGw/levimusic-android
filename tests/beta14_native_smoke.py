#!/usr/bin/env python3
"""Beta14 native optimization assertions (source-level, no device).

Covers: in-flight dedupe (search/suggest/lyrics/discovery), bounded LRU
cover cache + negative cache, byte-bounded Java catalog cache, profile
switch in-memory cache with invalidation, idle poll-stop + merged worker
wakeups, lazy stats/storage init, additive diagnostics fields.
Hard rule: no quality/feature reduction vs Beta13.
"""
from pathlib import Path

root = Path(__file__).resolve().parent.parent
levi = (root / "src/LeviMusic.cpp").read_text()
dispatcher = (root / "embedded_engine/src/main/java/com/reaaurelis/levimusic/embedded/DiscoveryDispatcher.java").read_text()
engine = (root / "embedded_engine/src/main/java/com/reaaurelis/levimusic/embedded/LocalEngine.java").read_text()

# --- In-flight dedupe: native search reuses identical busy search ---
assert "if(!more&&catalogBusy_&&query==catalogQuery_){++dedupedRequests_;return true;}" in levi
# Repeat after completion still refreshes (dedupe only while busy).
assert levi.count("catalogBusy_=true;") >= 1 and "catalogBusy_=false;" in levi
# Suggest: identical queued job kept, different query still replaces.
assert "j.action==Action::Suggest&&j.query==value" in levi
assert "std::erase_if(jobs_,[](const Job& j){return j.action==Action::Suggest;});" in levi
# Lyrics: identical pending/executing request joins (serial adopted),
# prefetch serial 0 never joins, source change (preferred) never dedupes.
assert "lyricInFlightActive_" in levi and "joinSerial=previousPending.serial" in levi
assert "lyricInFlight_.serial!=0" in levi and "a.preferred==b.preferred" in levi
assert "lyricPending_=!lyricDeduped||joinPending;" in levi
# Java discovery: identical in-flight search/suggest joins, same ticket.
assert "input.equals(inFlightInput)&&current!=null&&!current.isDone()" in dispatcher
assert "return Long.toString(inFlightTicket);" in dispatcher
assert "q.equals(inFlightHint)&&suggestion!=null&&!suggestion.isDone()" in dispatcher
# Pre-existing dedupe retained (honest audit): prefetch + related + lyric prefetch.
assert "next.equals(prefetchId)" in (root / "embedded_engine/src/main/java/com/reaaurelis/levimusic/embedded/AsyncPlayback.java").read_text()
assert "prefetchNextLyrics" in levi and "lyricPrefetchPending_" in levi

# --- Cover cache: 120-entry LRU, 240 registration cap, 60s negative cache ---
assert "while(coverImages_.size()>120" in levi
assert "coverCount_>=240" in levi and "coverCount_>=120" not in levi
assert "coverLru_" in levi and "coverFailures_" in levi
assert "now-fail->second<std::chrono::seconds(60)" in levi
assert "coverFailures_.size()>240" in levi
assert "++coverCacheHits_" in levi and "++coverCacheMisses_" in levi
# Evicted cover textures stay registered in the launcher (no unregister),
# so tracks still referencing the imageId keep displaying.

# --- Java catalog cache: bounded entries AND bytes, hit/miss counters ---
assert "CACHE_LIMIT=24" in engine and "CACHE_BYTES=1_500_000" in engine
assert "catalogCacheBytes>CACHE_BYTES" in engine
assert "catalogCacheHits" in engine and "catalogCacheMisses" in engine
assert "catalogCacheBytes=0" in engine  # reset on close

# --- Profile switch cache: snapshot on switch-away after persisting ---
assert "struct ProfileSnapshot" in levi and "profileCache_" in levi
switch = levi[levi.index("bool switchProfile"):]
switch = switch[:switch.index("std::string createProfile")]
# Writes still persist before snapshot/restore, in original order.
assert switch.index("saveLocalPlaylists();savePlayCounts();saveListening();saveProfileExtras();saveContextMoments();") \
    < switch.index("stashActiveProfile();") < switch.index("restoreCachedProfile(id)")
# Disk path retained for never-opened profiles.
assert 'readLocalPlaylists(dir/"playlists.dat")' in switch
assert "loadPlayCounts();loadListening();loadProfileExtras();loadContextMoments();" in switch
# Invalidation: backup import into inactive profile + delete erase cache.
assert "profileCache_.erase(pid);" in levi
assert "profileCache_.erase(id);" in levi
# Snapshot covers all per-profile state incl. storage flags.
for field in ("playlists", "collectionMeta", "playCounts", "listeningDays",
              "importedSources", "playlistCovers", "sleepChoice",
              "contextStore", "momentsStore", "readFromBackup", "storageBlocked"):
    assert field in levi, field

# --- Idle: poll fully stops, spectrum off, merged 1s wakeups ---
assert "workerIdle_.load()?1000:100" in levi
assert "spectrumIdle_=idle;workerIdle_=idle;" in levi
# Idle requires nothing else pending (discovery/extensions/downloads/related).
for pending in ("pendingDiscoveryTicket.empty()", "!extensionProbeBusy_.load()",
                "!offlineBusy_.load()", "downloadPending.empty()",
                "downloadActive.id.empty()", "relatedTrack.empty()",
                "sleepDeadlineMs_.load()==0"):
    assert pending in levi, pending
# No 500ms idle poll remains; only 5s heartbeat for a loaded paused track.
assert "milliseconds(500)){player.poll" not in levi
assert "player.loadedPaused()&&nowPoll-lastPollAt>=std::chrono::seconds(5)" in levi
# Spectrum gate unchanged from Beta7.
assert "if(spectrumIdle_.load())return false;" in levi
# Stats/storage scan skipped while idle+menu closed; download signature
# skipped only after the empty state was published.
assert "!(spectrumIdle_.load()&&!menuOpenNow&&!webVisible_.load())" in levi
assert "downloadSigPublishedEmpty" in levi

# --- Lazy init: stats/storage scans off load path, first worker tick ---
load = levi[levi.index("loadPlayCounts();loadListening();loadProfileExtras();loadContextMoments();\n            // Beta14 lazy init"):]
assert "refreshProfileStats();refreshOfflineStorage();" not in load[:600]
# Worker refresh block still runs them (feature not removed).
assert "refreshProfileStats();refreshOfflineStorage();refreshContextJson();" in levi

# --- Diagnostics: additive web-state fields, menuOpenMs retained ---
for field in ("menuOpenMs", "libraryLoadMs", "coverCacheHits", "coverCacheMisses",
              "dedupedRequests", "profileCacheHits", "workerIdle"):
    assert f'\\"{field}\\":' in levi, field
assert "libraryLoadMs_=" in levi

print("beta14 native smoke ok")
