package com.reaaurelis.levimusic.embedded;
/** Fixed-size, one-second RMS buckets; unobserved buckets are never guessed. */
final class OfflineEnergyProfile {
    static final int SECONDS=30;
    private final double[] power=new double[SECONDS];
    private final int[] count=new int[SECONDS];
    void sample(long micros,float v){
        if(micros<0||micros>=SECONDS*1_000_000L||!Float.isFinite(v))return;
        int i=(int)(micros/1_000_000L);float a=Math.max(-1f,Math.min(1f,v));power[i]+=a*a;count[i]++;
    }
    float energyAt(int position){
        if(position<0||position>=SECONDS*1000)return -1;
        int i=position/1000;
        return count[i]<500?-1:Math.min(1f,(float)Math.sqrt(power[i]/count[i])*2.8f);
    }
}
