"""Build the embedded runtime from the SAME lyric parsers/providers and Spotify matcher as Bridge."""
from pathlib import Path
src=Path(__file__).resolve().parent.parent/"companion/app/src/main/java/com/reaaurelis/levimusic/bridge"
dst=Path(__file__).resolve().parent/"build/generated/shared/com/reaaurelis/levimusic/embedded"
dst.mkdir(parents=True,exist_ok=True)
for name in ["LyricsFinder","LyricsRomanizer","LyricsStore","LyricTitle","LyricText","WordTimedQrc","WordTimedTtml","WordTimedYrc","SpotifyLink","SpotifyConverter","RecordingMatcher","AudioFormat","AudioTuning"]:
    s=(src/(name+".java")).read_text(encoding="utf-8").replace("package com.reaaurelis.levimusic.bridge;","package com.reaaurelis.levimusic.embedded;")
    if name=="LyricsFinder":
        s=s.replace('String raw=LyricsStore.get(context,title,artist),source="local LRC";','String raw=context==null?"":LyricsStore.get(context,title,artist),source="local LRC";')
        s=s.replace('StreamInfo info=StreamInfo.getInfo(ServiceList.YouTube,videoUrl);','StreamInfo info=LocalEngine.captionInfo(videoUrl);')
        s=s.replace('byte[] data=stream.readNBytes(500000);','java.io.ByteArrayOutputStream out=new java.io.ByteArrayOutputStream(); byte[] buf=new byte[8192]; int n; while(out.size()<500000 && (n=stream.read(buf,0,Math.min(buf.length,500000-out.size())))!=-1){if(Thread.currentThread().isInterrupted())return "";out.write(buf,0,n);} byte[] data=out.toByteArray();')
        s=s.replace('    private LyricsFinder(){}','    private LyricsFinder(){}\n    static void close(){SOURCES.shutdownNow();}')
        s=s.replace('if(raw.isEmpty()){raw=captions(videoUrl);','if(raw.isEmpty()&&!Thread.currentThread().isInterrupted()){raw=captions(videoUrl);')
        s=s.replace('}catch(Exception ignored){/* an unavailable source does not block the rest */}','}catch(InterruptedException interrupted){Thread.currentThread().interrupt();break;}catch(Exception ignored){/* an unavailable source does not block the rest */}')
    if name=="SpotifyConverter":
        s=s.replace('private static final int MAX=100;','private static final int MAX=100;').replace('pool.invokeAll(jobs,180,TimeUnit.SECONDS)','pool.invokeAll(jobs,75,TimeUnit.SECONDS)')
        s=s.replace('if(best==null)throw new IOException','if(best==null||score<0)throw new IOException')
    (dst/(name+".java")).write_text(s,encoding="utf-8")
