package com.reaaurelis.levimusic.embedded;
/** Bounded recovery routes for one playback generation (Beta15):
 * 1 = re-resolve at the user's quality, 2 = re-resolve at temporarily
 * dropped quality, 3 = one consented external (extension) attempt,
 * 0 = terminal. A slow/failing network skips route 1 and drops quality
 * immediately. At most three recoveries, then a clear error instead of
 * endless loading. */
final class PlaybackRecovery {
    private int stage;
    private boolean externalTried;
    void reset(){stage=0;externalTried=false;}
    void usedExternal(){externalTried=true;}
    int next(boolean online,boolean externalAllowed){return next(online,externalAllowed,false);}
    int next(boolean online,boolean externalAllowed,boolean slow){
        if(!online)return 0;
        if(stage==0){stage=slow?2:1;return stage;}
        if(stage==1){stage=2;return 2;}
        if(stage==2&&externalAllowed&&!externalTried){stage=3;externalTried=true;return 3;}
        return 0;
    }
    int stage(){return stage;}
    /** Monotonic watchdog for a continuous buffering interval while playback is requested. */
    static final class StallWatch {
        private long since=-1;
        private int position;
        void reset(){since=-1;position=0;}
        boolean stalled(long now,boolean buffering,boolean wanted,int pos){
            return stalled(now,buffering,wanted,pos,StreamReliability.STALL_MS);
        }
        boolean stalled(long now,boolean buffering,boolean wanted,int pos,long thresholdMs){
            if(!buffering||!wanted){reset();return false;}
            if(since<0||now<since||Math.abs((long)pos-position)>=250){
                since=now;position=pos;return false;
            }
            return now-since>=Math.max(1L,thresholdMs);
        }
    }
    // Bounds resolver queue + network time independently of decoder preparation.
    // Beta16: 35s, so a cold embedded resolve is not cancelled early
    // (native StreamPolicy timeouts stay above this plus prepare).
    static long resolveDeadline(long now){return now+35000;}
    static boolean resolveExpired(long deadline,long now){return deadline>0&&now>=deadline;}
    static boolean resolveAcceptable(long deadline,long now){return deadline>0&&now<deadline;}
    // Bounds trying every candidate URL for one resolve result.
    static long prepareDeadline(long now){return now+20000;}
    static boolean hasCandidates(String result){
        if(result==null||result.isEmpty())return false;
        try{org.json.JSONArray urls=new org.json.JSONObject(result).optJSONArray("urls");if(urls!=null)for(int i=0;i<urls.length();i++)if(StreamCandidatePolicy.fresh(urls.optString(i),System.currentTimeMillis()))return true;return false;}catch(Exception e){return false;}
    }
    static int resume(int position,int duration){
        return Math.max(0,duration>0?Math.min(position,Math.max(0,duration-250)):position);
    }
}
