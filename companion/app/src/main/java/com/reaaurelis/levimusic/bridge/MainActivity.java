package com.reaaurelis.levimusic.bridge;

import android.Manifest;
import android.app.Activity;
import android.app.AlertDialog;
import android.content.ClipboardManager;
import android.content.ClipData;
import android.content.Intent;
import android.content.pm.PackageManager;
import android.graphics.Color;
import android.graphics.Bitmap;
import android.graphics.BitmapFactory;
import android.widget.ImageView;
import java.io.InputStream;
import java.net.URL;
import java.util.LinkedHashMap;
import android.graphics.Typeface;
import android.graphics.drawable.GradientDrawable;
import android.os.Build;
import android.os.Bundle;
import android.os.Handler;
import android.os.Looper;
import android.provider.Settings;
import android.text.InputType;
import android.view.Gravity;
import android.view.View;
import android.view.ViewGroup;
import android.view.inputmethod.EditorInfo;
import android.widget.EditText;
import android.widget.FrameLayout;
import android.widget.ImageButton;
import android.widget.LinearLayout;
import android.widget.ScrollView;
import android.widget.SeekBar;
import android.widget.TextView;
import org.json.JSONObject;
import org.json.JSONArray;

import java.util.List;
import java.util.concurrent.ExecutorService;
import java.util.concurrent.Executors;
import java.util.Locale;

public final class MainActivity extends Activity {
    private static final int BG=0xFF10191E, SURFACE=0xFF1B292E, SURFACE_ALT=0xFF2B3C42;
    private static final int PRIMARY=0xFFF7FAFC, SECONDARY=0xFFB1C1C7;
    private static final int SOFT=0xFF80969E, ACCENT=0xFF91E9DB;
    private final Handler handler=new Handler(Looper.getMainLooper());
    private final ExecutorService io=Executors.newSingleThreadExecutor();
    private final ExecutorService artIo=Executors.newFixedThreadPool(3);
    private TextView currentTitle,currentArtist,timeLabel,trackCount,empty,headerStatus;
    private LinearLayout list;
    private TextView libraryTitle;
    private boolean showingPlaylists=false;
    private String localBrowseFolder="";
    private LinearLayout mainArea, fullPlayer, miniPlayer, navigation, queueList;
    private ScrollView queueScroll,catalogScroll;
    private Runnable appendCatalog,appendQueue,moreCatalog;
    private int catalogGeneration,queueGeneration;
    private boolean catalogLoadingMore;
    private String catalogQuery="";
    private void resetCatalog(){catalogGeneration++;appendCatalog=null;moreCatalog=null;list.removeAllViews();}
    private void batchCatalog(int total,java.util.function.IntConsumer row){
        final int ticket=catalogGeneration;final int[] next={0};
        appendCatalog=()->{if(ticket!=catalogGeneration)return;int end=Math.min(total,next[0]+32);while(next[0]<end)row.accept(next[0]++);if(next[0]>=total)appendCatalog=null;};
        appendCatalog.run();
    }
    private void batchQueue(int total,java.util.function.IntConsumer row){
        final int ticket=++queueGeneration;final int[] next={0};
        appendQueue=()->{if(ticket!=queueGeneration)return;int end=Math.min(total,next[0]+32);while(next[0]<end)row.accept(next[0]++);if(next[0]>=total)appendQueue=null;};
        appendQueue.run();
    }
    private void fetchMoreCatalog(){
        if(catalogLoadingMore||!MusicCatalog.hasMore(catalogQuery))return;
        final String query=catalogQuery;final int ticket=catalogGeneration;catalogLoadingMore=true;
        io.execute(()->{try{List<MusicCatalog.Song> result=MusicCatalog.search("@more:"+query);handler.post(()->{
            catalogLoadingMore=false;if(ticket!=catalogGeneration||showingPlaylists||!query.equals(catalogQuery))return;if(result.size()<=lastSearch.size()){moreCatalog=null;return;}
            int y=catalogScroll.getScrollY(),shown=list.getChildCount();render(result);
            while(appendCatalog!=null&&list.getChildCount()<shown+32)appendCatalog.run();
            catalogScroll.post(()->catalogScroll.scrollTo(0,y));
        });}catch(Exception error){handler.post(()->{catalogLoadingMore=false;moreCatalog=null;headerStatus.setText("More results unavailable");});}});
    }
    private LyricKaraokePanel lyricPanel;
    private TextView miniTitle, miniArtist, queueTab, lyricsTab, playerEyebrow, heroNow;
    private ImageView largeCover,miniCover;
    private View searchBar,homeHero;
    private int detailTab=0;
    private String loadedLyricId="",requestedLyricId="",loadedQueueId="";
    private ImageButton miniPlay;
    private int activeTab=0;
    private java.util.List<MusicCatalog.Song> lastSearch=java.util.List.of();
    private EditText searchInput;
    private ImageButton playButton;
    private ImageView currentCover;
    private String currentCoverUrl="";
    private final LinkedHashMap<String,Bitmap> coverCache=new LinkedHashMap<String,Bitmap>(18,.75f,true){
        @Override protected boolean removeEldestEntry(java.util.Map.Entry<String,Bitmap> item){return size()>18;}
    };
    private SeekBar timeline;
    private boolean dragging=false,searching=false;
    private int currentDuration=0;
    private final Runnable lyricTicker=new Runnable(){
        @Override public void run(){
            if(fullPlayer!=null&&fullPlayer.getVisibility()==View.VISIBLE&&detailTab==1&&lyricPanel!=null){
                lyricPanel.update(PlayerService.getAccuratePosition());
            }
            handler.postDelayed(this,33);
        }
    };

