package com.reaaurelis.levimusic.standalone;

import android.app.Activity;
import android.app.Dialog;
import android.content.Intent;
import android.graphics.Color;
import android.graphics.drawable.ColorDrawable;
import android.net.Uri;
import android.os.Build;
import android.os.Handler;
import android.os.Looper;
import android.util.Log;
import android.view.ViewGroup;
import android.view.Window;
import android.view.WindowManager;
import android.webkit.JavascriptInterface;
import android.webkit.WebChromeClient;
import android.webkit.ConsoleMessage;
import android.widget.Toast;
import android.webkit.RenderProcessGoneDetail;
import android.webkit.WebResourceRequest;
import android.webkit.WebSettings;
import android.webkit.WebView;
import android.webkit.WebViewClient;
import java.util.function.Consumer;
import java.io.ByteArrayOutputStream;
import java.io.InputStream;
import java.net.HttpURLConnection;
import java.net.URL;
import java.util.Locale;
import java.util.concurrent.TimeUnit;
import java.util.regex.Matcher;
import java.util.regex.Pattern;

/** Local-only WebView. No arbitrary navigation, network scripts, files or frames.
 * Native operations are registered by the mod and limited to its music commands.
 */
public final class MusicPanel {
    private static final String TAG="LeviMusicWebUI";
    private static final Handler MAIN=new Handler(Looper.getMainLooper());
    private static final Object GATE=new Object();
    private static boolean active, ready, search, classic;
    private static String lastJsError="";
    private static long generation;
    private static Dialog dialog;
    private static WebView web;
    private static WindowManager blurManager;
    private static Consumer<Boolean> blurListener;
    private static boolean blurAvailable;
    private static final long UPDATE_TTL=TimeUnit.HOURS.toMillis(6);
    private static final Pattern RELEASE_TAG=Pattern.compile("\\\"tag_name\\\"\\s*:\\s*\\\"(v?[0-9]+\\.[0-9]+\\.[0-9]+(?:[-._][A-Za-z0-9.-]{1,24})?)\\\"");
    private static boolean updateBusy;
    private static long updateCheckedAt;
    private static String updateResult="";
    private static native Activity nativeActivity();
    private static native String nativeSnapshot();
    private static native boolean nativeCommand(String action,String setting,String value);
    // 0 = failure, 1 = ready, 2 = closed, 3 = classic fallback
    private static native void nativeState(int state);

