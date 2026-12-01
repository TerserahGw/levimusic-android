package com.reaaurelis.levimusic.bridge;

import java.net.URI;
import java.util.Locale;
import java.util.regex.Pattern;

/** Strict Spotify source identity, independent of playback transport. */
public final class SpotifyLink {
    private static final Pattern ID=Pattern.compile("[A-Za-z0-9]{22}");
    private static final Pattern LOCALE=Pattern.compile("intl-[a-z]{2}(?:-[a-z]{2})?");
    public final String type,id;
    private SpotifyLink(String type,String id){this.type=type;this.id=id;}
    public static SpotifyLink parse(String input){
        if(input==null)return null;
        String s=input.trim();
        if(s.length()>2048)return null;
        if(s.startsWith("spotify:")){
            String[] p=s.split(":",-1);
            return p.length==3?of(p[1],p[2]):null;
        }
        try{
            // Ignore share tracking parameters; validate the canonical resource path.
            int suffix=s.length();int q=s.indexOf('?'),h=s.indexOf('#');
            if(q>=0)suffix=Math.min(suffix,q);if(h>=0)suffix=Math.min(suffix,h);
            URI u=new URI(s.substring(0,suffix));
            if(!"https".equalsIgnoreCase(u.getScheme())||
                !"open.spotify.com".equalsIgnoreCase(u.getHost())||
                u.getRawUserInfo()!=null||(u.getPort()!=-1&&u.getPort()!=443))return null;
            String path=u.getRawPath();
            if(path==null)return null;
            String[] parts=path.split("/",-1);
            int start=1;
            if(parts.length>start&&LOCALE.matcher(parts[start].toLowerCase(Locale.ROOT)).matches())start++;
            if(parts.length>start&&"embed".equals(parts[start]))start++;
            if(parts.length!=start+2&&!(parts.length==start+3&&parts[start+2].isEmpty()))return null;
            return of(parts[start],parts[start+1]);
        }catch(Exception e){return null;}
    }
    private static SpotifyLink of(String type,String id){
        if(!("track".equals(type)||"playlist".equals(type)||"album".equals(type))||!ID.matcher(id).matches())return null;
        return new SpotifyLink(type,id);
    }
    public static boolean isTrackKey(String id){return id!=null&&id.matches("spotify_[A-Za-z0-9]{22}");}
    public String uri(){return "spotify:"+type+":"+id;}
    public String url(){return "https://open.spotify.com/"+type+"/"+id;}
    public boolean isPlaylist(){return "playlist".equals(type)||"album".equals(type);}
    public String trackKey(){
        if(isPlaylist())throw new IllegalStateException("Playlist is not a track");
        return "spotify_"+id;
    }
}
