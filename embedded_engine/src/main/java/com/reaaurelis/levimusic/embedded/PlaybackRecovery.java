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
    /** Monotonic watchdog for a continuous buffering interval while playback is requested. */
    static final class StallWatch {
        private long since=-1;
        private int position;
        void reset(){since=-1;position=0;}
        boolean stalled(long now,boolean buffering,boolean wanted,int pos){
            if(!buffering||!wanted){reset();return false;}
            if(since<0||now<since||Math.abs((long)pos-position)>=250){
                since=now;position=pos;return false;
            }
            return now-since>=15000;
        }
    }
    // Bounds resolver queue + network time independently of decoder preparation.
    static long resolveDeadline(long now){return now+35000;}
    static boolean resolveExpired(long deadline,long now){return deadline>0&&now>=deadline;}
    static boolean resolveAcceptable(long deadline,long now){return deadline>0&&now<deadline;}
    static boolean prefetchFresh(long cachedAt,long now){return cachedAt>0&&now>=cachedAt&&now-cachedAt<45000;}
    static boolean hasCandidates(String result){
        if(result==null||result.isEmpty())return false;
        try{org.json.JSONArray urls=new org.json.JSONObject(result).optJSONArray("urls");if(urls!=null)for(int i=0;i<urls.length();i++)if(StreamCandidatePolicy.fresh(urls.optString(i),System.currentTimeMillis()))return true;return false;}catch(Exception e){return false;}
    }
    static int resume(int position,int duration){
        return Math.max(0,duration>0?Math.min(position,Math.max(0,duration-250)):position);
    }
}
