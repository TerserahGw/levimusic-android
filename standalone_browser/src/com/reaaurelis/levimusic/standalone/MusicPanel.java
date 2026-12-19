package com.reaaurelis.levimusic.standalone;

import android.app.Activity;
import android.app.Dialog;
import android.graphics.Color;
import android.graphics.drawable.ColorDrawable;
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

/** Local-only WebView. No arbitrary navigation, network scripts, files or frames.
 * Native operations are registered by the mod and limited to its music commands.
 */
public final class MusicPanel {
    private static final String TAG="LeviMusicWebUI";
    private static final Handler MAIN=new Handler(Looper.getMainLooper());
    private static final Object GATE=new Object();
    private static boolean active, ready, search, classic;
    private static long generation;
    private static Dialog dialog;
    private static WebView web;
    private static WindowManager blurManager;
    private static Consumer<Boolean> blurListener;
    private static boolean blurAvailable;
    private static native Activity nativeActivity();
    private static native String nativeSnapshot();
    private static native boolean nativeCommand(String action,String setting,String value);
    // 0 = failure, 1 = ready, 2 = closed, 3 = classic fallback
    private static native void nativeState(int state);

    private MusicPanel() {}
    public static boolean open(boolean inSearch) {
        synchronized(GATE) {
            if(active) return true;
            active=true; ready=false; classic=false; search=inSearch;
            final long token=++generation;
            if(!MAIN.post(()->show(token,0))) {active=false;return false;}
            return true;
        }
    }
    public static void stop() {
        synchronized(GATE) {
            active=false;ready=false;studioWindow=false;final long token=++generation;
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
                MAIN.postDelayed(()->{synchronized(GATE){if(active&&token==generation&&!ready){Log.e(TAG,"HTML handshake timed out");dispose(true,0);}}},8000);
            } catch(Throwable t){Log.e(TAG,"Web UI unavailable; using classic UI",t);dispose(true,0);}
        }
    }
    private static boolean studioWindow=false;
    private static void applyBackgroundBlur(Window win, boolean enabled) {
        if(Build.VERSION.SDK_INT<31)return;
        try {
            if(enabled&&!studioWindow){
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
            blurAvailable=enabled&&!studioWindow;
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
        active=false;ready=false;studioWindow=false;
        removeBackgroundBlur();
        Dialog d=dialog;WebView w=web;dialog=null;web=null;
        if(d!=null){d.setOnDismissListener(null);try{d.dismiss();}catch(Throwable ignored){}}
        if(w!=null){
            try{w.removeJavascriptInterface("NativePanel");w.stopLoading();
                if(w.getParent() instanceof ViewGroup)((ViewGroup)w.getParent()).removeView(w);
                w.destroy();}catch(Throwable ignored){}
        }
        if(notify&&wasActive){
            if(reason==0&&d!=null)try{Toast.makeText(d.getContext(),"Aurelis Lyra Web UI failed — Classic UI active",Toast.LENGTH_SHORT).show();}catch(Throwable ignored){}
            try{nativeState(reason);}catch(Throwable ignored){}
        }
    }
    public static final class Bridge {
        private final long token;
        Bridge(long token){this.token=token;}
        private boolean current(){return active&&token==generation;}
        @JavascriptInterface public boolean backgroundBlurAvailable(){synchronized(GATE){return current()&&blurAvailable;}}
        @JavascriptInterface public void studioWindow(boolean enabled){
            MAIN.post(()->{synchronized(GATE){
                if(!current()||dialog==null)return;
                studioWindow=enabled;
                Window win=dialog.getWindow();if(win==null)return;
                win.setDimAmount(enabled?0f:.25f);
                if(enabled){
                    win.clearFlags(WindowManager.LayoutParams.FLAG_DIM_BEHIND);
                    if(Build.VERSION.SDK_INT>=31)win.setBackgroundBlurRadius(0);
                }else win.addFlags(WindowManager.LayoutParams.FLAG_DIM_BEHIND);
                if(Build.VERSION.SDK_INT>=31&&blurManager!=null){
                    applyBackgroundBlur(win,blurManager.isCrossWindowBlurEnabled());
                }
            }});
        }
        @JavascriptInterface public boolean startInSearch(){synchronized(GATE){return current()&&search;}}
        @JavascriptInterface public void ready(){
            synchronized(GATE){if(current()&&!ready){ready=true;Log.i(TAG,"HTML mounted and ready");nativeState(1);}}
        }
        @JavascriptInterface public String snapshot(){
            synchronized(GATE){return current()?nativeSnapshot():"{}";}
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
}