    private MusicPanel() {}
    public static boolean open(boolean inSearch) {
        synchronized(GATE) {
            if(active) return true;
            active=true; ready=false; classic=false; search=inSearch; lastJsError="";
            final long token=++generation;
            if(!MAIN.post(()->show(token,0))) {active=false;return false;}
            return true;
        }
    }
    public static void stop() {
        synchronized(GATE) {
            active=false;ready=false;final long token=++generation;
            MAIN.post(()->{synchronized(GATE){if(token==generation){dispose(false,0);try{nativeState(4);}catch(Throwable ignored){}}}});
        }
    }
    private static void show(long token,int attempt) {
        synchronized(GATE) {
            if(!active||token!=generation)return;
            try {
                Activity a=NativeBrowser.findCurrentActivity();
                if(a==null||a.isFinishing()||a.isDestroyed())a=nativeActivity();
                if(a==null||a.isFinishing()||a.isDestroyed()) {
                    Log.w(TAG,"Activity unavailable, attempt "+attempt);
                    if(attempt<8){MAIN.postDelayed(()->show(token,attempt+1),250);return;}
                    dispose(true,0);return;
                }
                Log.i(TAG,"Activity acquired: "+a.getClass().getName());
                if(dialog!=null)dispose(false,0);
                active=true;
                Dialog d=new Dialog(a);
                d.requestWindowFeature(Window.FEATURE_NO_TITLE);
                dialog=d;
                WebView w=new WebView(a);
                web=w;
                w.setBackgroundColor(Color.TRANSPARENT);
                WebSettings s=w.getSettings();
                s.setJavaScriptEnabled(true);
                s.setDomStorageEnabled(false);
                s.setAllowFileAccess(false);
                s.setAllowContentAccess(false);
                s.setMixedContentMode(WebSettings.MIXED_CONTENT_NEVER_ALLOW);
                s.setJavaScriptCanOpenWindowsAutomatically(false);
                s.setSupportMultipleWindows(false);
                s.setMediaPlaybackRequiresUserGesture(true);
                if(Build.VERSION.SDK_INT>=26)s.setSafeBrowsingEnabled(true);
                w.addJavascriptInterface(new Bridge(token),"NativePanel");
                w.setWebChromeClient(new WebChromeClient(){
                    @Override public boolean onConsoleMessage(ConsoleMessage m){
                        if(m.messageLevel()==ConsoleMessage.MessageLevel.ERROR)
                            Log.e(TAG,"HTML/JS line "+m.lineNumber()+": "+m.message());
                        return true;
                    }
                });
                w.setWebViewClient(new WebViewClient(){
                    @Override public boolean shouldOverrideUrlLoading(WebView view,WebResourceRequest request){return true;}
                    @Override public boolean shouldOverrideUrlLoading(WebView view,String url){return true;}
                    @Override public boolean onRenderProcessGone(WebView view,RenderProcessGoneDetail detail){
                        synchronized(GATE){if(token==generation)dispose(true,0);}return true;
                    }
                });
                d.setContentView(w);
                d.setOnDismissListener(ignored->{
                    synchronized(GATE){if(token==generation&&dialog==d)dispose(true,ready?(classic?3:2):0);}
                });
                d.setCancelable(true);
                d.setCanceledOnTouchOutside(false);
                Window win=d.getWindow();
                if(win!=null){
                    win.setBackgroundDrawable(new ColorDrawable(Color.TRANSPARENT));
                    win.addFlags(WindowManager.LayoutParams.FLAG_DIM_BEHIND);
                    win.setDimAmount(.25f);
                    win.setSoftInputMode(WindowManager.LayoutParams.SOFT_INPUT_ADJUST_RESIZE);
                }
                d.show();
                if(win!=null){
                    win.setLayout(ViewGroup.LayoutParams.MATCH_PARENT,ViewGroup.LayoutParams.MATCH_PARENT);
                    win.getDecorView().setSystemUiVisibility(a.getWindow().getDecorView().getSystemUiVisibility());
                    // Window compositor, not CSS backdrop-filter, blurs the game behind the dialog.
                    if(Build.VERSION.SDK_INT>=31)installBackgroundBlur(a.getWindowManager(),win,token);
                }
                Log.i(TAG,"Dialog shown, loading bundled HTML");
                w.loadDataWithBaseURL("https://levimusic.invalid/",MusicPanelHtml.VALUE,"text/html","UTF-8",null);
                MAIN.postDelayed(()->{synchronized(GATE){if(active&&token==generation&&!ready){Log.e(TAG,"HTML handshake timed out after 12s; forcing Classic fallback");dispose(true,0);}}},12000);
            } catch(Throwable t){Log.e(TAG,"Web UI unavailable; using classic UI",t);dispose(true,0);}
        }
    }
    private static void applyBackgroundBlur(Window win, boolean enabled) {
        if(Build.VERSION.SDK_INT<31)return;
        try {
            if(enabled){
                WindowManager.LayoutParams p=win.getAttributes();
                p.setBlurBehindRadius(36);win.setAttributes(p);
                win.addFlags(WindowManager.LayoutParams.FLAG_BLUR_BEHIND);
            }else{
                WindowManager.LayoutParams p=win.getAttributes();
                p.setBlurBehindRadius(0);win.setAttributes(p);
                // Clear both Android blur paths. Some HyperOS builds retain a
                // background-blur layer after FLAG_BLUR_BEHIND is removed.
                win.clearFlags(WindowManager.LayoutParams.FLAG_BLUR_BEHIND);
                win.setBackgroundBlurRadius(0);
                win.getDecorView().invalidate();
            }
            blurAvailable=enabled;
        }catch(Throwable ignored){blurAvailable=false;}
    }
    private static void installBackgroundBlur(WindowManager manager,Window win,long token){
        if(Build.VERSION.SDK_INT<31)return;
        try{
            applyBackgroundBlur(win,manager.isCrossWindowBlurEnabled());
            blurManager=manager;
            blurListener=enabled->MAIN.post(()->{synchronized(GATE){
                if(active&&generation==token&&dialog!=null&&dialog.getWindow()==win){
                    applyBackgroundBlur(win,enabled);
                }
            }});
            manager.addCrossWindowBlurEnabledListener(blurListener);
        }catch(Throwable ignored){/* transparent fallback, never fail the panel */}
    }
    private static void removeBackgroundBlur(){
        if(Build.VERSION.SDK_INT>=31&&blurManager!=null&&blurListener!=null)
            try{blurManager.removeCrossWindowBlurEnabledListener(blurListener);}catch(Throwable ignored){}
        blurManager=null;blurListener=null;blurAvailable=false;
    }
    private static void dispose(boolean notify,int reason) {
        boolean wasActive=active;
        active=false;ready=false;
        removeBackgroundBlur();
        Dialog d=dialog;WebView w=web;dialog=null;web=null;
        if(d!=null){d.setOnDismissListener(null);try{d.dismiss();}catch(Throwable ignored){}}
        if(w!=null){
            try{w.removeJavascriptInterface("NativePanel");w.stopLoading();
                if(w.getParent() instanceof ViewGroup)((ViewGroup)w.getParent()).removeView(w);
                w.destroy();}catch(Throwable ignored){}
        }
        if(notify&&wasActive){
            if(reason==0&&d!=null)try{String m=lastJsError.isEmpty()?"Aurelis Lyra Web UI failed — Classic UI active":"Modern UI error: "+lastJsError;Toast.makeText(d.getContext(),m,Toast.LENGTH_LONG).show();}catch(Throwable ignored){}
            try{nativeState(reason);}catch(Throwable ignored){}
        }
    }
    public static final class Bridge {
        private final long token;
        Bridge(long token){this.token=token;}
        private boolean current(){return active&&token==generation;}
        @JavascriptInterface public boolean backgroundBlurAvailable(){synchronized(GATE){return current()&&blurAvailable;}}
        @JavascriptInterface public void jsError(String message,int line){
            synchronized(GATE){if(!current())return;lastJsError=(message==null?"JavaScript error":message);if(lastJsError.length()>160)lastJsError=lastJsError.substring(0,160);Log.e(TAG,"JS runtime error line "+line+": "+lastJsError);}
        }
        @JavascriptInterface public void jsProbe(String state){
            synchronized(GATE){if(current())Log.i(TAG,"JS bootstrap probe: "+String.valueOf(state));}
        }
        @JavascriptInterface public boolean startInSearch(){synchronized(GATE){return current()&&search;}}
        @JavascriptInterface public void ready(){
            synchronized(GATE){if(current()&&!ready){ready=true;Log.i(TAG,"HTML mounted and ready");nativeState(1);}}
        }
        @JavascriptInterface public String snapshot(){
            synchronized(GATE){return current()?nativeSnapshot():"{}";}
        }
        @JavascriptInterface public void checkUpdate(String installed,String channel){
            if(installed==null||channel==null||installed.length()>32||channel.length()>12)return;
            final String current=installed.trim(),track=channel.trim().toLowerCase(Locale.ROOT);
            if(!current.matches("[0-9]+\\.[0-9]+\\.[0-9]+(?:[ -](?:Beta|Dev)[0-9]*)?"))return;
            final long now=System.currentTimeMillis();
            synchronized(GATE){
                if(!current()||updateBusy)return;
                if(now-updateCheckedAt<UPDATE_TTL){deliverUpdate(token,updateResult);return;}
                updateBusy=true;
            }
            Thread worker=new Thread(()->{
                String result="";
                try{result=queryUpdate(current,track);}catch(Throwable ignored){}
                synchronized(GATE){updateResult=result;updateCheckedAt=System.currentTimeMillis();updateBusy=false;}
                deliverUpdate(token,result);
            },"Lyra-UpdateCheck");
            worker.setDaemon(true);worker.start();
        }
        @JavascriptInterface public void openRelease(String tag){
            if(tag==null||!tag.matches("v?[0-9]+\\.[0-9]+\\.[0-9]+(?:[-._][A-Za-z0-9.-]{1,24})?"))return;
            MAIN.post(()->{synchronized(GATE){
                if(!current()||dialog==null)return;
                try{Intent i=new Intent(Intent.ACTION_VIEW,Uri.parse("https://github.com/TerserahGw/Aurelis-Lyra/releases/tag/"+tag));i.addFlags(Intent.FLAG_ACTIVITY_NEW_TASK);dialog.getContext().startActivity(i);}catch(Throwable ignored){}
            }});
        }
        @JavascriptInterface public boolean command(String action,String setting,String value){
            synchronized(GATE){
                return current()&&ready&&action!=null&&setting!=null&&value!=null
                    &&action.length()<=32&&setting.length()<=40&&value.length()<= (action.equals("batchManage")?1000000:2048)
                    &&nativeCommand(action,setting,value);
            }
        }
        @JavascriptInterface public void close(boolean useClassic){
            synchronized(GATE){if(!current())return;classic=useClassic;
                MAIN.postDelayed(()->{synchronized(GATE){if(current())dispose(true,useClassic?3:2);}},useClassic?0:220);}
        }
    }