    @Override public void onCreate(Bundle state) {
        super.onCreate(state);
        app.myspoti.extensions.LeviSources.init(new java.io.File(getFilesDir(),"orpheon-extensions"));
        getWindow().setStatusBarColor(BG);
        getWindow().setNavigationBarColor(BG);
        if(Build.VERSION.SDK_INT>=33 && checkSelfPermission(Manifest.permission.POST_NOTIFICATIONS)
                !=PackageManager.PERMISSION_GRANTED)requestPermissions(new String[]{Manifest.permission.POST_NOTIFICATIONS},27);
        buildUI();
        BridgeApi.ensureStarted(getApplicationContext());
        Intent ready=new Intent(this,PlayerService.class).setAction(PlayerService.ACTION_READY);
        try { startForegroundService(ready); } catch(Exception ex){ android.util.Log.w("LeviMusic","Could not warm up media service",ex); }
        handler.post(poll);
        handler.post(lyricTicker);
        if(!getPreferences(MODE_PRIVATE).getBoolean("pair_tutorial_v170",false))
            handler.postDelayed(this::showPairingTutorial,450);
    }
    private int dp(float n){return (int)(getResources().getDisplayMetrics().density*n+.5f);}
    private GradientDrawable bg(int fill,float radius){
        GradientDrawable d=new GradientDrawable();
        d.setColor(fill);d.setCornerRadius(dp(radius));return d;
    }
    private GradientDrawable glow(int top,int bottom,float radius){
        GradientDrawable d=new GradientDrawable(GradientDrawable.Orientation.TL_BR,
            new int[]{top,bottom});d.setCornerRadius(dp(radius));return d;
    }
    private TextView text(String str,int sp,int color,boolean bold){
        TextView t=new TextView(this);
        t.setText(str);t.setTextSize(sp);t.setTextColor(color);
        t.setFontFeatureSettings("kern");
        if(bold)t.setTypeface(Typeface.create("sans-serif-medium",Typeface.NORMAL));
        else t.setTypeface(Typeface.create("sans-serif",Typeface.NORMAL));
        return t;
    }
    private LinearLayout column(){
        LinearLayout c=new LinearLayout(this);
        c.setOrientation(LinearLayout.VERTICAL);return c;
    }
    private void add(LinearLayout parent,View v,int w,int h){
        parent.addView(v,new LinearLayout.LayoutParams(w<0?w:dp(w),h<0?h:dp(h)));
    }
    private void buildUI(){
        LinearLayout root=column();
        root.setBackgroundColor(BG);
        root.setPadding(dp(14),dp(8),dp(14),dp(9));

        LinearLayout header=new LinearLayout(this);
        header.setGravity(Gravity.CENTER_VERTICAL);
        LinearLayout titles=column();
        add(titles,text("LeviMusic - Aurelis Symphony",21,PRIMARY,true),-1,-2);
        TextView sub=text("UNIFIED BRIDGE & MUSIC ENGINE",9,ACCENT,true);
        sub.setLetterSpacing(.11f);
        sub.setPadding(0,dp(2),0,0);add(titles,sub,-1,-2);
        header.addView(titles,new LinearLayout.LayoutParams(0,-2,1));
        ImageButton settings=icon(R.drawable.ic_settings,42);
        settings.setBackground(bg(SURFACE,13));
        settings.setOnClickListener(v->showBridgeSettings());
        add(header,settings,42,42);
        add(root,header,-1,52);

        LinearLayout searchBox=new LinearLayout(this);
        searchBar=searchBox;
        searchBox.setGravity(Gravity.CENTER_VERTICAL);
        searchBox.setBackground(bg(SURFACE,19));
        searchBox.setPadding(dp(10),dp(5),dp(8),dp(5));
        searchInput=new EditText(this);
        searchInput.setSingleLine(true);
        searchInput.setTextSize(15);
        searchInput.setHintTextColor(SOFT);
        searchInput.setTextColor(PRIMARY);
        searchInput.setHint("Songs, artists, or moods…");
        searchInput.setPadding(dp(12),0,dp(10),0);
        searchInput.setBackgroundColor(Color.TRANSPARENT);
        searchInput.setImeOptions(EditorInfo.IME_ACTION_SEARCH);
        searchInput.setInputType(InputType.TYPE_CLASS_TEXT);
        searchBox.addView(searchInput,new LinearLayout.LayoutParams(0,dp(42),1));
        ImageButton go=icon(R.drawable.ic_search,40);
        go.setOnClickListener(v->search());
        add(searchBox,go,40,40);
        searchInput.setOnEditorActionListener((v,action,event)->{
            if(action==EditorInfo.IME_ACTION_SEARCH){search();return true;}return false;
        });
        LinearLayout.LayoutParams searchParams=new LinearLayout.LayoutParams(-1,dp(50));
        searchParams.topMargin=dp(8);
        root.addView(searchBox,searchParams);
        mainArea=column();
        root.addView(mainArea,new LinearLayout.LayoutParams(-1,0,1));

        LinearLayout hero=column();homeHero=hero;
        hero.setBackground(glow(0xFF315E5D,0xFF21353F,22));
        hero.setPadding(dp(16),dp(11),dp(15),dp(11));
        TextView eyebrow=text("✦  SOUNDTRACK FOR YOUR WORLD",10,ACCENT,true);
        eyebrow.setLetterSpacing(.11f);add(hero,eyebrow,-1,-2);
        heroNow=text("A new world, a new soundtrack.",17,PRIMARY,true);
        heroNow.setSingleLine(true);heroNow.setEllipsize(android.text.TextUtils.TruncateAt.END);
        heroNow.setPadding(0,dp(8),0,dp(2));add(hero,heroNow,-1,-2);
        TextView hint=text("Search for music or continue from the mini player",12,SECONDARY,false);
        add(hero,hint,-1,-2);
        hero.setOnClickListener(v->expandPlayer(true));
        LinearLayout.LayoutParams heroParams=new LinearLayout.LayoutParams(-1,-2);
        heroParams.topMargin=dp(8);mainArea.addView(hero,heroParams);

        LinearLayout listTitle=new LinearLayout(this);
        listTitle.setGravity(Gravity.CENTER_VERTICAL);
        libraryTitle=text("Discover music",18,PRIMARY,true);
        listTitle.addView(libraryTitle,new LinearLayout.LayoutParams(0,-2,1));
        TextView playlistTab=text("Playlists",13,PRIMARY,true);
        playlistTab.setPadding(dp(9),dp(10),dp(9),dp(10));
        playlistTab.setOnClickListener(v->showPlaylists());
        add(listTitle,playlistTab,-2,-2);
        TextView createTab=text("+ New",13,SECONDARY,true);
        createTab.setPadding(dp(8),dp(10),dp(8),dp(10));
        createTab.setOnClickListener(v->createPlaylist());
        add(listTitle,createTab,-2,-2);
        TextView lrcTab=text("LRC",12,SECONDARY,true);
        lrcTab.setPadding(dp(7),dp(10),dp(7),dp(10));
        lrcTab.setOnClickListener(v->importLyrics());
        add(listTitle,lrcTab,-2,-2);
        trackCount=text("",12,SECONDARY,false);
        add(listTitle,trackCount,-2,-2);
        LinearLayout.LayoutParams listTitleParams=new LinearLayout.LayoutParams(-1,dp(47));
        listTitleParams.topMargin=dp(5);
        mainArea.addView(listTitle,listTitleParams);

        ScrollView scroller=catalogScroll=new ScrollView(this);
        scroller.setOnScrollChangeListener((v,x,y,oldX,oldY)->{if(y>oldY&&list!=null&&list.getHeight()-y-scroller.getHeight()<dp(240)){if(appendCatalog!=null)appendCatalog.run();else if(moreCatalog!=null)moreCatalog.run();}});
        scroller.setFillViewport(true);
        scroller.setVerticalScrollBarEnabled(false);
        list=column();
        list.setPadding(0,0,0,dp(22));
        scroller.addView(list);
        mainArea.addView(scroller,new LinearLayout.LayoutParams(-1,0,1));
        empty=text("Find a soundtrack for your Minecraft world.\nSearch above, then open the mini player for lyrics and Up Next.",
                14,SECONDARY,false);
        empty.setGravity(Gravity.CENTER);
        empty.setLineSpacing(dp(5),1.0f);
        empty.setPadding(dp(18),dp(45),dp(18),dp(22));
        add(list,empty,-1,-2);

        LinearLayout player=column();
        player.setBackground(glow(0xFF20393E,SURFACE,25));
        player.setPadding(dp(18),dp(15),dp(18),dp(12));
        LinearLayout.LayoutParams playerParams=new LinearLayout.LayoutParams(-1,0,1);
        playerParams.topMargin=dp(8);
        fullPlayer=player;
        root.addView(player,playerParams);

        LinearLayout row=new LinearLayout(this);
        row.setGravity(Gravity.CENTER_VERTICAL);
        currentCover=new ImageView(this);
        currentCover.setImageResource(R.drawable.ic_launcher);
        currentCover.setScaleType(ImageView.ScaleType.CENTER_CROP);
        currentCover.setBackground(bg(SURFACE_ALT,14));
        currentCover.setClipToOutline(true);
        add(row,currentCover,44,44);
        LinearLayout now=column();
        now.setPadding(dp(14),0,0,0);
        currentTitle=text("Nothing playing",16,PRIMARY,true);
        currentTitle.setSingleLine(true);currentTitle.setEllipsize(android.text.TextUtils.TruncateAt.END);
        add(now,currentTitle,-1,-2);
        currentArtist=text("Choose a song to begin",12,SECONDARY,false);
        currentArtist.setPadding(0,dp(3),0,0);
        currentArtist.setSingleLine(true);currentArtist.setEllipsize(android.text.TextUtils.TruncateAt.END);
        add(now,currentArtist,-1,-2);
        row.addView(now,new LinearLayout.LayoutParams(0,-2,1));
        add(player,row,-1,49);

        playerEyebrow=text("NOW PLAYING  ·  BRIDGE",11,ACCENT,true);
        playerEyebrow.setLetterSpacing(.1f);
        playerEyebrow.setPadding(0,dp(14),0,dp(12));
        add(player,playerEyebrow,-1,-2);
        largeCover=new ImageView(this);
        largeCover.setImageResource(R.drawable.ic_launcher);
        largeCover.setScaleType(ImageView.ScaleType.CENTER_CROP);
        largeCover.setBackground(bg(SURFACE_ALT,20));
        largeCover.setClipToOutline(true);
        LinearLayout.LayoutParams artSize=new LinearLayout.LayoutParams(dp(164),dp(164));
        artSize.gravity=Gravity.CENTER_HORIZONTAL;artSize.bottomMargin=dp(14);
        player.addView(largeCover,artSize);

        timeline=new SeekBar(this);
        timeline.setMax(1000);
        timeline.setProgressTintList(android.content.res.ColorStateList.valueOf(ACCENT));
        timeline.setProgressBackgroundTintList(android.content.res.ColorStateList.valueOf(0xFF3D4048));
        timeline.setThumbTintList(android.content.res.ColorStateList.valueOf(PRIMARY));
        timeline.setPadding(dp(1),dp(5),dp(1),dp(0));
        timeline.setOnSeekBarChangeListener(new SeekBar.OnSeekBarChangeListener(){
            @Override public void onStartTrackingTouch(SeekBar bar){dragging=true;}
            @Override public void onStopTrackingTouch(SeekBar bar){
                dragging=false;
                if(currentDuration>0)PlayerService.command("seek",
                    (long)currentDuration*bar.getProgress()/1000L);
            }
            @Override public void onProgressChanged(SeekBar bar,int progress,boolean fromUser){}
        });
        add(player,timeline,-1,27);
        timeLabel=text("0:00  /  0:00",11,SECONDARY,false);
        timeLabel.setGravity(Gravity.END);
        add(player,timeLabel,-1,20);

        LinearLayout controls=new LinearLayout(this);
        controls.setGravity(Gravity.CENTER);
        ImageButton previous=icon(R.drawable.ic_skip_back,48);
        previous.setOnClickListener(v->PlayerService.command("previous",0));
        add(controls,previous,49,47);
        playButton=icon(R.drawable.ic_play,50);
        playButton.setBackground(bg(0xFF397B75,16));
        LinearLayout.LayoutParams mainPlay=new LinearLayout.LayoutParams(dp(70),dp(53));
        mainPlay.leftMargin=dp(15);mainPlay.rightMargin=dp(15);
        controls.addView(playButton,mainPlay);
        playButton.setOnClickListener(v->{
            JSONObject status=PlayerService.getStatus();
            PlayerService.command(status!=null&&status.optBoolean("playing")?"pause":"play",0);
        });
        ImageButton next=icon(R.drawable.ic_skip_forward,48);
        next.setOnClickListener(v->PlayerService.command("next",0));
        add(controls,next,49,47);
        add(player,controls,-1,58);

        headerStatus=text("Open Minecraft: Bridge pairs automatically; otherwise Aurelis fallback stays active",10,SOFT,false);
        headerStatus.setGravity(Gravity.CENTER);
        headerStatus.setPadding(0,dp(9),0,0);
        add(root,headerStatus,-1,25);
        miniPlayer=new LinearLayout(this);
        miniPlayer.setGravity(Gravity.CENTER_VERTICAL);
        miniPlayer.setBackground(glow(0xFF314A50,0xFF24363D,20));
        miniPlayer.setPadding(dp(14),0,dp(8),0);
        miniCover=new ImageView(this);
        miniCover.setImageResource(R.drawable.ic_launcher);
        miniCover.setScaleType(ImageView.ScaleType.CENTER_CROP);
        miniCover.setBackground(bg(SURFACE,11));miniCover.setClipToOutline(true);
        add(miniPlayer,miniCover,43,43);
        LinearLayout labels=column();
        labels.setPadding(dp(12),0,0,0);
        miniTitle=text("Nothing playing",14,PRIMARY,true);
        miniTitle.setSingleLine(true);
        miniTitle.setEllipsize(android.text.TextUtils.TruncateAt.END);
        miniArtist=text("Open player",11,SECONDARY,false);
        add(labels,miniTitle,-1,-2);add(labels,miniArtist,-1,-2);
        miniPlayer.addView(labels,new LinearLayout.LayoutParams(0,-2,1));
        miniPlay=icon(R.drawable.ic_play,46);
        miniPlay.setOnClickListener(v->{
            JSONObject status=PlayerService.getStatus();
            PlayerService.command(status!=null&&status.optBoolean("playing")?"pause":"play",0);
        });
        add(miniPlayer,miniPlay,48,48);
        miniPlayer.setOnClickListener(v->expandPlayer(true));
        root.addView(miniPlayer,new LinearLayout.LayoutParams(-1,dp(62)));
        navigation=new LinearLayout(this);
        for(int i=0;i<3;i++){
            final int tab=i;
            TextView button=text(i==0?"⌂  Home":i==1?"♫  Playlist":"⚙  Settings",13,i==0?ACCENT:SOFT,true);
            button.setGravity(Gravity.CENTER);
            button.setOnClickListener(v->selectTab(tab));
            navigation.addView(button,new LinearLayout.LayoutParams(0,dp(54),1));
        }
        root.addView(navigation,new LinearLayout.LayoutParams(-1,dp(54)));
        fullPlayer.setVisibility(View.GONE);
        setContentView(root);
    }
    private ImageButton icon(int resource,int size){
        ImageButton b=new ImageButton(this);
        b.setImageResource(resource);
        b.setColorFilter(PRIMARY);
        b.setBackgroundColor(Color.TRANSPARENT);
        b.setScaleType(ImageButton.ScaleType.CENTER_INSIDE);
        b.setPadding(dp(10),dp(10),dp(10),dp(10));
        return b;
    }
    private void search(){
        showingPlaylists=false;libraryTitle.setText("Discover music");
        String query=searchInput.getText().toString().trim();
        if(query.isEmpty()||searching)return;
        searching=true;catalogQuery=query;catalogLoadingMore=false;
        trackCount.setText("Searching...");
        resetCatalog();
        TextView msg=text("Finding music...",14,SECONDARY,false);
        msg.setPadding(dp(12),dp(35),0,dp(35));
        add(list,msg,-1,-2);
        io.execute(()->{
            try{
                List<MusicCatalog.Song> result=MusicCatalog.search(query);
                runOnUiThread(()->render(result));
            }catch(Exception e){
                runOnUiThread(()->{
                    searching=false;
                    trackCount.setText("Unavailable");
                    resetCatalog();
                    TextView error=text("Search failed: "+(e.getMessage()==null?"check your connection":e.getMessage()),13,SECONDARY,false);
                    error.setPadding(0,dp(24),0,dp(24));
                    add(list,error,-1,-2);
                });
            }
        });
    }
    private void render(List<MusicCatalog.Song> songs){
        searching=false;
        lastSearch=new java.util.ArrayList<>(songs);
        showingPlaylists=false;libraryTitle.setText("Discover music");
        trackCount.setText(songs.size()+" results");
        resetCatalog();
        if(songs.isEmpty()){
            add(list,text("No matching songs",14,SECONDARY,false),-1,-2);return;
        }
        if(MusicCatalog.hasMore(catalogQuery))moreCatalog=this::fetchMoreCatalog;
        localRow("Select songs",()->selectSongs(songs,null,-1));
        batchCatalog(songs.size(),index->{
            MusicCatalog.Song song=songs.get(index);
            LinearLayout row=new LinearLayout(this);
            row.setGravity(Gravity.CENTER_VERTICAL);
            row.setBackground(bg(SURFACE,13));
            row.setPadding(dp(14),dp(4),dp(12),dp(4));
            ImageView thumbnail=new ImageView(this);
            thumbnail.setImageResource(R.drawable.ic_launcher);
            thumbnail.setScaleType(ImageView.ScaleType.CENTER_CROP);
            thumbnail.setBackground(bg(SURFACE_ALT,9));
            thumbnail.setClipToOutline(true);
            add(row,thumbnail,46,46);
            loadArtInto(thumbnail,song.art);
            LinearLayout details=column();
            details.setPadding(dp(8),0,dp(8),0);
            TextView title=text(song.title,14,PRIMARY,true);
            title.setSingleLine(true);title.setEllipsize(android.text.TextUtils.TruncateAt.END);
            add(details,title,-1,-2);
            TextView artist=text(song.artist==null?"":song.artist,11,SECONDARY,false);
            artist.setSingleLine(true);artist.setEllipsize(android.text.TextUtils.TruncateAt.END);
            artist.setPadding(0,dp(3),0,0);
            artist.setOnClickListener(v->{if(song.artist!=null&&!song.artist.isEmpty()){searchInput.setText(song.artist);search();}});
            add(details,artist,-1,-2);
            row.addView(details,new LinearLayout.LayoutParams(0,-2,1));
            TextView length=text(format(song.durationMs),11,SOFT,false);
            add(row,length,-2,-2);
            TextView addSong=text("  ⋮  ",20,PRIMARY,true);
            addSong.setOnClickListener(v->songMenu(song));
            add(row,addSong,42,46);
            row.setOnLongClickListener(v->{selectSongs(songs,null,index);return true;});
            row.setOnClickListener(v->{
                MusicCatalog.activateSearchQueue(song);
                if(!PlayerService.play(this,song))headerStatus.setText("Start playback from the app first.");
                else headerStatus.setText("Connecting to stream...");
            });
            LinearLayout.LayoutParams params=new LinearLayout.LayoutParams(-1,dp(65));
            params.bottomMargin=dp(7);
            list.addView(row,params);
        });
    }

