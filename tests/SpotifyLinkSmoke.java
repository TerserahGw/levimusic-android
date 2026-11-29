import com.reaaurelis.levimusic.bridge.SpotifyLink;
public class SpotifyLinkSmoke {
    private static final String ID="3n3Ppam7vgaVa1iaRUc9Lp";
    private static void ok(boolean b){if(!b)throw new AssertionError();}
    public static void main(String[] args){
        for(String s:new String[]{
            "https://open.spotify.com/track/"+ID+"?si=123",
            "https://open.spotify.com/intl-id/track/"+ID+"/",
            "https://open.spotify.com/embed/track/"+ID,
            "spotify:track:"+ID
        }){
            SpotifyLink link=SpotifyLink.parse(s);
            ok(link!=null&&!link.isPlaylist()&&link.id.equals(ID));
            ok(link.uri().equals("spotify:track:"+ID));
            ok(link.trackKey().equals("spotify_"+ID));
        }
        ok(SpotifyLink.parse("https://open.spotify.com/playlist/"+ID).isPlaylist());
        for(String s:new String[]{
            null,"https://open.spotify.com.evil.test/track/"+ID,
            "https://evil.test@open.spotify.com/track/"+ID,
            "http://open.spotify.com/track/"+ID,
            "https://open.spotify.com:444/track/"+ID,
            "https://open.spotify.com/track/"+ID+"/other",
            "spotify:track:bad","spotify:album:"+ID,"https://open.spotify.com/track/%61"+ID
        })ok(SpotifyLink.parse(s)==null);
        System.out.println("SpotifyLink smoke passed");
    }
}
