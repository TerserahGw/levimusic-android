package com.reaaurelis.levimusic.bridge;
import android.content.Context;
import android.content.SharedPreferences;
import java.util.*;
/** Only count monotonic elapsed time while playing, not seek distance. Day buckets use UTC. */
final class ListeningStats {
    private static final long DAY=86400000L;
    private static long last, pending, lastFlush;
    private static boolean previousPlaying;
    private static volatile String summary="";
    static synchronized void tick(Context ctx,boolean playing){
        long now=android.os.SystemClock.elapsedRealtime();
        if(previousPlaying&&playing&&last>0)pending+=Math.min(1000,Math.max(0,now-last));
        last=now;previousPlaying=playing;
        if(summary.isEmpty()||now-lastFlush>=30000||!playing&&pending>=1000)flush(ctx);
    }
    static synchronized void flush(Context ctx){
        SharedPreferences p=ctx.getSharedPreferences("listening_stats_v1",Context.MODE_PRIVATE);
        long day=System.currentTimeMillis()/DAY;String key="day_"+day;
        if(pending>0){SharedPreferences.Editor edit=p.edit().putLong(key,p.getLong(key,0)+pending).putLong("total",p.getLong("total",0)+pending);
            for(String k:p.getAll().keySet())if(k.startsWith("day_"))try{if(Long.parseLong(k.substring(4))<day-30)edit.remove(k);}catch(Exception ignored){}
            edit.apply();pending=0;}
        long week=0,month=0;for(int i=0;i<30;i++){long n=p.getLong("day_"+(day-i),0);month+=n;if(i<7)week+=n;}
        summary="Today: "+format(p.getLong(key,0))+"\nLast 7 days: "+format(week)+"\nLast 30 days: "+format(month)+"\nAll time: "+format(p.getLong("total",0));lastFlush=android.os.SystemClock.elapsedRealtime();
    }
    static synchronized String summary(Context ctx){if(summary.isEmpty()||android.os.SystemClock.elapsedRealtime()-lastFlush>=30000)flush(ctx);return summary;}
    private static String format(long ms){long minutes=ms/60000;return minutes/60+"h "+minutes%60+"m";}
}
