package com.reaaurelis.levimusic.bridge;

import android.net.Uri;
import androidx.media3.common.C;
import androidx.media3.common.MediaItem;
import androidx.media3.common.util.UnstableApi;
import androidx.media3.datasource.BaseDataSource;
import androidx.media3.datasource.DataSpec;
import androidx.media3.datasource.DataSource;
import androidx.media3.exoplayer.source.MediaSource;
import androidx.media3.exoplayer.source.ProgressiveMediaSource;
import androidx.media3.exoplayer.dash.DashMediaSource;
import app.myspoti.extensions.AudioStream;
import app.myspoti.extensions.ExtensionMediaHttp;
import app.myspoti.extensions.LeviSources;
import java.io.*;
import java.util.*;

/** Extension media never goes through an unrestricted platform URL handler. */
@UnstableApi
final class OrpheonMediaSource {
    private static final String MANIFEST="https://levimusic.invalid/extension.mpd";
    static String address(AudioStream stream){return stream.getManifest()!=null?MANIFEST:stream.getUrl();}
    static MediaSource create(MediaItem item,AudioStream stream) throws IOException {
        byte[] manifest=null;
        if(stream.getManifest()!=null){
            manifest=android.util.Base64.decode(stream.getManifest(),android.util.Base64.DEFAULT);
            if(manifest.length>1024*1024)throw new IOException("Manifest too large");
            String xml=new String(manifest,java.nio.charset.StandardCharsets.UTF_8);
            if(xml.contains("<!DOCTYPE")||xml.contains("<!ENTITY")||xml.contains("ContentProtection"))
                throw new IOException("Unsupported protected or unsafe manifest");
        }
        final byte[] inline=manifest;
        String mediaOrigin=stream.getUrl().isEmpty()?"":Uri.parse(stream.getUrl()).getAuthority();
        if(inline!=null){java.util.regex.Matcher m=java.util.regex.Pattern.compile("(?:initialization|media)=\"(https://[^\"<>]+)\"").matcher(new String(inline,java.nio.charset.StandardCharsets.UTF_8));if(m.find())mediaOrigin=Uri.parse(m.group(1)).getAuthority();}
        final String origin=mediaOrigin==null?"":mediaOrigin;
        final Map<String,String> headers=stream.getHeaders();
        DataSource.Factory f=()->new SafeDataSource(inline,origin,headers);
        return inline!=null?new DashMediaSource.Factory(f).createMediaSource(item.buildUpon().setMimeType("application/dash+xml").build())
            :new ProgressiveMediaSource.Factory(f).createMediaSource(item);
    }
    private static final class SafeDataSource extends BaseDataSource {
        private final byte[] inline;
        private final String origin;
        private final Map<String,String> headers;
        private ExtensionMediaHttp.Opened opened;
        private InputStream in;
        private Uri uri;
        private long remain;
        private boolean started;
        SafeDataSource(byte[] inline,String origin,Map<String,String> headers){super(true);this.inline=inline;this.origin=origin;this.headers=headers;}
        @Override public long open(DataSpec spec) throws IOException {
            transferInitializing(spec);uri=spec.uri;remain=C.LENGTH_UNSET;
            try{
                if(inline!=null&&MANIFEST.equals(uri.toString())){
                    if(spec.position>inline.length)throw new IOException("Manifest range invalid");
                    int len=(int)Math.min(inline.length-spec.position,spec.length==C.LENGTH_UNSET?Long.MAX_VALUE:spec.length);
                    in=new ByteArrayInputStream(inline,(int)spec.position,len);remain=len;
                }else{
                    if(!"https".equals(uri.getScheme())||uri.getHost()==null||"levimusic.invalid".equals(uri.getHost()))
                        throw new IOException("Extension media requires a public HTTPS address");
                    Map<String,String> fixed=new HashMap<>();
                    if(spec.position!=0||spec.length!=C.LENGTH_UNSET)fixed.put("Range","bytes="+spec.position+"-"+(spec.length==C.LENGTH_UNSET?"":Long.toString(spec.position+spec.length-1)));
                    // Do not forward authorization headers to a different origin, including DASH segments.
                    Map<String,String> sent=origin.equals(uri.getAuthority())?headers:Collections.emptyMap();
                    opened=LeviSources.open(uri.toString(),sent,fixed);
                    okhttp3.Response r=opened.getResponse();
                    if(r.code()==416&&spec.length==C.LENGTH_UNSET&&r.header("Content-Range","").equals("bytes */"+spec.position)){
                        in=new ByteArrayInputStream(new byte[0]);remain=0;
                    }else{
                        if(!r.isSuccessful()||r.body()==null)throw new IOException("Audio HTTP "+r.code());
                        long skip=r.code()==200?spec.position:0;
                        if(r.code()==206&&!r.header("Content-Range","").startsWith("bytes "+spec.position+"-"))
                            throw new IOException("Invalid audio range");
                        in=r.body().byteStream();
                        long len=r.body().contentLength();remain=spec.length!=C.LENGTH_UNSET?spec.length:len<0?C.LENGTH_UNSET:Math.max(0,len-skip);
                        byte[] buf=new byte[8192];
                        while(skip>0){int n=in.read(buf,0,(int)Math.min(skip,buf.length));if(n<0)throw new EOFException();skip-=n;}
                    }
                    uri=Uri.parse(opened.getUrl().toString());
                }
                started=true;transferStarted(spec);return remain;
            }catch(Exception e){close();throw e instanceof IOException?(IOException)e:new IOException("Extension media unavailable",e);}
        }
        @Override public int read(byte[] b,int offset,int length) throws IOException{
            if(length==0)return 0;if(remain==0||in==null)return C.RESULT_END_OF_INPUT;
            int n=in.read(b,offset,remain==C.LENGTH_UNSET?length:(int)Math.min(length,remain));
            if(n<0)return C.RESULT_END_OF_INPUT;if(remain!=C.LENGTH_UNSET)remain-=n;bytesTransferred(n);return n;
        }
        @Override public Uri getUri(){return uri;}
        @Override public Map<String,List<String>> getResponseHeaders(){return opened==null?Collections.emptyMap():opened.getResponse().headers().toMultimap();}
        @Override public void close() throws IOException{
            try{if(in!=null)in.close();}finally{in=null;if(opened!=null){opened.close();opened=null;}if(started){started=false;transferEnded();}}
        }
    }
}
