package com.reaaurelis.levimusic.embedded;
public final class OfflineEnergyProfileSmoke {
 public static void main(String[] args){
  OfflineEnergyProfile p=new OfflineEnergyProfile();
  if(p.energyAt(0)!=-1||p.energyAt(-1)!=-1||p.energyAt(30000)!=-1)throw new AssertionError("invalid bounds");
  for(int i=0;i<1000;i++){p.sample(1000000L+i*1000,.25f);p.sample(2000000L+i*1000,.6f);}
  if(Math.abs(p.energyAt(1000)-.7f)>.001f||p.energyAt(2000)!=1f||p.energyAt(3000)!=-1)throw new AssertionError("energy buckets");
  p.sample(0,Float.NaN);if(p.energyAt(0)!=-1f)throw new AssertionError("invalid PCM");
  OfflineEnergyProfile later=new OfflineEnergyProfile(120000);
  for(int i=0;i<1000;i++){later.sample(121000000L+i*1000,.25f);later.sample(1000000L+i*1000,.9f);}
  if(later.energyAt(1000)!=-1||later.energyAt(150000)!=-1||Math.abs(later.energyAt(121000)-.7f)>.001f)throw new AssertionError("rolling window");
  if(OfflineEnergyProfile.windowStart(121000)!=120000||OfflineEnergyProfile.windowStart(-1)!=0||later.endMicros()!=150000000L)throw new AssertionError("window bounds");
 }
}