    private static final int REQUEST_LRC=1201;
    private static final int REQUEST_PLAYLIST_EXPORT=1202;
    private static final int REQUEST_PLAYLIST_IMPORT=1203;
    private static final int REQUEST_LOCAL_MUSIC=1204;

    private void importLocalMusic(){
        Intent intent=new Intent(Intent.ACTION_OPEN_DOCUMENT);
        intent.addCategory(Intent.CATEGORY_OPENABLE);
        intent.setType("*/*");
        intent.putExtra(Intent.EXTRA_ALLOW_MULTIPLE,true);
        startActivityForResult(intent,REQUEST_LOCAL_MUSIC);
    }

    private void exportPlaylists(){
        Intent intent=new Intent(Intent.ACTION_CREATE_DOCUMENT);
        intent.addCategory(Intent.CATEGORY_OPENABLE);
        intent.setType("application/json");
        intent.putExtra(Intent.EXTRA_TITLE,"LeviMusic-playlists-backup.json");
        startActivityForResult(intent,REQUEST_PLAYLIST_EXPORT);
    }
    private void importPlaylists(){
        Intent intent=new Intent(Intent.ACTION_OPEN_DOCUMENT);
        intent.addCategory(Intent.CATEGORY_OPENABLE);
        intent.setType("application/json");
        startActivityForResult(intent,REQUEST_PLAYLIST_IMPORT);
    }

