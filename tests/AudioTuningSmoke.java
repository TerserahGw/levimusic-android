package com.reaaurelis.levimusic.bridge;
public final class AudioTuningSmoke {
    public static void main(String[] args){
        if(!AudioTuning.sanitize("99,-99,bad").equals("12,-12,0,0,0,0,0,0,0,0"))throw new AssertionError("gain clamp");
        if(AudioTuning.quality(64,1,true)<=AudioTuning.quality(160,1,true))throw new AssertionError("low mode");
        if(AudioTuning.quality(160,3,true)<=AudioTuning.quality(64,3,true))throw new AssertionError("high mode");
        for(int rate:new int[]{22050,44100,48000,96000}){
            AudioTuning eq=new AudioTuning();eq.reset(rate,2);eq.configure(AudioTuning.preset(0));if(eq.active()||eq.sample(.25f,0)!=.25f)throw new AssertionError("flat passthrough");
            eq.configure("12,12,12,12,12,12,12,12,12,12");
            for(int i=0;i<rate;i++){float v=eq.sample((float)Math.sin(i*.13)*.5f,i%2);if(!Float.isFinite(v)||Math.abs(v)>16)throw new AssertionError("unstable filter");}
            eq.configure(AudioTuning.preset(0));if(eq.sample(.25f,1)!=.25f)throw new AssertionError("reset");
        }
        System.out.println("Audio tuning smoke passed");
    }
}
