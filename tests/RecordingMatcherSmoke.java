import com.reaaurelis.levimusic.bridge.RecordingMatcher;
public class RecordingMatcherSmoke {
    private static int s(String t,String a,long ms,String y,String c,long ym){return RecordingMatcher.score(t,a,ms,y,c,ym);}
    private static void ok(boolean x){if(!x)throw new AssertionError("recording match");}
    public static void main(String[] args){
        ok(s("Another Love","Tom Odell",244000,"Another Love","Tom Odell - Topic",244000)>85);
        ok(s("Another Love","Tom Odell",244000,"Tom Odell - Another Love (Official Video)","Tom Odell",248000)>85);
        ok(s("Another Love","Tom Odell",244000,"Another Love (Live)","Tom Odell",244000)<0);
        ok(s("Another Love","Tom Odell",244000,"Another Love","Other Artist",244000)<0);
        ok(s("Another Love","Tom Odell",244000,"Another Love (Sped Up)","Tom Odell",244000)<0);
        ok(s("Another Love","Tom Odell",244000,"Another Love","Tom Odell",200000)<0);
        ok(s("夜に駆ける","YOASOBI",262000,"夜に駆ける","YOASOBI - Topic",262000)>85);
        ok(s("Song - Acoustic","Artist",180000,"Song (Acoustic)","Artist - Topic",180000)>85);
        int base=s("Song","Artist",180000,"Song","Artist - Topic",180000);
        ok(RecordingMatcher.scoreWithMetadata("Song","Artist",180000,"Album","USABC1234567","Song","Artist - Topic",180000,"Album","USABC1234567")>base);
        ok(RecordingMatcher.scoreWithMetadata("Song","Artist",180000,"Album","USABC1234567","Song","Artist - Topic",180000,"Album","USABC1234568")<0);
        ok(RecordingMatcher.scoreWithMetadata("Song","Artist",180000,"Album",null,"Song","Artist - Topic",180000,"",null)==base);
        ok(RecordingMatcher.scoreWithMetadata("Song","Artist",180000,"Album","USABC1234567","Song (Live)","Artist - Topic",180000,"Album","USABC1234567")<0);
        ok(s("Song","Artist",180000,"Song (Mashup)","Artist - Topic",180000)<0);
        ok(s("Song","Artist",180000,"Artist - Song (Tribute)","Artist - Topic",180000)<0);
        System.out.println("RecordingMatcher smoke passed");
    }
}
