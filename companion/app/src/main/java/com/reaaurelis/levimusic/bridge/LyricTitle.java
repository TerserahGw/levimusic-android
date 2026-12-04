package com.reaaurelis.levimusic.bridge;

import java.util.Locale;
import java.util.regex.Pattern;

/** Normalizes upload decorations without changing the actual recording name. */
final class LyricTitle {
    private LyricTitle(){}
    private static final String PROMO="official|music\\s*video|lyrics?\\s*(?:music\\s*)?video|"+
        "visuali[sz]er|official\\s*audio|audio|4k|hd|with\\s*lyrics?|lirik(?:\\s*\\+?\\s*terjemahan)?|"+
        "romaji|romanized|sub(?:title)?s?";

    static String clean(String raw,String artist){
        String value=raw==null?"":raw.replace('\u00a0',' ').trim();
        if(value.isEmpty())return value;
        // Remove uploader prefixes only when they match the known artist.
        if(artist!=null&&!artist.trim().isEmpty()){
            value=value.replaceFirst("(?iu)^\\s*"+Pattern.quote(artist.trim())+
                "\\s*(?:[-–—:|]+|[\\\"“”])\\s*","");
        }
        // Decorations can be bracketed, or appear after //, |, and dash separators.
        value=value.replaceAll("(?iu)\\s*[\\[(][^\\])]*(?:"+PROMO+")[^\\])]*[\\])]\\s*"," ");
        value=value.replaceAll("(?iu)\\s*(?://|\\||[-–—])\\s*(?:"+PROMO+").*$","");
        // YouTube titles also commonly append the label without a separator.
        String previous;
        do{
            previous=value;
            value=value.replaceAll("(?iu)\\s+(?:"+PROMO+")\\s*$","").trim();
        }while(!value.equals(previous));
        value=value.replaceAll("\\s+"," ")
            .replaceAll("^[\\s\\-–—|:\"'“”]+|[\\s\\-–—|:\"'“”]+$","");
        return value.trim();
    }

    private static int versionMask(String raw){
        String s=raw==null?"":raw.toLowerCase(Locale.ROOT);
        int m=0;
        String[] qualifiers={"live","acoustic","instrumental","karaoke","remix","sped up","slowed","nightcore","cover","radio edit","extended mix"};
        for(int i=0;i<qualifiers.length;i++){
            String q=Pattern.quote(qualifiers[i]);
            if(Pattern.compile("(?iu)(?:\\(|\\[|[-–—]\\s+|\\|\\s*)[^)\\]]*?\\b"+q+"\\b|\\b"+q+"\\s*(?:version|ver\\.?|mix|edit)\\b|\\b"+q+"\\s*$").matcher(s).find())m|=1<<i;
        }
        return m;
    }
    static boolean compatibleRecording(String requested,String candidate){
        return versionMask(requested)==versionMask(candidate);
    }
    static String normalize(String raw){
        return clean(raw,"").toLowerCase(Locale.ROOT)
            .replaceAll("(?iu)\\s+-\\s+topic$","")
            .replaceAll("[^\\p{L}\\p{N}]+"," ").trim();
    }
}
