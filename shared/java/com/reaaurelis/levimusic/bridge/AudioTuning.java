package com.reaaurelis.levimusic.bridge;
import java.util.Arrays;
/** Ten peaking filters, stable coefficients, conservative gain headroom. */
final class AudioTuning {
    static final int[] HZ={31,62,125,250,500,1000,2000,4000,8000,16000};
    static final int[][] PRESETS={{0,0,0,0,0,0,0,0,0,0},{5,4,3,1,0,-1,-1,0,1,1},{-2,-1,0,2,4,4,3,1,0,-1},{3,2,0,-2,-1,1,3,4,3,2},{4,3,1,0,-1,0,1,2,3,3}};
    static String sanitize(String raw){String[] values=raw==null?new String[0]:raw.split(",");int[] gains=new int[10];for(int i=0;i<10&&i<values.length;i++)try{gains[i]=Math.max(-12,Math.min(12,Integer.parseInt(values[i].trim())));}catch(Exception ignored){}return join(gains);}
    static String join(int[] values){StringBuilder s=new StringBuilder();for(int i=0;i<values.length;i++){if(i>0)s.append(',');s.append(values[i]);}return s.toString();}
    static String preset(int n){return join(PRESETS[Math.max(0,Math.min(PRESETS.length-1,n))]);}
    static int quality(int bitrate,int mode,boolean aac){int b=Math.max(0,bitrate);if(mode==0)return (aac?200:0)-Math.abs(b-128);if(mode==1)return (aac?25:0)-Math.abs(b-64)*3;if(mode==2)return (aac?25:0)-Math.abs(b-128)*3;return b*2+(aac?10:0);}
    private String configured="";private int rate,channels;private boolean active;private float headroom=1f;
    private final double[][] coeff=new double[10][5];private final boolean[] used=new boolean[10];private double[][] z1,z2;
    void reset(int r,int c){rate=r;channels=c;z1=new double[10][c];z2=new double[10][c];configured="";}
    void configure(String raw){if(z1==null||raw.equals(configured))return;configured=raw;String[] parts=sanitize(raw).split(",");active=false;int max=0;
        for(int i=0;i<10;i++){int db=Integer.parseInt(parts[i]);max=Math.max(max,db);used[i]=db!=0&&HZ[i]<rate*.45;if(!used[i])continue;active=true;
            double A=Math.pow(10,db/40.0),w=2*Math.PI*HZ[i]/rate,alpha=Math.sin(w)/(2*1.4),cos=Math.cos(w),a0=1+alpha/A;
            coeff[i][0]=(1+alpha*A)/a0;coeff[i][1]=-2*cos/a0;coeff[i][2]=(1-alpha*A)/a0;coeff[i][3]=-2*cos/a0;coeff[i][4]=(1-alpha/A)/a0;
        }headroom=(float)Math.pow(10,-max/20.0);for(double[] a:z1)Arrays.fill(a,0);for(double[] a:z2)Arrays.fill(a,0);}
    boolean active(){return active;}
    float sample(float input,int channel){if(!active)return input;double v=input*headroom;for(int i=0;i<10;i++)if(used[i]){double[] c=coeff[i];double out=c[0]*v+z1[i][channel];z1[i][channel]=c[1]*v-c[3]*out+z2[i][channel];z2[i][channel]=c[2]*v-c[4]*out;v=out;}return Double.isFinite(v)?(float)v:0f;}
}
