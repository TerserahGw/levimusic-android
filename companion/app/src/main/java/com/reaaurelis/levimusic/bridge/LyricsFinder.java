package com.reaaurelis.levimusic.bridge;

import android.content.Context;
import android.util.Log;
import org.json.JSONArray;
import org.json.JSONObject;
import org.schabi.newpipe.extractor.MediaFormat;
import org.schabi.newpipe.extractor.ServiceList;
import org.schabi.newpipe.extractor.stream.StreamInfo;
import org.schabi.newpipe.extractor.stream.SubtitlesStream;
import java.io.InputStream;
import java.net.URL;
import java.net.URLConnection;
import java.net.URLEncoder;
import java.nio.charset.StandardCharsets;
import java.util.ArrayList;
import java.util.List;
import java.util.Locale;
import java.util.concurrent.Callable;
import java.util.concurrent.ExecutorCompletionService;
import java.util.concurrent.ExecutorService;
import java.util.concurrent.Executors;
import java.util.concurrent.Future;
import java.util.concurrent.TimeUnit;

/** Local LRC, word-timed TTML, multiple synced providers and video captions. */
public final class LyricsFinder {
    private static final String TAG="LeviMusicLyrics";
    private static final ExecutorService SOURCES=Executors.newFixedThreadPool(8,task->{
        Thread thread=new Thread(task,"LeviMusic-LyricsSource");thread.setDaemon(true);return thread;
    });
    private LyricsFinder(){}
    private static String enc(String text){
        try{return URLEncoder.encode(text==null?"":text,"UTF-8");}catch(Exception e){return "";}
    }
    private static String fetch(String address){
        try{
            URLConnection connection=new URL(address).openConnection();
            connection.setConnectTimeout(4500);connection.setReadTimeout(address.contains("api.liriqo-alfarrizi.my.id")?12000:6500);
            connection.setRequestProperty("User-Agent","LeviMusic/1.8.3 (Android; lyrics client)");
            try(InputStream stream=connection.getInputStream()){
                byte[] data=stream.readNBytes(500000);
                return new String(data,StandardCharsets.UTF_8);
            }
        }catch(Exception e){Log.d(TAG,"Lyrics source unavailable: "+new URLSafe(address).host);return "";}
    }
    private static final class URLSafe {
        final String host;
        URLSafe(String address){String value="";try{value=new URL(address).getHost();}catch(Exception ignored){}host=value;}
    }
    private static String normalize(String s){
        return LyricTitle.normalize(s);
    }
    private static int score(String wantTitle,String wantArtist,int durationMs,
                             String gotTitle,String gotArtist,long gotDurationMs){
        String title=normalize(wantTitle),candidate=normalize(gotTitle);
        if(title.isEmpty()||candidate.isEmpty()||!LyricTitle.compatibleRecording(wantTitle,gotTitle))return -1;
        int score=title.equals(candidate)?100:Math.min(title.length(),candidate.length())>=4
            && (title.contains(candidate)||candidate.contains(title))?55:-1;
        if(score<0)return -1;
        String artist=normalize(wantArtist),other=normalize(gotArtist);
        if(!artist.isEmpty()&&!other.isEmpty()){
            if(artist.equals(other))score+=55;
            else if(artist.contains(other)||other.contains(artist))score+=25;
            else if(!artist.contains("topic")&&!other.contains("topic"))score-=30;
        }
        if(durationMs>0&&gotDurationMs>0){
            long delta=Math.abs((long)durationMs-gotDurationMs);
            if(delta>Math.max(8000L,Math.min(15000L,durationMs/16L)))return -1;
            score+=delta<=3000?35:delta<=8000?18:3;
        }
        return score;
    }
    private static boolean hasTimedLyrics(String raw){
        return raw!=null&&raw.matches("(?s).*\\[\\d{1,3}:\\d{2}(?:[.\\:]\\d+)?\\].*");
    }
    private static boolean hasWordTiming(String raw){
        return raw!=null&&raw.matches("(?s).*<\\d{1,3}:\\d{2}(?:[.\\:]\\d+)?>.*");
    }
    private static double wordCoverage(String raw){
        if(raw==null||raw.isEmpty())return 0;
        int lines=0,rich=0;
        for(String row:raw.split("\\r?\\n"))if(hasTimedLyrics(row)&&!row.replaceAll("\\[[^]]*\\]|<[^>]*>","").trim().isEmpty()){
            lines++;if(hasWordTiming(row))rich++;
        }
        return lines==0?0:(double)rich/lines;
    }
    // Reject short, badly offset or empty responses before selecting a provider.
    static boolean usable(String raw,int duration){
        if(!hasTimedLyrics(raw)||raw.length()>500000)return false;
        int lines=0;long last=-1;
        for(String row:raw.split("\\r?\\n")){
            java.util.regex.Matcher m=java.util.regex.Pattern.compile(
                "^\\[(\\d{1,3}):(\\d{2})(?:[.:](\\d{1,3}))?\\]\\s*(.*)$").matcher(row);
            if(!m.find()||m.group(4).replaceAll("<\\d{1,3}:\\d{2}[.:]\\d{1,3}>","").trim().isEmpty())continue;
            long fraction=m.group(3)==null?0:Long.parseLong((m.group(3)+"000").substring(0,3));
            long at=Long.parseLong(m.group(1))*60000+Long.parseLong(m.group(2))*1000+fraction;
            if(at<last||duration>0&&at>duration+12000L)return false;
            last=at;++lines;
        }
        return lines>=3;
    }
    // The public lrc.red catalogue indexes Apple-style TTML by recording ISRC.
    // Match the recording before requesting its document to avoid wrong edits.
    private static String lrcRed(String title,String artist,int duration){
        try{
            JSONObject search=new JSONObject(fetch("https://lrc.red/search.json?q="+enc(title+" "+artist)));
            JSONArray hits=search.optJSONArray("hits");if(hits==null)return "";
            int best=-1;String isrc="";
            for(int i=0;i<Math.min(hits.length(),30);i++){
                JSONObject hit=hits.optJSONObject(i);if(hit==null)continue;
                String code=hit.optString("isrc").toUpperCase(Locale.ROOT);
                if(!code.matches("[A-Z]{2}[A-Z0-9]{3}\\d{7}"))continue;
                if(!normalize(title).equals(normalize(hit.optString("title"))))continue;
                double seconds=hit.optDouble("duration",0);
                if(duration>0&&seconds>0&&Math.abs(duration/1000.0-seconds)>3.0)continue;
                int rank=score(title,artist,duration,hit.optString("title"),
                    hit.optString("artist"),(long)(seconds*1000));
                if(rank>best){best=rank;isrc=code;}
            }
            if(best<130||isrc.isEmpty())return "";
            String raw=WordTimedTtml.convert(fetch("https://lrc.red/s/"+isrc+".ttml"));
            return usable(raw,duration)?raw:"";
        }catch(Exception ignored){return "";}
    }
    private static String betterLyrics(String title,String artist,int duration){
        if(title.isEmpty()||artist.isEmpty()||duration<=0)return "";
        try{
            JSONObject answer=new JSONObject(fetch("https://lyrics-api.boidu.dev/getLyrics?s="+
                enc(title)+"&a="+enc(artist)+"&d="+duration/1000));
            String raw=WordTimedTtml.convert(answer.optString("ttml"));
            return usable(raw,duration)?raw:"";
        }catch(Exception ignored){return "";}
    }
    private static String kugou(String title,String artist,int duration){
        if(title.isEmpty()||artist.isEmpty()||duration<=0)return "";
        try{
            JSONObject answer=new JSONObject(fetch("https://lyrics-api.boidu.dev/kugou/getLyrics?s="+
                enc(title)+"&a="+enc(artist)+"&d="+duration/1000));
            String raw=answer.optString("lyrics");
            return usable(raw,duration)?raw:"";
        }catch(Exception ignored){return "";}
    }
    private static String qq(String title,String artist,int duration){
        if(title.isEmpty()||artist.isEmpty()||duration<=0)return "";
        try{
            JSONObject answer=new JSONObject(fetch("https://api.betterlyrics.org/qq/getLyrics?s="+
                enc(title)+"&a="+enc(artist)+"&d="+duration/1000));
            String raw=WordTimedQrc.convert(answer.optString("lyrics"),title,artist,duration);
            return usable(raw,duration)?raw:"";
        }catch(Exception ignored){return "";}
    }
    private static String mark(long ms,char open,char close){
        return String.format(Locale.ROOT,"%c%02d:%02d.%03d%c",open,ms/60000,(ms/1000)%60,ms%1000,close);
    }
    // Evaluate every returned candidate, including native per-character and
    // syllable tracks. Do not manufacture word timestamps for line-only data.
    private static String liriqoTrack(JSONObject track,int duration){
        if(track==null||"plain".equals(track.optString("syncLevel")))return "";
        JSONArray timed=track.optJSONArray("timed");if(timed==null)return "";
        JSONArray topWords=track.optJSONArray("words");
        JSONObject mappedWords=track.optJSONObject("words");
        boolean nativeTiming=track.optBoolean("nativeWordTiming")||track.optBoolean("nativeRichsync");
        StringBuilder output=new StringBuilder();long last=-1;
        for(int i=0;i<Math.min(1000,timed.length());i++){
            JSONObject line=timed.optJSONObject(i);if(line==null||line.optBoolean("isInstrumental")||line.optBoolean("isCue"))continue;
            long at=line.optLong("start",-1),end=line.optLong("end",-1);
            String text=line.optString("text").trim().replaceAll("[\\r\\n]+"," ");
            if(at<0||at<last||duration>0&&at>duration+3000L||text.isEmpty())continue;
            last=at;output.append(mark(at,'[',']')).append(' ');
            JSONArray words=nativeTiming?line.optJSONArray("words"):null;
            if(nativeTiming&&words==null&&topWords!=null)words=topWords.optJSONArray(line.optInt("id",i));
            if(nativeTiming&&words==null&&mappedWords!=null)words=mappedWords.optJSONArray(line.optString("id",String.valueOf(i)));
            StringBuilder rich=new StringBuilder(),plain=new StringBuilder();
            long previous=-1,lastEnd=-1;boolean valid=words!=null&&words.length()>0&&words.length()<=160;
            if(valid)for(int k=0;k<words.length();k++){
                JSONObject word=words.optJSONObject(k);if(word==null){valid=false;break;}
                long wordAt=word.optLong("start",-1),wordEnd=word.optLong("end",-1);
                String token=word.optString("text");
                if(wordAt<at||wordAt<previous||wordAt>at+60000||wordEnd<=wordAt||wordEnd>at+60000||end>at&&wordEnd>end+500||token.trim().isEmpty()||token.indexOf('<')>=0||token.indexOf('>')>=0||token.indexOf('\n')>=0||token.indexOf('\r')>=0){valid=false;break;}
                // A gap marker terminates the preceding word without inventing
                // an additional token. The native parser keeps empty cues out.
                if(lastEnd>previous&&lastEnd<wordAt)rich.append(mark(lastEnd,'<','>'));
                rich.append(mark(wordAt,'<','>')).append(token);plain.append(token);
                previous=wordAt;lastEnd=wordEnd;
            }
            if(valid&&normalize(plain.toString()).equals(normalize(text))){
                rich.append(mark(lastEnd,'<','>'));output.append(rich);
            }else output.append(text);
            output.append('\n');
        }
        String raw=output.toString();return usable(raw,duration)?raw:"";
    }
    private static String[] liriqo(String title,String artist,int duration){
        if(title.isEmpty()||artist.isEmpty()||duration<=0)return new String[]{"",""};
        try{
            JSONObject root=new JSONObject(fetch("https://api.liriqo-alfarrizi.my.id/v1/lyrics?title="+
                enc(title)+"&artist="+enc(artist)+"&duration="+Math.round(duration/1000f)));
            JSONObject metadata=root.optJSONObject("metadata");
            if(metadata==null)return new String[]{"",""};
            int rank=score(title,artist,duration,metadata.optString("title"),metadata.optString("artist"),(long)(metadata.optDouble("duration",0)*1000));
            if(rank<130)return new String[]{"",""};
            JSONArray candidates=root.optJSONArray("tracks");JSONObject primary=root.optJSONObject("primary");
            String best="",provider="";double quality=-1;
            for(int i=-1;i<(candidates==null?0:Math.min(20,candidates.length()));i++){
                JSONObject candidate=i<0?primary:candidates.optJSONObject(i);if(candidate==null)continue;
                String raw=liriqoTrack(candidate,duration);if(raw.isEmpty())continue;
                double score=hasWordTiming(raw)?100+wordCoverage(raw)*100:1;
                if(score>quality){quality=score;best=raw;provider=candidate.optString("upstreamProvider",candidate.optString("provider","LiriQo"));}
            }
            return new String[]{best,"LiriQo / "+provider};
        }catch(Exception ignored){return new String[]{"",""};}
    }
    private static String lrclib(String title,String artist,int duration){
        try{
            if(!artist.isEmpty()&&duration>0&&duration<3600000){
                String address="https://lrclib.net/api/get?track_name="+enc(title)+"&artist_name="+enc(artist)
                    +"&duration="+Math.round(duration/1000f);
                JSONObject item=new JSONObject(fetch(address));
                String raw=item.optString("syncedLyrics");
                if(score(title,artist,duration,item.optString("trackName"),
                    item.optString("artistName"),(long)(item.optDouble("duration",0)*1000))>=100
                    &&usable(raw,duration))return raw;
            }
        }catch(Exception ignored){}
        for(String query:new String[]{"track_name="+enc(title)+"&artist_name="+enc(artist),
                                     "q="+enc(title+" "+artist)}){
            String response=fetch("https://lrclib.net/api/search?"+query);
            if(response.isEmpty())continue;
            try{
                JSONArray results=new JSONArray(response);
                int best=-1;String selected="";
                for(int i=0;i<Math.min(20,results.length());i++){
                    JSONObject item=results.optJSONObject(i);if(item==null||item.optBoolean("instrumental"))continue;
                    String raw=item.optString("syncedLyrics");if(!usable(raw,duration))continue;
                    int rank=score(title,artist,duration,item.optString("trackName"),
                        item.optString("artistName"),(long)(item.optDouble("duration",0)*1000));
                    if(rank>best){best=rank;selected=raw;}
                }
                if(best>=100)return selected;
            }catch(Exception ignored){}
        }
        return "";
    }
    private static String netease(String title,String artist,int duration){
        String response=fetch("https://music.163.com/api/search/get/web?s="+
            enc(title+" "+artist)+"&type=1&limit=8");
        if(response.isEmpty())return "";
        try{
            JSONArray songs=new JSONObject(response).optJSONObject("result").optJSONArray("songs");
            if(songs==null)return "";
            int best=-1;long id=0;
            for(int i=0;i<songs.length();i++){
                JSONObject item=songs.optJSONObject(i);if(item==null)continue;
                JSONArray artists=item.optJSONArray("artists");
                JSONObject singer=artists==null?null:artists.optJSONObject(0);
                String candidateArtist=singer==null?"":singer.optString("name");
                long ms=item.optLong("duration",item.optLong("dt",0));
                int rank=score(title,artist,duration,item.optString("name"),candidateArtist,ms);
                if(rank>best){best=rank;id=item.optLong("id");}
            }
            if(best<130||id<=0)return "";
            String amll=WordTimedTtml.convert(fetch("https://raw.githubusercontent.com/amll-dev/amll-ttml-db/refs/heads/main/ncm-lyrics/"+id+".ttml"));
            if(usable(amll,duration)&&hasWordTiming(amll))return amll;
            JSONObject lyric=new JSONObject(fetch("https://music.163.com/api/song/lyric?id="+id+"&lv=1&kv=0&tv=0&yv=0"));
            JSONObject yrc=lyric.optJSONObject("yrc");
            String rich=WordTimedYrc.convert(yrc==null?"":yrc.optString("lyric"),duration);
            if(usable(rich,duration)&&hasWordTiming(rich))return rich;
            JSONObject lrc=lyric.optJSONObject("lrc");
            String raw=lrc==null?"":lrc.optString("lyric");
            return usable(raw,duration)?raw:"";
        }catch(Exception ignored){return "";}
    }
    private static long timestamp(String time){
        try{
            String[] hms=time.trim().replace(',','.').split(":");
            double value=0;
            for(String part:hms)value=value*60+Double.parseDouble(part);
            return Math.round(value*1000);
        }catch(Exception e){return -1;}
    }
    static String vtt(String input){
        if(input==null||!input.startsWith("WEBVTT"))return "";
        StringBuilder lrc=new StringBuilder();long previous=-1;
        String[] rows=input.split("\\r?\\n");
        for(int i=0;i<rows.length;i++){
            String row=rows[i];int arrow=row.indexOf("-->");if(arrow<0)continue;
            long ms=timestamp(row.substring(0,arrow));if(ms<0)continue;
            StringBuilder body=new StringBuilder();
            while(++i<rows.length&&!rows[i].trim().isEmpty()){
                String cleaned=rows[i].replaceAll("<[^>]*>","")
                    .replace("&amp;","&").replace("&lt;","<").replace("&gt;",">")
                    .replace("&nbsp;"," ").replaceAll("\\s+"," ").trim();
                if(!cleaned.isEmpty()&&!cleaned.startsWith("[")){
                    if(body.length()>0)body.append(' ');
                    body.append(cleaned);
                }
            }
            if(body.length()>0&&ms!=previous){
                lrc.append(String.format(Locale.ROOT,"[%02d:%05.2f] ",ms/60000,(ms%60000)/1000.0));
                lrc.append(body).append('\n');previous=ms;
            }
        }
        return lrc.toString();
    }
    private static String captions(String videoUrl){
        if(videoUrl==null||!videoUrl.startsWith("https://www.youtube.com/watch?v="))return "";
        try{
            StreamInfo info=StreamInfo.getInfo(ServiceList.YouTube,videoUrl);
            List<SubtitlesStream> candidates=info.getSubtitles();
            for(SubtitlesStream subtitle:candidates){
                if(subtitle.isAutoGenerated()||subtitle.getFormat()!=MediaFormat.VTT)continue;
                String raw=vtt(fetch(subtitle.getContent()));
                if(raw.split("\\n").length>=3)return raw;
            }
        }catch(Exception e){Log.d(TAG,"Video captions unavailable");}
        return "";
    }
    private static final java.util.LinkedHashMap<String,String> automaticCache=new java.util.LinkedHashMap<>(16,.75f,true);
    static synchronized void clearAutomaticCache(Context context){automaticCache.clear();if(context!=null)context.getSharedPreferences("levimusic_auto_lyrics_v1",Context.MODE_PRIVATE).edit().clear().apply();}
    private static String cacheKey(String title,String artist,int duration,String videoUrl,String language){
        try{byte[] hash=java.security.MessageDigest.getInstance("SHA-256").digest((title+"|"+artist+"|"+duration+"|"+videoUrl+"|"+language).getBytes(java.nio.charset.StandardCharsets.UTF_8));return android.util.Base64.encodeToString(hash,android.util.Base64.NO_WRAP|android.util.Base64.URL_SAFE);}catch(Exception e){return "";}
    }
    private static synchronized JSONObject cachedLyrics(Context context,String key){
        if(key.isEmpty())return null;
        String raw=automaticCache.get(key);if(raw==null&&context!=null)raw=context.getSharedPreferences("levimusic_auto_lyrics_v1",Context.MODE_PRIVATE).getString(key,"");
        try{JSONObject entry=new JSONObject(raw==null?"":raw);long ttl=hasWordTiming(entry.optString("syncedLyrics"))?7L*24*3600*1000:15L*60*1000;if(System.currentTimeMillis()-entry.optLong("cachedAt")>ttl)return null;return entry;}catch(Exception ignored){return null;}
    }
    private static synchronized void cacheLyrics(Context context,String key,JSONObject result){
        if(key.isEmpty()||!result.optBoolean("success")||result.toString().length()>250000)return;
        try{result.put("cachedAt",System.currentTimeMillis());String value=result.toString();automaticCache.put(key,value);while(automaticCache.size()>32)automaticCache.remove(automaticCache.keySet().iterator().next());
            if(context!=null){android.content.SharedPreferences prefs=context.getSharedPreferences("levimusic_auto_lyrics_v1",Context.MODE_PRIVATE);android.content.SharedPreferences.Editor edit=prefs.edit();if(prefs.getAll().size()>=48&&!prefs.contains(key)){String oldest=null;long time=Long.MAX_VALUE;for(java.util.Map.Entry<String,?> e:prefs.getAll().entrySet()){long at=0;try{at=new JSONObject(String.valueOf(e.getValue())).optLong("cachedAt");}catch(Exception ignored){}if(at<time){oldest=e.getKey();time=at;}}if(oldest!=null)edit.remove(oldest);}edit.putString(key,value).apply();}
        }catch(Exception ignored){}
    }
    public static JSONObject find(Context context,String title,String artist,int duration,String videoUrl,String language){return find(context,title,artist,duration,videoUrl,language,0);}
    public static JSONObject find(Context context,String title,String artist,int duration,String videoUrl,String language,int preferred){
        String raw=LyricsStore.get(context,title,artist),source="local LRC";
        preferred=Math.max(0,Math.min(8,preferred));
        if(preferred!=0){String cleaned=LyricTitle.clean(title,artist);if(cleaned.isEmpty())cleaned=title;String chosen="",label="";switch(preferred){
            case 1:chosen=raw;label="local LRC";break;case 2:chosen=lrcRed(cleaned,artist,duration);label="lrc.red";break;
            case 3:chosen=betterLyrics(cleaned,artist,duration);label="BetterLyrics TTML";break;case 4:chosen=lrclib(cleaned,artist,duration);label="LRCLIB";break;
            case 5:chosen=netease(cleaned,artist,duration);label="NetEase / AMLL";break;case 6:chosen=qq(cleaned,artist,duration);label="QQ Music / BetterLyrics";break;
            case 7:String[] alt=liriqo(cleaned,artist,duration);chosen=alt[0];label=alt[1];break;case 8:chosen=captions(videoUrl);label="YouTube captions";break;
        }JSONObject explicit=new JSONObject();try{boolean ok=usable(chosen,duration);explicit.put("success",ok).put("source",ok?label:"Selected source unavailable").put("syncedLyrics",ok?chosen:"").put("romanizedLyrics",ok?LyricsRomanizer.lrc(chosen,title,language):"");}catch(Exception ignored){}return explicit;}
        String key=cacheKey(title,artist,duration,videoUrl,language);if(raw.isEmpty()){JSONObject cached=cachedLyrics(context,key);if(cached!=null)return cached;}
        // A line-only local import remains a reliable fallback, but must not
        // hide a real per-word source for the same recording.
        if(!hasWordTiming(raw)){
            final String lookupTitle=LyricTitle.clean(title,artist).isEmpty()?title:
                LyricTitle.clean(title,artist);
            final class Found {
                final String lyrics,provider;final int quality;
                Found(String l,String p,int q){lyrics=l;provider=p;quality=q;}
            }
            ExecutorCompletionService<Found> completed=new ExecutorCompletionService<>(SOURCES);
            List<Future<Found>> tasks=new ArrayList<>();
            tasks.add(completed.submit(()->new Found(lrcRed(lookupTitle,artist,duration),"lrc.red",80)));
            tasks.add(completed.submit(()->new Found(betterLyrics(lookupTitle,artist,duration),"BetterLyrics TTML",75)));
            tasks.add(completed.submit(()->new Found(lrclib(lookupTitle,artist,duration),"LRCLIB",50)));
            tasks.add(completed.submit(()->new Found(netease(lookupTitle,artist,duration),"NetEase / AMLL",86)));
            tasks.add(completed.submit(()->new Found(kugou(lookupTitle,artist,duration),"KuGou / BetterLyrics",40)));
            tasks.add(completed.submit(()->new Found(qq(lookupTitle,artist,duration),"QQ Music / BetterLyrics",84)));
            tasks.add(completed.submit(()->{
                String[] result=liriqo(lookupTitle,artist,duration);
                return new Found(result[0],result[1],result[0].contains("<")?78:55);
            }));
            tasks.add(completed.submit(()->new Found(captions(videoUrl),"YouTube captions",20)));
            final long deadline=System.nanoTime()+TimeUnit.SECONDS.toNanos(18);
            int best=raw.isEmpty()?-1:99;
            for(int i=0;i<tasks.size();i++){
                long remaining=deadline-System.nanoTime();if(remaining<=0)break;
                try{
                    Future<Found> next=completed.poll(remaining,TimeUnit.NANOSECONDS);
                    if(next==null)break;
                    Found found=next.get();
                    int quality=hasWordTiming(found.lyrics)?100+(int)(80*wordCoverage(found.lyrics))+found.quality/4:Math.min(90,found.quality);
                    if(quality>best&&usable(found.lyrics,duration)){
                        raw=found.lyrics;source=found.provider;best=quality;
                        if(best>=198&&wordCoverage(raw)>=0.97)break;
                    }
                }catch(InterruptedException interrupted){Thread.currentThread().interrupt();break;}catch(Exception ignored){/* an unavailable source does not block the rest */}
            }
            for(Future<Found> task:tasks)if(!task.isDone())task.cancel(true);
        }
        // Captions were already attempted in the bounded resolver; do not retry synchronously.
        JSONObject result=new JSONObject();
        try{result.put("success",!raw.isEmpty()).put("source",raw.isEmpty()?"none":source)
            .put("syncedLyrics",raw).put("romanizedLyrics",LyricsRomanizer.lrc(raw,title,language));}
        catch(Exception ignored){}
        if(!source.equals("local LRC")&&!Thread.currentThread().isInterrupted())cacheLyrics(context,key,result);
        return result;
    }
}

