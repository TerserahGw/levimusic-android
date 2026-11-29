package com.reaaurelis.levimusic.bridge;

import android.app.Activity;
import android.app.AlertDialog;
import android.content.Intent;
import android.net.Uri;
import android.widget.EditText;
import android.widget.Toast;
import app.myspoti.extensions.Catalog;
import app.myspoti.extensions.LeviSources;
import app.myspoti.extensions.Setting;
import java.io.*;
import java.util.*;
import java.util.concurrent.*;
import org.json.JSONObject;

/** User-approved extensions; no automatic installation or account credential access. */
final class OrpheonSettings {
    static final int REQUEST_PACKAGE=1205;
    private static final ExecutorService IO=Executors.newSingleThreadExecutor();
    private OrpheonSettings(){}
    interface Job<T>{T run() throws Exception;}
    interface Done<T>{void show(T value);}
    private static <T> void task(Activity a,String label,Job<T> job,Done<T> done){
        Toast.makeText(a,label,Toast.LENGTH_SHORT).show();
        IO.execute(()->{
            try{T value=job.run();a.runOnUiThread(()->{if(!a.isFinishing()&&!a.isDestroyed())done.show(value);});}
            catch(Exception e){a.runOnUiThread(()->{if(!a.isFinishing()&&!a.isDestroyed())new AlertDialog.Builder(a).setTitle("Extensions").setMessage(e.getMessage()==null?"Extension operation failed":e.getMessage()).setPositiveButton("OK",null).show();});}
        });
    }
    static void open(Activity a){
        LeviSources.init(new File(a.getFilesDir(),"orpheon-extensions"));
        new AlertDialog.Builder(a).setTitle("Orpheon extensions")
            .setItems(new String[]{"Browse extension repositories","Install from address","Add index.json repository","Install ZIP file","Installed / source order"},(d,i)->{
                switch(i){
                    case 0:browse(a);break;
                    case 1:address(a,false);break;
                    case 2:address(a,true);break;
                    case 3:Intent intent=new Intent(Intent.ACTION_OPEN_DOCUMENT).addCategory(Intent.CATEGORY_OPENABLE).setType("*/*");a.startActivityForResult(intent,REQUEST_PACKAGE);break;
                    case 4:installed(a);break;
                }
            }).setNegativeButton("Close",null).show();
    }
    private static void browse(Activity a){
        task(a,"Finding extension repositories...",LeviSources::discover,repos->{
            if(repos.isEmpty()){new AlertDialog.Builder(a).setMessage("No repositories returned. Install from an address or ZIP.").setPositiveButton("OK",null).show();return;}
            String[] names=repos.toArray(new String[0]);
            new AlertDialog.Builder(a).setTitle("Community extensions (unverified)")
                .setItems(names,(d,i)->prepare(a,"https://github.com/"+names[i],null)).setNegativeButton("Back",(d,w)->open(a)).show();
        });
    }
    private static void address(Activity a,boolean index){
        EditText input=new EditText(a);input.setSingleLine(true);input.setHint(index?"https://…/index.json":"GitHub repository or HTTPS extension.zip");
        new AlertDialog.Builder(a).setTitle(index?"Extension repository":"Install extension").setView(input)
            .setMessage("Only use repositories you trust.")
            .setPositiveButton(index?"Browse":"Inspect",(d,w)->{
                String url=input.getText().toString().trim();if(url.isEmpty())return;
                if(index)task(a,"Loading index...",()->LeviSources.index(url),c->index(a,url,c));
                else prepare(a,url,null);
            }).setNegativeButton("Cancel",null).show();
    }
    private static void index(Activity a,String url,Catalog catalog){
        ArrayList<Catalog.Entry> entries=new ArrayList<>();
        for(Catalog.Entry e:catalog.getExtensions()){
            if(catalog.blocks(e.getId(),e.getSha256())!=null)continue;
            if(e.preview().declares(app.myspoti.extensions.Action.AUDIO_SOURCE)||e.preview().declares(app.myspoti.extensions.Action.DOWNLOAD_SOURCE))entries.add(e);
        }
        if(entries.isEmpty()){new AlertDialog.Builder(a).setMessage("No audio/download extensions in this index.").setPositiveButton("OK",null).show();return;}
        String[] names=new String[entries.size()];
        for(int i=0;i<names.length;i++)names[i]=entries.get(i).getName()+" · "+entries.get(i).getVersion();
        new AlertDialog.Builder(a).setTitle(catalog.getName()).setItems(names,(d,i)->task(a,"Inspecting extension...",()->LeviSources.prepareEntry(url,entries.get(i)),p->consent(a,p))).setNegativeButton("Back",(d,w)->open(a)).show();
    }
    private static void prepare(Activity a,String url,String expected){
        task(a,"Downloading extension...",()->LeviSources.prepare(url,expected),p->consent(a,p));
    }
    static void importFile(Activity a,Uri uri){
        task(a,"Inspecting ZIP...",()->{
            try(InputStream in=a.getContentResolver().openInputStream(uri);ByteArrayOutputStream out=new ByteArrayOutputStream()){
                if(in==null)throw new IOException("Cannot open ZIP");
                byte[] buf=new byte[8192];int n;
                while((n=in.read(buf))!=-1){if(out.size()+n>2*1024*1024)throw new IOException("Package too large");out.write(buf,0,n);}
                return LeviSources.inspect(out.toByteArray(),null,"Local ZIP");
            }
        },p->consent(a,p));
    }
    private static void consent(Activity a,LeviSources.Pending p){
        new AlertDialog.Builder(a).setTitle("Review extension permissions").setMessage(LeviSources.consent(p))
            .setPositiveButton("Accept & install",(d,w)->task(a,"Installing...",()->{LeviSources.install(p);return p.getManifest().getName();},name->{Toast.makeText(a,name+" installed",Toast.LENGTH_SHORT).show();installed(a);}))
            .setNegativeButton("Cancel",null).show();
    }
    private static void installed(Activity a){
        task(a,"Reading installed sources...",LeviSources::list,items->{
            if(items.isEmpty()){new AlertDialog.Builder(a).setMessage("No extensions installed.").setPositiveButton("Install",(d,w)->open(a)).show();return;}
            String[] names=new String[items.size()];
            for(int i=0;i<names.length;i++)names[i]=(i+1)+". "+items.get(i).getName()+" · "+(items.get(i).getEnabled()?"Enabled":"Disabled")+" · "+items.get(i).getVersion();
            new AlertDialog.Builder(a).setTitle("Source priority (first → last)").setItems(names,(d,i)->manage(a,items.get(i))).setNegativeButton("Back",(d,w)->open(a)).show();
        });
    }
    private static void manage(Activity a,LeviSources.Installed item){
        String id=item.getId();
        new AlertDialog.Builder(a).setTitle(item.getName())
            .setItems(new String[]{item.getEnabled()?"Disable":"Enable","Move to first priority","Extension settings","Remove"},(d,i)->{
                if(i==0)task(a,"Updating source...",()->{LeviSources.enable(id,!item.getEnabled());return true;},x->installed(a));
                else if(i==1)task(a,"Updating priority...",()->{LeviSources.moveFirst(id);return true;},x->installed(a));
                else if(i==2)settings(a,item);
                else new AlertDialog.Builder(a).setTitle("Remove extension?").setMessage("Its private settings and storage will be removed.").setPositiveButton("Remove",(di,w)->task(a,"Removing...",()->{LeviSources.remove(id);return true;},x->installed(a))).setNegativeButton("Cancel",null).show();
            }).setNegativeButton("Back",(d,w)->installed(a)).show();
    }
    private static void settings(Activity a,LeviSources.Installed item){
        List<Setting> settings=item.getManifest().getSettings();
        if(settings.isEmpty()){new AlertDialog.Builder(a).setMessage("This extension has no configurable settings.").setPositiveButton("Back",(d,w)->manage(a,item)).show();return;}
        String[] labels=new String[settings.size()];for(int i=0;i<labels.length;i++)labels[i]=settings.get(i).getLabel();
        new AlertDialog.Builder(a).setTitle("Extension settings").setItems(labels,(d,i)->edit(a,item,settings.get(i))).setNegativeButton("Back",(d,w)->manage(a,item)).show();
    }
    private static void edit(Activity a,LeviSources.Installed item,Setting setting){
        String id=item.getId(),key=setting.getKey(),type=setting.getType();
        if("choice".equals(type)){
            List<String> choices=setting.getOptions();
            new AlertDialog.Builder(a).setTitle(setting.getLabel()).setItems(choices.toArray(new String[0]),(d,i)->save(a,item,key,JSONObject.quote(choices.get(i)))).show();return;
        }
        if("toggle".equals(type)||"boolean".equals(type)){
            new AlertDialog.Builder(a).setTitle(setting.getLabel()).setItems(new String[]{"On","Off"},(d,i)->save(a,item,key,i==0?"true":"false")).show();return;
        }
        EditText input=new EditText(a);input.setSingleLine(true);
        String old=LeviSources.setting(id,key);
        if(old!=null)try{Object v=new org.json.JSONTokener(old).nextValue();input.setText(String.valueOf(v));}catch(Exception ignored){}
        if("secret".equals(type)||"password".equals(type))input.setInputType(129);
        new AlertDialog.Builder(a).setTitle(setting.getLabel()).setMessage(setting.getDescription()).setView(input)
            .setPositiveButton("Save",(d,w)->{String v=input.getText().toString();if("number".equals(type)){try{Double.parseDouble(v);save(a,item,key,v);}catch(Exception e){Toast.makeText(a,"Invalid number",Toast.LENGTH_SHORT).show();}}else save(a,item,key,JSONObject.quote(v));}).setNegativeButton("Cancel",null).show();
    }
    private static void save(Activity a,LeviSources.Installed item,String key,String json){
        task(a,"Saving...",()->{LeviSources.setSetting(item.getId(),key,json);return true;},x->settings(a,item));
    }
}