    private static void deliverUpdate(long token,String result){
        if(result==null||result.isEmpty())return;
        MAIN.post(()->{synchronized(GATE){
            if(!active||generation!=token||web==null)return;
            web.evaluateJavascript("window.LeviMusicUpdate&&window.LeviMusicUpdate.offer("+result+")",null);
        }});
    }
    private static String queryUpdate(String installed,String channel)throws Exception{
        boolean beta="beta".equals(channel)||installed.toLowerCase(Locale.ROOT).contains("beta")||installed.toLowerCase(Locale.ROOT).contains("dev");
        URL url=new URL(beta?"https://api.github.com/repos/TerserahGw/Aurelis-Lyra/releases?per_page=10":"https://api.github.com/repos/TerserahGw/Aurelis-Lyra/releases/latest");
        HttpURLConnection c=(HttpURLConnection)url.openConnection();
        c.setConnectTimeout(3000);c.setReadTimeout(4000);c.setInstanceFollowRedirects(false);
        c.setRequestProperty("Accept","application/vnd.github+json");c.setRequestProperty("User-Agent","Aurelis-Lyra-Update-Check");
        try{
            if(c.getResponseCode()!=200)return "";
            int length=c.getContentLength();if(length>262144)return "";
            ByteArrayOutputStream out=new ByteArrayOutputStream(Math.max(1024,Math.min(32768,length>0?length:8192)));
            try(InputStream in=c.getInputStream()){
                byte[] buffer=new byte[4096];int read,total=0;
                while((read=in.read(buffer))!=-1){total+=read;if(total>262144)return "";out.write(buffer,0,read);}
            }
            Matcher m=RELEASE_TAG.matcher(out.toString("UTF-8"));if(!m.find())return "";
            String tag=m.group(1),latest=tag.startsWith("v")?tag.substring(1):tag;
            if(compareVersions(latest,installed)<=0)return "";
            return "{version:'"+latest+"',tag:'"+tag+"'}";
        }finally{c.disconnect();}
    }
    static int compareVersions(String left,String right){
        int[] a=versionParts(left),b=versionParts(right);
        for(int i=0;i<4;i++){int d=Integer.compare(a[i],b[i]);if(d!=0)return d;}
        return 0;
    }
    private static int[] versionParts(String value){
        String s=value==null?"":value.trim().replace('_','-').replace(' ','-');if(s.startsWith("v")||s.startsWith("V"))s=s.substring(1);
        Matcher m=Pattern.compile("^(\\d+)\\.(\\d+)\\.(\\d+)(?:-(?:Beta|beta)[.-]?(\\d*))?.*$").matcher(s);
        if(!m.matches())return new int[]{0,0,0,0};
        int patch=Integer.parseInt(m.group(3));
        int stage=m.group(4)==null?1000000:(m.group(4).isEmpty()?0:Integer.parseInt(m.group(4)));
        // Beta12: new beta format appends zero-padded iteration to patch
        // (1.9.9 Beta11 = 1.9.9011 Beta, 1.9.12 Beta1 = 1.9.12001 Beta).
        // Decode so stable 1.9.9 outranks every 1.9.9 beta.
        if(m.group(4)!=null&&patch>=1000){stage=patch%1000;patch/=1000;}
        return new int[]{Integer.parseInt(m.group(1)),Integer.parseInt(m.group(2)),patch,stage};
    }
}
