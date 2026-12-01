package com.reaaurelis.levimusic.bridge;
import java.util.Locale;
import org.json.JSONObject;
/** Conservative cross-provider match. Never strip live, remix, cover or version suffixes. */
final class TrackIdentity {
    private TrackIdentity(){}
    static String normalize(String s){return s==null?"":java.text.Normalizer.normalize(s,java.text.Normalizer.Form.NFKC).trim().toLowerCase(Locale.ROOT).replaceAll("\\s+"," ");}
    static boolean same(JSONObject a,JSONObject b){
        if(a==null||b==null)return false;
        if(!a.optString("id").isEmpty()&&a.optString("id").equals(b.optString("id")))return true;
        String ai=a.optString("isrc"),bi=b.optString("isrc");
        String as=a.optString("spotifyId"),bs=b.optString("spotifyId");
        if(!as.isEmpty()&&as.equals(bs))return true;
        if(!ai.isEmpty()&&!bi.isEmpty())return ai.equalsIgnoreCase(bi);
        // Match metadata only across providers, with positive duration and identical unstripped titles.
        boolean cross=SpotifyLink.isTrackKey(a.optString("id"))!=SpotifyLink.isTrackKey(b.optString("id"));
        long ad=a.optLong("durationMs"),bd=b.optLong("durationMs");
        String t=normalize(a.optString("title")),r=normalize(a.optString("artist"));
        return cross&&ad>0&&bd>0&&Math.abs(ad-bd)<=2000&&!t.isEmpty()&&!r.isEmpty()&&!r.contains("unknown")&&t.equals(normalize(b.optString("title")))&&r.equals(normalize(b.optString("artist")));
    }
}
