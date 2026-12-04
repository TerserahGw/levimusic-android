package com.reaaurelis.levimusic.bridge;
public final class WordTimedYrcSmoke {
    public static void main(String[] args){
        String raw=WordTimedYrc.convert("[1000,2000](1000,500,0)君(1500,500,0)の(2000,1000,0)名前\n[4000,1000](4000,1000,0)歌",5000);
        if(!raw.contains("[00:01.000] <00:01.000>君<00:01.500>の<00:02.000>名前<00:03.000>"))throw new AssertionError(raw);
        if(!WordTimedYrc.convert("[1000,2000](900,100,0)bad",5000).isEmpty())throw new AssertionError("invalid");
        if(!WordTimedYrc.convert("[1000,2000](1000,500,0)a(999,100,0)b",5000).isEmpty())throw new AssertionError("unordered");
    }
}
