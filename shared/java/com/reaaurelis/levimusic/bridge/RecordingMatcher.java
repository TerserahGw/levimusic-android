package com.reaaurelis.levimusic.bridge;

import java.text.Normalizer;
import java.util.Locale;
import java.util.Set;

/** Conservative, deterministic match: reject wrong artists, versions and durations. */
public final class RecordingMatcher {
    private RecordingMatcher(){}
    static String norm(String s){
        if(s==null)return "";
        return Normalizer.normalize(s,Normalizer.Form.NFKC).toLowerCase(Locale.ROOT)
            .replaceAll("[\\p{P}\\p{S}\\s]+"," ").trim();
    }
    private static String compact(String s){return norm(s).replace(" ","");}
    private static String clean(String s){
        if(s==null)return "";
        return norm(s.replaceAll("(?iu)[\\[(（【]\\s*(?:official\\s+(?:music\\s+)?(?:video|audio|lyric(?:s)?(?:\\s+video)?)|lyrics?|audio|mv|pv|visualizer|hd|4k|字幕|歌詞|公式|ミュージックビデオ)\\s*[\\])）】]"," ")
            .replaceAll("(?iu)\\s*[-–—|]\\s*(?:official\\s+(?:music\\s+)?(?:video|audio)|lyrics?|audio|mv|pv|visualizer)\\s*$",""));
    }
    private static final String[] VARIANTS={"live","acoustic","remix","remaster","instrumental","karaoke","cover","sped up","slowed","nightcore","reverb","extended","radio edit","demo","clean","explicit","piano version","orchestra","8d","lofi","lo fi","mashup","tribute","reaction","fanmade","fan made","8 bit","full album","メドレー","ライブ","カバー","弾き語り","アコースティック","リミックス"};
    private static boolean word(String text,String key){
        return (" "+text+" ").contains(" "+key+" ")||(key.codePoints().anyMatch(c->c>127)&&text.contains(key));
    }
    private static String removeArtist(String title,String artist){
        String n=clean(title),a=norm(artist);
        if(!a.isEmpty()&&n.startsWith(a+" "))n=n.substring(a.length()+1);
        if(!a.isEmpty()&&n.endsWith(" "+a))n=n.substring(0,n.length()-a.length()-1);
        return n;
    }
    private static double similarity(String a,String b){
        a=compact(a);b=compact(b);
        if(a.equals(b)&&!a.isEmpty())return 1;
        if(a.isEmpty()||b.isEmpty())return 0;
        if(a.length()>220||b.length()>220)return 0;
        int[] last=new int[b.length()+1],next=new int[b.length()+1];
        for(int j=0;j<last.length;j++)last[j]=j;
        for(int i=1;i<=a.length();i++){next[0]=i;for(int j=1;j<=b.length();j++)next[j]=Math.min(Math.min(next[j-1]+1,last[j]+1),last[j-1]+(a.charAt(i-1)==b.charAt(j-1)?0:1));int[] tmp=last;last=next;next=tmp;}
        return 1.0-(double)last[b.length()]/Math.max(a.length(),b.length());
    }
    /** Album and ISRC are corroboration, not a substitute for recording identity. */
    public static int scoreWithMetadata(String title,String artist,long duration,String album,String isrc,
                                        String candidateTitle,String candidateArtist,long candidateDuration,String candidateAlbum,String candidateIsrc){
        int base=score(title,artist,duration,candidateTitle,candidateArtist,candidateDuration);
        if(base<0)return -1;
        String a=isrc==null?"":isrc.toUpperCase(Locale.ROOT),b=candidateIsrc==null?"":candidateIsrc.toUpperCase(Locale.ROOT);
        if(a.matches("[A-Z0-9]{12}")&&b.matches("[A-Z0-9]{12}")){
            if(!a.equals(b))return -1;
            base+=18;
        }
        String x=compact(album),y=compact(candidateAlbum);
        if(!x.isEmpty()&&!y.isEmpty()&&x.equals(y))base+=8;
        return base;
    }
    public static int score(String title,String artist,long duration,String videoTitle,String uploader,long videoDuration){
        String expected=clean(title), actual=clean(videoTitle);
        if(expected.isEmpty()||norm(artist).isEmpty()||actual.isEmpty()||duration<=0||videoDuration<=0)return -1;
        String first=artist.split(",\\s*|\\u00a0",2)[0].trim();
        String channel=norm(uploader).replaceAll(" (?:topic|official|vevo)$","");
        String a=norm(first);
        if(a.isEmpty())return -1;
        boolean artistChannel=compact(channel).equals(compact(a))||compact(channel).equals(compact(a)+"vevo")||compact(channel).equals(compact(a)+"official");
        boolean artistTitle=word(actual,a);
        if(!artistChannel&&!artistTitle)return -1;
        for(String v:VARIANTS)if(word(actual,v)!=word(expected,v))return -1;
        String stripped=removeArtist(videoTitle,first);
        double sim=Math.max(similarity(expected,actual),similarity(expected,stripped));
        if(sim<0.90)return -1;
        long delta=Math.abs(duration-videoDuration), tolerance=Math.max(5000,Math.min(12000,duration/25));
        if(delta>tolerance)return -1;
        int score=(int)Math.round(sim*60)+(artistChannel?26:18)+(int)Math.round(15*(1.0-(double)delta/tolerance));
        if(norm(uploader).endsWith(" topic"))score+=4;
        if(norm(videoTitle).contains("official audio"))score+=3;
        return score>=85?score:-1;
    }
}
