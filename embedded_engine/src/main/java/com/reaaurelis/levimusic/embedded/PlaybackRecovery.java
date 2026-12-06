package com.reaaurelis.levimusic.embedded;
/** One fresh built-in resolution and one consented external attempt per playback generation. */
final class PlaybackRecovery {
    private int attempts;
    private boolean externalTried;
    void reset(){attempts=0;externalTried=false;}
    void usedExternal(){externalTried=true;}
    int next(boolean online,boolean externalAllowed){
        if(!online)return 0;
        if(attempts==0){attempts++;return 1;}
        if(attempts==1&&externalAllowed&&!externalTried){attempts++;externalTried=true;return 2;}
        return 0;
    }
    static int resume(int position,int duration){
        return Math.max(0,duration>0?Math.min(position,Math.max(0,duration-250)):position);
    }
}
