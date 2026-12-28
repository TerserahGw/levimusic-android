package com.reaaurelis.levimusic.bridge;

/** Beta22: LRCLIB Lyricsfile word timing + plain tier parsing. */
public final class LyricsSourceSmoke {
    public static void main(String[] args){
        String yaml="version: '1.0'\nmetadata:\n  title: 'Song'\nlines:\n"+
            "  - text: 'A synchronized lyric line'\n    start_ms: 12000\n    end_ms: 15500\n"+
            "    words:\n      - text: 'A '\n        start_ms: 12000\n        end_ms: 12800\n"+
            "      - text: 'synchronized '\n        start_ms: 12800\n        end_ms: 14000\n"+
            "      - { text: 'lyric ', start_ms: 14000, end_ms: 14800 }\n"+
            "      - text: 'line'\n        start_ms: 14800\n        end_ms: 15500\n"+
            "  - text: 'Second line here'\n    start_ms: 16000\n    end_ms: 19000\n"+
            "  - text: 'Third line'\n    start_ms: 20000\n    end_ms: 23000\n"+
            "plain: |\n  A synchronized lyric line\n";
        String rich=LyricsSourceParse.lyricsfile(yaml);
        require(rich.contains("[00:12.000]"),rich);
        require(rich.contains("<00:12.000>A "),rich);
        require(rich.contains("<00:12.800>synchronized "),rich);
        require(rich.contains("<00:14.000>lyric "),rich);
        require(rich.contains("<00:15.500>"),rich);
        require(rich.contains("[00:16.000] Second line here"),rich);
        require(!rich.contains("plain"),rich);
        require(LyricsSourceParse.lyricsfile("not yaml").isEmpty(),"garbage");
        require(LyricsSourceParse.lyricsfile("").isEmpty(),"empty");
        String plain=LyricsSourceParse.plainToLrc(
            "[Verse 1]\nFirst line\nSecond line\nThird line\n",180000);
        require(plain.contains("First line")&&plain.contains("Third line"),plain);
        require(!plain.contains("Verse"),plain);
        require(LyricsSourceParse.plainToLrc("only\ntwo\n",180000).isEmpty(),"short plain");
        System.out.println("LyricsSourceSmoke OK");
    }
    private static void require(boolean value,String result){
        if(!value)throw new AssertionError(result);
    }
}