    private void importLyrics(){
        JSONObject current=PlayerService.getStatus();
        if(current==null||current.optString("title").isEmpty()){
            new AlertDialog.Builder(this).setTitle("Import synchronized lyrics")
                .setMessage("Play a song first. The selected LRC file will be matched to the current title and artist.")
                .setPositiveButton("OK",null).show();
            return;
        }
        Intent intent=new Intent(Intent.ACTION_OPEN_DOCUMENT);
        intent.addCategory(Intent.CATEGORY_OPENABLE);
        intent.setType("text/*");
        startActivityForResult(intent,REQUEST_LRC);
    }
    @Override protected void onActivityResult(int request,int result,Intent data){
        super.onActivityResult(request,result,data);
        if(result!=RESULT_OK||data==null)return;
        if(request==OrpheonSettings.REQUEST_PACKAGE){if(data.getData()!=null)OrpheonSettings.importFile(this,data.getData());return;}
        if(request==REQUEST_LOCAL_MUSIC){
            java.util.ArrayList<android.net.Uri> selected=new java.util.ArrayList<>();
            if(data.getClipData()!=null){
                for(int i=0;i<data.getClipData().getItemCount();i++)
                    selected.add(data.getClipData().getItemAt(i).getUri());
            }else if(data.getData()!=null)selected.add(data.getData());
            headerStatus.setText("Importing local music...");
            io.execute(()->{
                try{String message=OfflineLibrary.importFiles(this,selected);
                    handler.post(()->{headerStatus.setText(message);showPlaylists();});}
                catch(Exception error){handler.post(()->headerStatus.setText(
                    "Local import failed: "+error.getMessage()));}
            });
            return;
        }
        if(data.getData()==null)return;
        if(request==REQUEST_PLAYLIST_EXPORT){
            try(java.io.OutputStream out=getContentResolver().openOutputStream(data.getData())){
                if(out==null)throw new java.io.IOException("No output stream");
                out.write(PlaylistStore.exportJson(this).getBytes(java.nio.charset.StandardCharsets.UTF_8));
                out.flush();
                headerStatus.setText("Playlist backup saved successfully");
            }catch(Exception error){headerStatus.setText("Could not export playlists");}
            return;
        }
        if(request==REQUEST_PLAYLIST_IMPORT){
            try(java.io.InputStream in=getContentResolver().openInputStream(data.getData())){
                if(in==null)throw new java.io.IOException("No input stream");
                java.io.ByteArrayOutputStream output=new java.io.ByteArrayOutputStream();
                byte[] buffer=new byte[8192];
                int read;
                while((read=in.read(buffer))>=0){
                    if(output.size()+read>64_000_000)throw new java.io.IOException("Backup too large");
                    if(read>0)output.write(buffer,0,read);
                }
                String json=output.toString("UTF-8");
                JSONObject response=PlaylistStore.importBackup(this,json);
                headerStatus.setText(response.optString("message"));
                if(response.optBoolean("success"))showPlaylists();
            }catch(Exception error){headerStatus.setText("Unable to import playlist backup");}
            return;
        }
        if(request!=REQUEST_LRC)return;
        JSONObject current=PlayerService.getStatus();
        if(current==null)return;
        String title=current.optString("title"),artist=current.optString("artist");
        if(title.isEmpty())return;
        try(java.io.InputStream in=getContentResolver().openInputStream(data.getData())){
            if(in==null)return;
            java.io.ByteArrayOutputStream out=new java.io.ByteArrayOutputStream();
            byte[] buffer=new byte[4096];int count;
            while((count=in.read(buffer))!=-1){
                if(out.size()+count>250000)throw new java.io.IOException("LRC file too large");
                out.write(buffer,0,count);
            }
            String lrc=out.toString("UTF-8");
            boolean ok=LyricsStore.save(this,title,artist,lrc);
            headerStatus.setText(ok?"Synced LRC imported for "+title:"Invalid LRC timestamps");
        }catch(Exception ex){headerStatus.setText("Unable to import LRC file");}
    }
    private void createPlaylist(){
        EditText name=new EditText(this);
        name.setSingleLine(true);name.setHint("Playlist name");
        name.setFilters(new android.text.InputFilter[]{new android.text.InputFilter.LengthFilter(48)});
        name.setPadding(dp(18),dp(15),dp(18),dp(15));
        new AlertDialog.Builder(this).setTitle("Create playlist")
            .setView(name)
            .setPositiveButton("Create",(dialog,which)->{
                JSONObject result=PlaylistStore.create(this,name.getText().toString());
                headerStatus.setText(result.optString("message"));
                showPlaylists();
            }).setNegativeButton("Cancel",null).show();
    }
    private void importPublicPlaylist(){
        EditText url=new EditText(this);
        url.setSingleLine(true);url.setHint("YouTube or Spotify playlist URL");
        url.setInputType(InputType.TYPE_CLASS_TEXT|InputType.TYPE_TEXT_VARIATION_URI);
        new AlertDialog.Builder(this).setTitle("Import music playlist")
            .setView(url).setNegativeButton("Cancel",null)
            .setPositiveButton("Import",(dialog,which)->{
                String link=url.getText().toString().trim();
                headerStatus.setText("Importing playlist...");
                io.execute(()->{
                    try{
                        MusicCatalog.ImportedPlaylist imported=MusicCatalog.importPublicPlaylist(link);
                        JSONObject result=PlaylistStore.importSongs(this,imported.name,imported.songs);
                        handler.post(()->{headerStatus.setText(result.optString("message")+imported.summary());showPlaylists();});
                    }catch(Exception error){
                        handler.post(()->headerStatus.setText("Import failed: "+error.getMessage()));
                    }
                });
            }).show();
    }
    private void editPlaylist(String name){
        new AlertDialog.Builder(this).setTitle(name)
            .setItems(new String[]{"Open","Rename","Delete"},(dialog,which)->{
                if(which==0){showPlaylistSongs(name);return;}
                if(which==1){
                    EditText input=new EditText(this);input.setSingleLine(true);input.setText(name);
                    input.setFilters(new android.text.InputFilter[]{new android.text.InputFilter.LengthFilter(48)});
                    new AlertDialog.Builder(this).setTitle("Rename playlist").setView(input)
                        .setNegativeButton("Cancel",null)
                        .setPositiveButton("Save",(d,w)->{
                            JSONObject result=PlaylistStore.rename(this,name,input.getText().toString());
                            headerStatus.setText(result.optString("message"));showPlaylists();
                        }).show();
                }else new AlertDialog.Builder(this).setTitle("Delete "+name+"?")
                    .setMessage("Remove this playlist? Songs are not deleted from the service.")
                    .setPositiveButton("Delete",(d,w)->{PlaylistStore.delete(this,name);showPlaylists();})
                    .setNegativeButton("Cancel",null).show();
            }).show();
    }
    private void requestMusicAccess(){
        if(!LocalStorage.allowed(this)){
            requestPermissions(new String[]{LocalStorage.permission()},29);
        }else{
            LocalStorage.invalidate();showPlaylists();
        }
    }
    @Override public void onRequestPermissionsResult(int requestCode,String[] permissions,int[] grantResults){
        super.onRequestPermissionsResult(requestCode,permissions,grantResults);
        if(requestCode==29){
            LocalStorage.invalidate();
            if(showingPlaylists)showPlaylists();
            if(!LocalStorage.allowed(this))android.widget.Toast.makeText(this,"Music access is optional; enable it in Android app settings if desired.",android.widget.Toast.LENGTH_LONG).show();
        }
    }
    private void showPlaylists(){
        localBrowseFolder="";
        showingPlaylists=true;libraryTitle.setText("My Playlists");
        trackCount.setText("");
        resetCatalog();
        librarySearchControl();
        PlaylistStore.create(this,"Favorites");
        localRow("Listening statistics",()->{io.execute(()->{String report=ListeningStats.summary(this)+"\n\n"+PlaylistStore.topSummary(this);handler.post(()->new AlertDialog.Builder(this).setTitle("Listening statistics").setMessage(report).setPositiveButton("Close",null).show());});});
        localRow("Download manager",this::showDownloads);
        localRow("Offline storage · "+android.text.format.Formatter.formatFileSize(this,OfflineLibrary.storageBytes(this)),()->new AlertDialog.Builder(this).setTitle("Offline storage").setMessage("Saved music and lyrics: "+android.text.format.Formatter.formatFileSize(this,OfflineLibrary.storageBytes(this))+"\nOffline files are kept when clearing lyrics cache.").setPositiveButton("OK",null).show());
        LinearLayout backupControls=new LinearLayout(this);
        backupControls.setOrientation(LinearLayout.HORIZONTAL);
        backupControls.setGravity(Gravity.CENTER_VERTICAL);
        TextView save=text("Export backup",12,PRIMARY,true);
        save.setGravity(Gravity.CENTER);
        save.setBackground(bg(SURFACE,12));
        save.setOnClickListener(v->exportPlaylists());
        LinearLayout.LayoutParams saveParams=new LinearLayout.LayoutParams(0,dp(45),1);
        saveParams.setMargins(0,0,dp(7),0);
        backupControls.addView(save,saveParams);
        TextView restore=text("Import backup",12,PRIMARY,true);
        restore.setGravity(Gravity.CENTER);
        restore.setBackground(bg(SURFACE,12));
        restore.setOnClickListener(v->{
            new AlertDialog.Builder(this).setTitle("Restore playlist backup?")
                .setMessage("This replaces the playlists currently saved in LeviMusic. Export a backup first if needed.")
                .setPositiveButton("Choose file",(d,w)->importPlaylists())
                .setNegativeButton("Cancel",null).show();
        });
        backupControls.addView(restore,new LinearLayout.LayoutParams(0,dp(45),1));
        LinearLayout.LayoutParams backupMargin=new LinearLayout.LayoutParams(-1,dp(48));
        backupMargin.bottomMargin=dp(12);
        list.addView(backupControls,backupMargin);
        TextView importUrl=text("+ Import YouTube / Spotify playlist URL",13,PRIMARY,true);
        importUrl.setPadding(dp(15),dp(15),dp(15),dp(15));
        importUrl.setBackground(bg(SURFACE,12));
        importUrl.setOnClickListener(v->importPublicPlaylist());
        LinearLayout.LayoutParams importMargin=new LinearLayout.LayoutParams(-1,-2);
        importMargin.bottomMargin=dp(12);list.addView(importUrl,importMargin);
        TextView importLocal=text("+ Import local audio and matching LRC",13,PRIMARY,true);
        importLocal.setPadding(dp(15),dp(15),dp(15),dp(15));
        importLocal.setBackground(bg(SURFACE,12));
        importLocal.setOnClickListener(v->importLocalMusic());
        LinearLayout.LayoutParams localMargin=new LinearLayout.LayoutParams(-1,-2);
        localMargin.bottomMargin=dp(12);list.addView(importLocal,localMargin);
        TextView scanLocal=text(LocalStorage.allowed(this)?"Refresh Local Storage":"Allow access to device music",13,PRIMARY,true);
        scanLocal.setPadding(dp(15),dp(15),dp(15),dp(15));scanLocal.setBackground(bg(SURFACE,12));
        scanLocal.setOnClickListener(v->requestMusicAccess());add(list,scanLocal,-1,52);
        org.json.JSONArray items=PlaylistStore.list(this,"").optJSONArray("playlists");
        if(items==null||items.length()==0){
            TextView empty=text("No playlists yet. Tap + New to create one.",14,SECONDARY,false);
            empty.setPadding(dp(10),dp(34),dp(10),dp(16));add(list,empty,-1,-2);
            return;
        }
        for(int i=0;i<items.length();i++){
            JSONObject entry=items.optJSONObject(i);
            if(entry==null)continue;
            String name=entry.optString("name");
            if(name.startsWith(LocalStorage.PREFIX))continue;
            int count=entry.optInt("count");
            if(name.equals(LocalStorage.ROOT)){
                count=0;
                for(String key:LocalStorage.playlists(this).keySet())
                    if(key.equals(LocalStorage.ROOT)||key.matches("Local Storage / All songs \\(\\d+\\)"))count+=LocalStorage.playlists(this).get(key).size();
            }
            TextView item=text((name.equals(LocalStorage.ROOT)?"▸   ":"♫   ")+name+"    ·    "+count+" songs",15,PRIMARY,true);
            item.setBackground(bg(SURFACE,14));
            item.setPadding(dp(18),dp(16),dp(12),dp(16));
            item.setOnClickListener(v->{if(name.equals(LocalStorage.ROOT))showLocalFolder(name);else showPlaylistSongs(name);});
            if(!LocalStorage.reserved(name)&&!PlaylistStore.smart(name)&&!name.equals("Recently Added")&&!name.equals("Most Played")&&!name.equals("Recently Played"))item.setOnLongClickListener(v->{editPlaylist(name);return true;});
            LinearLayout.LayoutParams row=new LinearLayout.LayoutParams(-1,-2);
            row.bottomMargin=dp(8);list.addView(item,row);
        }
    }
    private void librarySearchControl(){
        TextView search=text("Search library  ›",14,SECONDARY,true);
        search.setPadding(dp(15),dp(12),dp(15),dp(12));search.setBackground(bg(SURFACE_ALT,14));
        search.setOnClickListener(v->{
            EditText field=new EditText(this);field.setSingleLine(true);field.setHint("Song, artist, folder or playlist");
            AlertDialog dialog=new AlertDialog.Builder(this).setTitle("Search library").setView(field)
                .setPositiveButton("Search",(d,w)->{String q=field.getText().toString().trim();if(!q.isEmpty())showPlaylistSongs(PlaylistStore.SEARCH_PREFIX+q);})
                .setNegativeButton("Cancel",null).create();
            field.setImeOptions(EditorInfo.IME_ACTION_SEARCH);
            field.setOnEditorActionListener((t,action,event)->{if(action==EditorInfo.IME_ACTION_SEARCH){String q=field.getText().toString().trim();dialog.dismiss();if(!q.isEmpty())showPlaylistSongs(PlaylistStore.SEARCH_PREFIX+q);return true;}return false;});
            dialog.show();
        });
        LinearLayout.LayoutParams lp=new LinearLayout.LayoutParams(-1,-2);lp.bottomMargin=dp(8);list.addView(search,lp);
    }
    private void localRow(String label,Runnable action){
        TextView item=text(label,15,PRIMARY,true);item.setBackground(bg(SURFACE,14));
        item.setPadding(dp(18),dp(16),dp(12),dp(16));item.setOnClickListener(v->action.run());
        LinearLayout.LayoutParams lp=new LinearLayout.LayoutParams(-1,-2);lp.bottomMargin=dp(8);list.addView(item,lp);
    }
    private void showLocalFolder(String folder){
        localBrowseFolder=folder;showingPlaylists=true;
        libraryTitle.setText(folder.equals(LocalStorage.ROOT)?folder:folder.substring(folder.lastIndexOf('/')+1));
        trackCount.setText(folder);resetCatalog();librarySearchControl();
        localRow("‹  "+(folder.equals(LocalStorage.ROOT)?"All playlists":"Parent folder"),()->{
            if(folder.equals(LocalStorage.ROOT))showPlaylists();
            else {int cut=folder.lastIndexOf('/');showLocalFolder(folder.substring(0,cut).trim());}
        });
        java.util.Map<String,List<MusicCatalog.Song>> entries=LocalStorage.playlists(this);
        java.util.Set<String> children=new java.util.TreeSet<>(String.CASE_INSENSITIVE_ORDER);
        String prefix=folder.equals(LocalStorage.ROOT)?LocalStorage.PREFIX:folder+"/";
        for(String key:entries.keySet()){
            if(key.equals(folder)){localRow("♫   "+(folder.equals(LocalStorage.ROOT)?"All songs":"Songs in this folder")+" · "+entries.get(key).size(),()->showPlaylistSongs(key));continue;}
            if(folder.equals(LocalStorage.ROOT)&&key.matches("Local Storage / All songs \\(\\d+\\)")){localRow("♫   "+key.substring(LocalStorage.PREFIX.length()),()->showPlaylistSongs(key));continue;}
            if(!key.startsWith(prefix))continue;
            String remaining=key.substring(prefix.length());int slash=remaining.indexOf('/');
            children.add(slash<0?remaining:remaining.substring(0,slash));
        }
        for(String child:children)localRow("▸   "+child,()->showLocalFolder(prefix+child));
    }
    private void showPlaylistSongs(String playlist){
        showingPlaylists=true;
        boolean search=playlist.startsWith(PlaylistStore.SEARCH_PREFIX);
        libraryTitle.setText(search?"Search results: "+playlist.substring(PlaylistStore.SEARCH_PREFIX.length()):LocalStorage.reserved(playlist)&&playlist.startsWith(LocalStorage.PREFIX)?playlist.substring(playlist.lastIndexOf('/')+1):playlist);
        List<MusicCatalog.Song> songs=PlaylistStore.songs(this,playlist);
        trackCount.setText(songs.size()+" songs");
        resetCatalog();
        TextView back=text("‹  "+(localBrowseFolder.isEmpty()?"All playlists":"Back to folder"),13,SECONDARY,true);
        back.setPadding(dp(12),dp(10),0,dp(16));
        back.setOnClickListener(v->{if(localBrowseFolder.isEmpty())showPlaylists();else showLocalFolder(localBrowseFolder);});add(list,back,-1,-2);
        librarySearchControl();
        if(!songs.isEmpty()){localRow("Select songs",()->selectSongs(songs,playlist,-1));
            if(!LocalStorage.reserved(playlist)&&!playlist.equals("Offline"))localRow("Download playlist",()->new AlertDialog.Builder(this).setTitle("Download playlist?").setMessage("Queue "+songs.size()+" songs and available lyrics.").setNegativeButton("Cancel",null).setPositiveButton("Download",(d,w)->{DownloadQueue.add(this,songs);showDownloads();}).show());}
        if(!LocalStorage.reserved(playlist)&&!playlist.equals("Offline"))localRow("Sort by title / artist",()->new AlertDialog.Builder(this).setTitle("Sort playlist view").setItems(new String[]{"Title","Artist"},(d,w)->showSortedPlaylist(playlist,w)).show());
        batchCatalog(songs.size(),index->{
            MusicCatalog.Song song=songs.get(index);
            LinearLayout row=new LinearLayout(this);
            row.setBackground(bg(SURFACE,12));
            row.setGravity(Gravity.CENTER_VERTICAL);
            LinearLayout details=column();details.setGravity(Gravity.CENTER_VERTICAL);details.setPadding(dp(12),0,dp(6),0);
            TextView item=text(song.title,14,PRIMARY,true);
            java.io.File savedAudio=OfflineLibrary.file(this,song.id);
            TextView sub=text(LocalStorage.subtitle(song)+(savedAudio!=null&&savedAudio.isFile()?" · Offline":""),11,SECONDARY,false);
            item.setSingleLine(true);sub.setSingleLine(true);
            item.setEllipsize(android.text.TextUtils.TruncateAt.END);sub.setEllipsize(android.text.TextUtils.TruncateAt.END);
            details.addView(item);details.addView(sub);
            row.addView(details,new LinearLayout.LayoutParams(0,dp(54),1));
            TextView remove=text(" × ",18,SECONDARY,true);
            remove.setPadding(dp(10),dp(8),dp(10),dp(8));
            remove.setOnClickListener(v->{PlaylistStore.remove(this,playlist,song.id);showPlaylistSongs(playlist);});
            if(!LocalStorage.reserved(playlist)&&!PlaylistStore.smart(playlist)&&!playlist.equals("Recently Added")&&!playlist.equals("Most Played")&&!playlist.equals("Recently Played"))add(row,remove,48,54);
            row.setOnLongClickListener(v->{selectSongs(songs,playlist,index);return true;});
            row.setOnClickListener(v->{
                if(search||PlaylistStore.smart(playlist)){MusicCatalog.activatePlaylistQueue(songs);headerStatus.setText(PlayerService.play(this,song)?"Playback requested":"Could not start player");}
                else {JSONObject response=PlaylistStore.play(this,playlist,index);headerStatus.setText(response.optString("message"));}
            });
            LinearLayout.LayoutParams params=new LinearLayout.LayoutParams(-1,dp(54));
            params.bottomMargin=dp(7);list.addView(row,params);
        });
    }
    private void showSortedPlaylist(String playlist,int sort){
        List<MusicCatalog.Song> songs=new java.util.ArrayList<>(PlaylistStore.songs(this,playlist));
        songs.sort(java.util.Comparator.comparing((MusicCatalog.Song s)->sort==0?s.title:s.artist,String.CASE_INSENSITIVE_ORDER).thenComparing(s->s.title,String.CASE_INSENSITIVE_ORDER));
        resetCatalog();localRow("‹ Back to playlist",()->showPlaylistSongs(playlist));
        batchCatalog(songs.size(),index->{MusicCatalog.Song song=songs.get(index);localRow(song.title+"\n"+LocalStorage.subtitle(song),()->{MusicCatalog.activatePlaylistQueue(songs);PlayerService.play(this,song);});});
    }
    private void addToPlaylist(MusicCatalog.Song song){
        org.json.JSONArray items=PlaylistStore.list(this,"").optJSONArray("playlists");
        if(items==null||items.length()==0){
            new AlertDialog.Builder(this).setTitle("No playlists yet")
                .setMessage("Create a playlist first using + New.")
                .setPositiveButton("Create",(d,w)->createPlaylist())
                .setNegativeButton("Cancel",null).show();
            return;
        }
        java.util.ArrayList<String> writable=new java.util.ArrayList<>();
        for(int i=0;i<items.length();i++){
            JSONObject entry=items.optJSONObject(i);
            if(entry!=null&&!LocalStorage.reserved(entry.optString("name")))writable.add(entry.optString("name"));
        }
        String[] names=writable.toArray(new String[0]);
        new AlertDialog.Builder(this).setTitle("Add to playlist")
            .setItems(names,(d,index)->{
                JSONObject result=PlaylistStore.add(this,names[index],song);
                headerStatus.setText(result.optString("message"));
            }).setNegativeButton("Cancel",null).show();
    }
    private void showDownloads(){
        JSONObject s=DownloadQueue.status();String message=s.optString("title")+"\n"+s.optString("message");
        new AlertDialog.Builder(this).setTitle("Download manager\n"+message).setItems(new String[]{"Refresh","Pause after current","Resume","Cancel pending"},(d,i)->{if(i==1)DownloadQueue.pause();else if(i==2)DownloadQueue.resume(this);else if(i==3)DownloadQueue.cancelPending();showDownloads();}).setNegativeButton("Close",null).show();
    }
    private void selectSongs(List<MusicCatalog.Song> songs,String source,int initial){
        String[] titles=new String[songs.size()];boolean[] checked=new boolean[songs.size()];
        for(int i=0;i<songs.size();i++){titles[i]=songs.get(i).title+" — "+songs.get(i).artist;checked[i]=i==initial;}
        AlertDialog dialog=new AlertDialog.Builder(this).setTitle("Select songs").setMultiChoiceItems(titles,checked,(d,i,v)->{checked[i]=v;}).setNeutralButton("Select all",null).setPositiveButton("Actions",(d,w)->{List<MusicCatalog.Song> chosen=new java.util.ArrayList<>();for(int i=0;i<checked.length;i++)if(checked[i])chosen.add(songs.get(i));if(chosen.isEmpty())return;
            new AlertDialog.Builder(this).setTitle(chosen.size()+" selected").setItems(new String[]{"Download","Add to playlist","Remove from playlist"},(a,i)->{
                if(i==0){DownloadQueue.add(this,chosen);showDownloads();}
                else if(i==1){JSONArray entries=PlaylistStore.list(this,"").optJSONArray("playlists");java.util.ArrayList<String> names=new java.util.ArrayList<>();if(entries!=null)for(int k=0;k<entries.length();k++){JSONObject e=entries.optJSONObject(k);if(e!=null&&!LocalStorage.reserved(e.optString("name"))&&!e.optString("name").equals("Recently Added"))names.add(e.optString("name"));}
                    new AlertDialog.Builder(this).setTitle("Choose playlist").setItems(names.toArray(new String[0]),(x,y)->{String dest=names.get(y);io.execute(()->{JSONObject r=PlaylistStore.batch(this,dest,chosen,java.util.Collections.emptySet());handler.post(()->headerStatus.setText(r.optString("message")));});}).show();}
                else if(source!=null&&!source.startsWith(PlaylistStore.SEARCH_PREFIX)&&!LocalStorage.reserved(source)&&!PlaylistStore.smart(source)&&!source.equals("Recently Added")&&!source.equals("Most Played")&&!source.equals("Recently Played"))new AlertDialog.Builder(this).setTitle("Remove "+chosen.size()+" entries?").setPositiveButton("Remove",(x,y)->{io.execute(()->{java.util.HashSet<String> ids=new java.util.HashSet<>();for(MusicCatalog.Song item:chosen)ids.add(item.id);PlaylistStore.batch(this,source,java.util.Collections.emptyList(),ids);handler.post(()->showPlaylistSongs(source));});}).setNegativeButton("Cancel",null).show();
            }).setNegativeButton("Cancel",null).show();
        }).setNegativeButton("Cancel",null).create();
        dialog.setOnShowListener(v->dialog.getButton(AlertDialog.BUTTON_NEUTRAL).setOnClickListener(x->{boolean all=true;for(boolean b:checked)all&=b;for(int i=0;i<checked.length;i++){checked[i]=!all;dialog.getListView().setItemChecked(i,!all);}dialog.getButton(AlertDialog.BUTTON_NEUTRAL).setText(all?"Select all":"Deselect all");}));dialog.show();
    }
    private void songMenu(MusicCatalog.Song song){
        String[] actions=new String[]{"Play now","Add to Up Next","Add to playlist","Save to Offline","Add to Favorites","Play Next","Explore artist","Explore album"};
        new AlertDialog.Builder(this).setTitle(song.title)
            .setItems(actions,(dialog,index)->{
                if(index==0){MusicCatalog.activateSearchQueue(song);PlayerService.play(this,song);}
                else if(index==1){
                    boolean added=MusicCatalog.enqueue(song);
                    headerStatus.setText(added?"Added to Up Next":"Already in Up Next");
                }else if(index==2)addToPlaylist(song);
                else if(index==4){PlaylistStore.create(this,"Favorites");headerStatus.setText(PlaylistStore.add(this,"Favorites",song).optString("message"));}
                else if(index==5){JSONObject s=PlayerService.getStatus();headerStatus.setText(MusicCatalog.editQueue("next",song.id,s==null?"":s.optString("id"),"")?"Playing next":"Start a song first");}
                else if(index==6){selectTab(0);searchInput.setText(song.artist);search();}
                else if(index==7){if(!song.album.isEmpty()){selectTab(0);searchInput.setText(song.artist+" "+song.album);search();}else new AlertDialog.Builder(this).setTitle("Explore album").setMessage("Album metadata is unavailable for this recording. Paste a public Spotify album or YouTube playlist link into Search or Import.").setPositiveButton("OK",null).show();}
                else {DownloadQueue.add(this,java.util.Collections.singletonList(song));showDownloads();}
            }).show();
    }
    private void selectTab(int tab){
        activeTab=tab;
        expandPlayer(false);
        searchBar.setVisibility(tab==0?View.VISIBLE:View.GONE);
        mainArea.setVisibility(View.VISIBLE);
        homeHero.setVisibility(tab==0?View.VISIBLE:View.GONE);
        if(tab==0){render(lastSearch);libraryTitle.setText("Discover music");}
        else if(tab==1)showPlaylists();
        else showSettingsTab();
        for(int i=0;i<navigation.getChildCount();i++)
            ((TextView)navigation.getChildAt(i)).setTextColor(i==tab?ACCENT:SOFT);
    }
    private void showSettingsTab(){
        libraryTitle.setText("Settings");
        resetCatalog();
        add(list,text("PLAYBACK & PERFORMANCE",12,SECONDARY,true),-1,30);
        localRow("Playback diagnostics",()->new AlertDialog.Builder(this).setTitle("Playback diagnostics").setMessage("Engine: Bridge / Media3\n"+headerStatus.getText()+"\nOffline: "+android.text.format.Formatter.formatFileSize(this,OfflineLibrary.storageBytes(this))).setPositiveButton("Copy",(d,w)->{ClipboardManager c=(ClipboardManager)getSystemService(CLIPBOARD_SERVICE);if(c!=null)c.setPrimaryClip(ClipData.newPlainText("LeviMusic diagnostics","Bridge / Media3\n"+headerStatus.getText()));}).setNegativeButton("Close",null).show());
        localRow("Audio tuning · Equalizer / Quality",this::audioTuningDialog);
        add(list,text("LYRICS & ROMANIZATION",12,SECONDARY,true),-1,30);
        localRow("Lyrics Studio · choose source",this::lyricStudioDialog);
        localRow("Clear automatic lyrics cache",()->{LyricsFinder.clearAutomaticCache(this);headerStatus.setText("Lyrics cache cleared · offline music retained");});
        localRow("Import synchronized lyrics",this::importLyrics);
        android.widget.Switch roman=new android.widget.Switch(this);
        roman.setText("Romanize lyrics");
        roman.setTextColor(PRIMARY);
        roman.setTextSize(16);
        roman.setPadding(dp(14),dp(12),dp(14),dp(12));
        roman.setChecked(LyricsStore.romanizeEnabled(this));
        roman.setOnCheckedChangeListener((button,checked)->LyricsStore.setRomanize(this,checked));
        add(list,roman,-1,68);
        TextView language=text("Lyric language: "+LyricsStore.romanizationLanguage(this)+"  ›",14,PRIMARY,false);
        language.setPadding(dp(14),dp(12),dp(14),dp(12));
        language.setOnClickListener(v->new AlertDialog.Builder(this).setTitle("Romanization language")
            .setItems(new String[]{"Auto","Japanese","Chinese","Korean"},(dialog,index)->{
                LyricsStore.setRomanizationLanguage(this,new String[]{"auto","ja","zh","ko"}[index]);
                showSettingsTab();
            }).show());
        add(list,language,-1,50);
        TextView note=text("Original lyrics stay visible. Japanese kanji readings use a Japanese dictionary; choose Japanese for titles written only in kanji.",12,SECONDARY,false);
        note.setPadding(dp(14),0,dp(14),dp(20));
        add(list,note,-1,-2);
        add(list,text("AUDIO EFFECTS",12,SECONDARY,true),-1,30);
        TextView beats=text("Allow audio analysis for experimental 3D beats  ›",15,PRIMARY,true);
        beats.setPadding(dp(14),dp(18),dp(14),dp(18));
        beats.setOnClickListener(v->{
            if(checkSelfPermission(Manifest.permission.RECORD_AUDIO)!=PackageManager.PERMISSION_GRANTED)
                requestPermissions(new String[]{Manifest.permission.RECORD_AUDIO},28);
            else new AlertDialog.Builder(this).setMessage("Audio analysis is ready for songs played in LeviMusic. Enable 3D Lyrics Beats in the Minecraft mod.")
                .setPositiveButton("OK",null).show();
        });
        add(list,beats,-1,72);
        add(list,text("STORAGE & SOURCES",12,SECONDARY,true),-1,30);
        TextView access=text("Local Storage · "+(LocalStorage.allowed(this)?"Music access granted":"Allow music access")+"  ›",15,PRIMARY,true);
        access.setPadding(dp(14),dp(18),dp(14),dp(18));access.setOnClickListener(v->requestMusicAccess());add(list,access,-1,72);
        TextView sources=text("Extensions & audio sources  ›",16,PRIMARY,true);
        sources.setPadding(dp(14),dp(18),dp(14),dp(18));sources.setOnClickListener(v->OrpheonSettings.open(this));add(list,sources,-1,62);
        TextView spotifyNote=text("Paste a public Spotify track or playlist URL to match songs on YouTube. No Spotify login needed.",12,SECONDARY,false);
        spotifyNote.setPadding(dp(14),0,dp(14),dp(12));add(list,spotifyNote,-1,-2);
        add(list,text("CONNECTION",12,SECONDARY,true),-1,30);
        TextView connection=text("Minecraft connection  ›",16,PRIMARY,true);
        connection.setPadding(dp(14),dp(18),dp(14),dp(18));
        connection.setBackground(bg(SURFACE,14));
        connection.setOnClickListener(v->showBridgeSettings());
        add(list,connection,-1,62);
        add(list,text("LeviMusic · v1.7.5 Beta4",12,SECONDARY,false),-1,36);
    }
    private void expandPlayer(boolean expanded){
        mainArea.setVisibility(expanded?View.GONE:View.VISIBLE);
        fullPlayer.setVisibility(expanded?View.VISIBLE:View.GONE);
        miniPlayer.setVisibility(expanded?View.GONE:View.VISIBLE);
        navigation.setVisibility(expanded?View.GONE:View.VISIBLE);
        searchBar.setVisibility(expanded?View.GONE:activeTab==0?View.VISIBLE:View.GONE);
        if(expanded){
            if(queueList==null){
                LinearLayout tabs=new LinearLayout(this);
                tabs.setPadding(0,dp(14),0,dp(8));
                queueTab=text("♫  Up Next",15,PRIMARY,true);
                queueTab.setGravity(Gravity.CENTER);queueTab.setPadding(dp(6),dp(12),dp(6),dp(12));
                queueTab.setOnClickListener(v->showUpNext());
                tabs.addView(queueTab,new LinearLayout.LayoutParams(0,-2,1));
                lyricsTab=text("✦  Lyrics",15,SECONDARY,true);
                lyricsTab.setGravity(Gravity.CENTER);lyricsTab.setPadding(dp(6),dp(12),dp(6),dp(12));
                lyricsTab.setOnClickListener(v->showPlayerLyrics());
                tabs.addView(lyricsTab,new LinearLayout.LayoutParams(0,-2,1));
                add(fullPlayer,tabs,-1,-2);
                queueScroll=new ScrollView(this);
                queueScroll.setOnScrollChangeListener((v,x,y,oldX,oldY)->{if(y>oldY&&appendQueue!=null&&queueList.getHeight()-y-queueScroll.getHeight()<dp(240))appendQueue.run();});
                queueScroll.setFillViewport(true);queueScroll.setVerticalScrollBarEnabled(false);
                queueList=column();queueList.setPadding(dp(4),dp(8),dp(4),dp(30));
                queueScroll.addView(queueList);
                fullPlayer.addView(queueScroll,new LinearLayout.LayoutParams(-1,0,1));
                lyricPanel=new LyricKaraokePanel(this);
                fullPlayer.addView(lyricPanel,new LinearLayout.LayoutParams(-1,0,1));
                lyricPanel.setVisibility(View.GONE);
                TextView close=text("⌄  Kembali ke beranda",14,SECONDARY,true);
                close.setGravity(Gravity.CENTER);
                close.setOnClickListener(v->expandPlayer(false));
                add(fullPlayer,close,-1,40);
            }
            if(detailTab==1)showPlayerLyrics();else showUpNext();
        }
    }
    private void setDetailTab(int tab){
        detailTab=tab;
        queueScroll.setVisibility(tab==0?View.VISIBLE:View.GONE);
        lyricPanel.setVisibility(tab==1?View.VISIBLE:View.GONE);
        queueTab.setTextColor(tab==0?ACCENT:SECONDARY);
        lyricsTab.setTextColor(tab==1?ACCENT:SECONDARY);
        queueTab.setBackground(bg(tab==0?SURFACE_ALT:SURFACE,14));
        lyricsTab.setBackground(bg(tab==1?SURFACE_ALT:SURFACE,14));
    }
    private void showUpNext(){
        if(queueList==null)return;
        setDetailTab(0);
        JSONObject state=PlayerService.getStatus();
        String id=state==null?"":state.optString("id");
        org.json.JSONArray tracks=MusicCatalog.queueJson(id).optJSONArray("tracks");
        queueList.removeAllViews();
        TextView eyebrow=text("ANTREAN PUTAR",11,ACCENT,true);
        eyebrow.setLetterSpacing(.12f);eyebrow.setPadding(dp(12),dp(8),0,dp(16));
        add(queueList,eyebrow,-1,-2);
        TextView manage=text("Clear queue  ·  Save queue",13,ACCENT,true);manage.setPadding(dp(12),dp(12),dp(12),dp(12));add(queueList,manage,-1,-2);
        manage.setOnClickListener(v->new AlertDialog.Builder(this).setTitle("Queue options").setItems(new String[]{"Clear upcoming","Save as playlist"},(d,i)->{if(i==0){MusicCatalog.editQueue("clear","",id,"");showUpNext();}else{EditText input=new EditText(this);input.setSingleLine(true);new AlertDialog.Builder(this).setTitle("Playlist name").setView(input).setPositiveButton("Save",(a,b)->headerStatus.setText(PlaylistStore.importSongs(this,input.getText().toString(),MusicCatalog.queueSnapshot()).optString("message"))).setNegativeButton("Cancel",null).show();}}).show());
        appendQueue=null;++queueGeneration;
        if(tracks!=null)batchQueue(tracks.length(),i->{
            JSONObject item=tracks.optJSONObject(i);
            if(item==null)return;
            String trackId=item.optString("id");
            MusicCatalog.Song song=MusicCatalog.find(trackId);
            LinearLayout row=new LinearLayout(this);row.setGravity(Gravity.CENTER_VERTICAL);
            row.setBackground(bg(i==0?0xFF2D5052:SURFACE_ALT,16));
            row.setPadding(dp(12),dp(9),dp(10),dp(9));
            TextView order=text(i==0?"▶":String.format(Locale.ROOT,"%02d",i+1),13,ACCENT,true);
            order.setGravity(Gravity.CENTER);add(row,order,34,42);
            LinearLayout detail=column();detail.setPadding(dp(8),0,dp(4),0);
            TextView name=text(item.optString("title"),14,PRIMARY,true);
            name.setSingleLine(true);name.setEllipsize(android.text.TextUtils.TruncateAt.END);
            add(detail,name,-1,-2);
            TextView artist=text(item.optString("artist"),11,SECONDARY,false);
            artist.setSingleLine(true);artist.setEllipsize(android.text.TextUtils.TruncateAt.END);
            add(detail,artist,-1,-2);
            row.addView(detail,new LinearLayout.LayoutParams(0,-2,1));
            if(i>0){
                TextView remove=text("×",22,SECONDARY,false);remove.setGravity(Gravity.CENTER);
                remove.setOnClickListener(v->{MusicCatalog.removeUpcoming(trackId,id);
                    PlayerService.requestRadioRefill();showUpNext();});
                add(row,remove,38,42);
            }
            if(song!=null){row.setOnClickListener(v->{PlayerService.play(this,song);showUpNext();});
                if(i>0)row.setOnLongClickListener(v->{new AlertDialog.Builder(this).setTitle(song.title).setItems(new String[]{"Play next","Move up","Move down"},(d,j)->{MusicCatalog.editQueue(j==0?"next":j==1?"up":"down",trackId,id,"");showUpNext();}).show();return true;});}
            LinearLayout.LayoutParams slot=new LinearLayout.LayoutParams(-1,-2);
            slot.bottomMargin=dp(8);queueList.addView(row,slot);
        });
        if(tracks==null||tracks.length()==0){
            TextView help=text("Up Next is empty. Search for a song and add it from the ⋮ menu.",14,SECONDARY,false);
            help.setPadding(dp(14),dp(20),dp(14),dp(20));add(queueList,help,-1,-2);
        }
        loadedQueueId=id;
    }
    private static final String[] LYRIC_SOURCES={"Auto","Local LRC","lrc.red","BetterLyrics TTML","LRCLIB","NetEase","QQ Music","LiriQo","YouTube captions"};
    private void audioTuningDialog(){
        android.content.SharedPreferences prefs=getSharedPreferences("audio_options",MODE_PRIVATE);String[] raw=AudioTuning.sanitize(prefs.getString("eqBands",AudioTuning.preset(0))).split(",");
        int[] gains=new int[10];for(int i=0;i<10;i++)gains[i]=Integer.parseInt(raw[i]);int[] q={prefs.getInt("quality",0)};
        LinearLayout body=column();body.setPadding(dp(16),dp(8),dp(16),dp(8));ScrollView scroll=new ScrollView(this);scroll.addView(body);
        TextView qualityLabel=text("Audio quality: "+new String[]{"Auto","Low","Normal","High"}[Math.max(0,Math.min(3,q[0]))],14,PRIMARY,true);add(body,qualityLabel,-1,44);
        qualityLabel.setOnClickListener(v->new AlertDialog.Builder(this).setTitle("Audio quality (next stream)").setItems(new String[]{"Auto","Low","Normal","High"},(d,i)->{q[0]=i;qualityLabel.setText("Audio quality: "+new String[]{"Auto","Low","Normal","High"}[i]);}).show());
        TextView preset=text("Choose equalizer preset",14,ACCENT,true);add(body,preset,-1,44);android.widget.SeekBar[] bars=new android.widget.SeekBar[10];
        for(int i=0;i<10;i++){final int n=i;TextView label=text(AudioTuning.HZ[i]+" Hz  ·  "+gains[i]+" dB",12,PRIMARY,false);add(body,label,-1,-2);android.widget.SeekBar bar=new android.widget.SeekBar(this);bars[i]=bar;bar.setMax(24);bar.setProgress(gains[i]+12);add(body,bar,-1,-2);bar.setOnSeekBarChangeListener(new android.widget.SeekBar.OnSeekBarChangeListener(){public void onProgressChanged(android.widget.SeekBar s,int v,boolean user){gains[n]=v-12;label.setText(AudioTuning.HZ[n]+" Hz  ·  "+gains[n]+" dB");}public void onStartTrackingTouch(android.widget.SeekBar s){}public void onStopTrackingTouch(android.widget.SeekBar s){}});}
        preset.setOnClickListener(v->new AlertDialog.Builder(this).setTitle("Equalizer presets").setItems(new String[]{"Flat","Bass Boost","Vocal","Rock","Pop"},(d,i)->{for(int n=0;n<10;n++)bars[n].setProgress(AudioTuning.PRESETS[i][n]+12);}).show());
        new AlertDialog.Builder(this).setTitle("10-band equalizer").setView(scroll).setPositiveButton("Apply",(d,w)->PlayerService.tuning(this,AudioTuning.join(gains),q[0])).setNegativeButton("Cancel",null).show();
    }
    private int lyricRequestGeneration;
    private void lyricStudioDialog(){JSONObject s=PlayerService.getStatus();if(s==null||!s.optBoolean("available")){headerStatus.setText("Play a song first");return;}String id=s.optString("id");
        int selected=getSharedPreferences("lyric_sources",MODE_PRIVATE).getInt(id,0);
        new AlertDialog.Builder(this).setTitle("Lyrics Studio").setSingleChoiceItems(LYRIC_SOURCES,selected,(d,i)->{getSharedPreferences("lyric_sources",MODE_PRIVATE).edit().putInt(id,i).apply();loadedLyricId="";requestedLyricId="";showPlayerLyrics();d.dismiss();}).setNegativeButton("Cancel",null).show();}
    private void showPlayerLyrics(){
        if(lyricPanel==null)return;
        setDetailTab(1);
        JSONObject state=PlayerService.getStatus();
        if(state==null||!state.optBoolean("available")){
            lyricPanel.showMessage("Play a song to view synchronized lyrics");return;
        }
        String id=state.optString("id");
        if(id.equals(loadedLyricId)||id.equals(requestedLyricId))return;
        String title=state.optString("title"),artist=state.optString("artist");
        int duration=state.optInt("durationMs");
        MusicCatalog.Song song=MusicCatalog.find(id);
        requestedLyricId=id;final int ticket=++lyricRequestGeneration;
        lyricPanel.showMessage("Finding synchronized lyrics…");
        io.execute(()->{
            JSONObject result=LyricsFinder.find(this,title,artist,duration,
                song==null?(id.matches("[A-Za-z0-9_-]{11}")?"https://www.youtube.com/watch?v="+id:""):song.url,LyricsStore.romanizationLanguage(this),getSharedPreferences("lyric_sources",MODE_PRIVATE).getInt(id,0));
            String raw=result.optString("syncedLyrics");
            String reading=raw.isEmpty()||!LyricsStore.romanizeEnabled(this)?"":
                LyricsRomanizer.lrc(raw,title,LyricsStore.romanizationLanguage(this));
            runOnUiThread(()->{
                if(ticket!=lyricRequestGeneration||!id.equals(requestedLyricId))return;
                loadedLyricId=id;requestedLyricId="";
                lyricPanel.setLyrics(raw,reading,result.optString("source"));
                lyricPanel.update(PlayerService.getAccuratePosition());
            });
        });
    }
    @Override public void onBackPressed(){
        if(fullPlayer.getVisibility()==View.VISIBLE){expandPlayer(false);return;}
        super.onBackPressed();
    }
    private static String format(long ms){
        long seconds=Math.max(0,ms/1000);
        return String.format(Locale.ROOT,"%d:%02d",seconds/60,seconds%60);
    }
    private final Runnable poll=new Runnable(){
        @Override public void run(){
            JSONObject state=PlayerService.getStatus();
            if(state!=null){
                currentTitle.setText(state.optString("title","Nothing playing"));
                currentArtist.setText(state.optString("artist",""));
                miniTitle.setText(state.optString("title","Nothing playing"));
                miniArtist.setText(state.optString("artist",""));
                heroNow.setText(state.optString("title","A new world, a new soundtrack."));
                miniPlay.setImageResource(state.optBoolean("playing")?R.drawable.ic_pause:R.drawable.ic_play);
                boolean playing=state.optBoolean("playing");
                playButton.setImageResource(playing?R.drawable.ic_pause:R.drawable.ic_play);
                long position=state.optLong("positionMs"),duration=state.optLong("durationMs");
                currentDuration=(int)Math.min(Integer.MAX_VALUE,Math.max(0,duration));
                if(!dragging && duration>0){
                    timeline.setProgress((int)Math.min(1000,position*1000/duration));
                }
                timeLabel.setText(format(position)+" / "+format(duration));
                headerStatus.setText(state.optString("message",""));
                showCover(state.optString("art",""));
                String id=state.optString("id");
                if(fullPlayer.getVisibility()==View.VISIBLE){
                    if(detailTab==1&&!id.equals(loadedLyricId)&&!id.equals(requestedLyricId))
                        showPlayerLyrics();
                    else if(detailTab==0&&!id.equals(loadedQueueId))showUpNext();
                }
            }
            handler.postDelayed(this,450);
        }
    };
    private void loadArtInto(ImageView target,String url){
        if(url==null||!url.startsWith("https://")){
            target.setTag(null);target.setImageResource(R.drawable.ic_launcher);return;
        }
        if(url.equals(target.getTag()))return;
        target.setTag(url);
        Bitmap cached;
        synchronized(coverCache){cached=coverCache.get(url);}
        if(cached!=null){target.setImageBitmap(cached);return;}
        final String request=url;
        artIo.execute(()->{
            try{
                java.net.URLConnection connection=new URL(request).openConnection();
                connection.setConnectTimeout(4500);
                connection.setReadTimeout(4500);
                try(InputStream stream=connection.getInputStream()){
                    BitmapFactory.Options options=new BitmapFactory.Options();
                    options.inSampleSize=2;
                    Bitmap bitmap=BitmapFactory.decodeStream(stream,null,options);
                    if(bitmap==null)return;
                    synchronized(coverCache){coverCache.put(request,bitmap);}
                    runOnUiThread(()->{
                        if(target!=null && request.equals(target.getTag()))
                            target.setImageBitmap(bitmap);
                    });
                }
            }catch(Exception ignored){}
        });
    }
    private void showCover(String url){
        if(url==null)url="";
        if(url.equals(currentCoverUrl))return;
        currentCoverUrl=url;
        loadArtInto(largeCover,url);
        loadArtInto(miniCover,url);
        if(url.isEmpty()||!url.startsWith("https://")){
            currentCover.setImageResource(R.drawable.ic_launcher);
            return;
        }
        final String requested=url;
        Bitmap fromCache;
        synchronized(coverCache){fromCache=coverCache.get(requested);}
        if(fromCache!=null){currentCover.setImageBitmap(fromCache);return;}
        currentCover.setImageResource(R.drawable.ic_launcher);
        artIo.execute(()->{
            try{
                URL remote=new URL(requested);
                java.net.URLConnection connection=remote.openConnection();
                connection.setConnectTimeout(5500);
                connection.setReadTimeout(5500);
                try(InputStream stream=connection.getInputStream()){
                    BitmapFactory.Options options=new BitmapFactory.Options();
                    options.inSampleSize=2;
                    Bitmap bitmap=BitmapFactory.decodeStream(stream,null,options);
                    if(bitmap==null)return;
                    synchronized(coverCache){coverCache.put(requested,bitmap);}
                    runOnUiThread(()->{
                        if(requested.equals(currentCoverUrl)&&currentCover!=null)
                            currentCover.setImageBitmap(bitmap);
                    });
                }
            }catch(Exception ignored){}
        });
    }
    private void showBridgeSettings(){
        String token=BridgeService.getOrCreateToken(this);
        String info="Connect Minecraft to Aurelis Symphony.\n\n"
             +"1. Open this app once so the local Bridge is ready.\n"
             +"2. Enable LeviMusic 1.7.1 in LeviLauncher and enter a world.\n"
             +"3. Wait up to four seconds: the mod switches to Bridge automatically.\n"
             +"4. If the app is unavailable, the same mod returns to Aurelis fallback.\n\n"
             +"PAIRING KEY:\n"+token+"\n\n"
             +"Copy the key only for manual recovery. Notification Access is optional.";
        new AlertDialog.Builder(this)
            .setTitle("Pair Minecraft")
            .setMessage(info)
            .setPositiveButton("Pair Minecraft (copy)",(dialog,which)->{
                ((ClipboardManager)getSystemService(CLIPBOARD_SERVICE))
                    .setPrimaryClip(ClipData.newPlainText("LeviMusic bridge key",token));
            })
            .setNeutralButton("Notification Access",(dialog,which)->{
                startActivity(new Intent(Settings.ACTION_NOTIFICATION_LISTENER_SETTINGS));
            })
            .setNegativeButton("Close",null)
            .show();
    }
    private void showPairingTutorial(){
        String info="One LeviPack now handles both modes.\n\n"
            +"• Without this app: Aurelis fallback searches and plays music directly.\n"
            +"• With this app open: Bridge is detected and selected automatically.\n"
            +"• The in-game AUTO / BRIDGE badge shows the active engine.\n"
            +"• Open Settings any time to copy the recovery key or grant optional Notification Access.";
        new AlertDialog.Builder(this)
            .setTitle("Quick pairing tutorial")
            .setMessage(info)
            .setPositiveButton("Got it",(dialog,which)->
                getPreferences(MODE_PRIVATE).edit().putBoolean("pair_tutorial_v170",true).apply())
            .setNeutralButton("Pairing details",(dialog,which)->showBridgeSettings())
            .setCancelable(false)
            .show();
    }
    @Override public void onDestroy(){
        handler.removeCallbacks(poll);handler.removeCallbacks(lyricTicker);
        io.shutdownNow();artIo.shutdownNow();super.onDestroy();
    }
}


