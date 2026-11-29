package app.myspoti.extensions

import java.io.File
import java.io.IOException
import java.net.URI
import java.util.concurrent.ConcurrentHashMap
import java.util.concurrent.atomic.AtomicReference
import kotlinx.serialization.json.Json

/**
 * Small host for the real Orpheon extension sandbox. The app grants only catalog-independent
 * audio, download, network, storage and settings actions, after explicit package confirmation.
 * No account tokens or Spotify session data are exposed to an extension.
 */
object LeviSources {
    private val supported=setOf("audio.source","download.source","network","network.any","storage","settings.page")
    private val runtime=ConcurrentHashMap<String,ExtensionRuntime>()
    private val media=ExtensionMediaHttp()
    private lateinit var root: File
    private val lock=Any()
    data class Pending(val bytes:ByteArray,val manifest:Manifest,val sha:String,val origin:String)
    data class Installed(val id:String,val name:String,val version:String,val enabled:Boolean,val manifest:Manifest)
    data class Resolved(val provider:String,val audio:AudioStream)
    data class Download(val provider:String,val file:DownloadFile)
    @JvmStatic fun init(dir:File){ synchronized(lock){ if(!::root.isInitialized){root=dir;root.mkdirs()} } }
    private fun ensure(){check(::root.isInitialized){"Extension manager not initialized"}}
    private fun ids():List<String>{
        ensure()
        return File(root,"order.txt").takeIf{it.isFile}?.readLines()?.filter{it.matches(Regex("[a-z][a-z0-9_]*(\\.[a-z0-9_]+)+"))}?.distinct().orEmpty()
    }
    private fun dir(id:String):File{
        require(id.matches(Regex("[a-z][a-z0-9_]*(\\.[a-z0-9_]+)+"))){"Invalid extension id"}
        return File(root,id)
    }
    private fun atomic(file:File,data:ByteArray){
        file.parentFile?.mkdirs()
        val tmp=File(file.parentFile,file.name+".tmp")
        tmp.writeBytes(data)
        java.nio.file.Files.move(tmp.toPath(),file.toPath(),java.nio.file.StandardCopyOption.REPLACE_EXISTING,java.nio.file.StandardCopyOption.ATOMIC_MOVE)
    }
    private fun writeOrder(order:List<String>)=atomic(File(root,"order.txt"),order.joinToString("\n").toByteArray())
    private fun enabled(id:String)=!File(dir(id),"disabled").exists()
    private fun pkg(id:String)=ExtensionPackage.read(File(dir(id),"extension.zip").readBytes())
    private fun fetch(url:String,limit:Int):ByteArray{
        val u=URI(url);require(u.scheme=="https"&&u.userInfo==null&&!u.host.isNullOrBlank()){"HTTPS source required"}
        media.open(url,timeoutMs=15000).use { o->
            if(!o.response.isSuccessful)throw IOException("Extension download HTTP "+o.response.code)
            val body=o.response.body?:throw IOException("No response")
            if(body.contentLength()>limit)throw IOException("File exceeds size limit")
            body.byteStream().use { input->
                val out=java.io.ByteArrayOutputStream();val buf=ByteArray(8192)
                while(true){val n=input.read(buf);if(n<0)break;if(out.size()+n>limit)throw IOException("File exceeds size limit");out.write(buf,0,n)}
                return out.toByteArray()
            }
        }
    }
    @JvmStatic fun index(url:String):Catalog=Catalog.parse(fetch(url,2*1024*1024).decodeToString())
    @JvmStatic fun discover():List<String>{
        val names=linkedSetOf<String>()
        for(topic in listOf("myspoti-extension","orpheon-extension")){
            val url="https://api.github.com/search/repositories?q=topic%3A$topic&sort=updated&per_page=50"
            val j=runCatching{Json.parseToJsonElement(fetch(url,2*1024*1024).decodeToString()) as kotlinx.serialization.json.JsonObject}.getOrNull()?:continue
            val items=j["items"] as? kotlinx.serialization.json.JsonArray?:continue
            for(item in items){val obj=item as? kotlinx.serialization.json.JsonObject?:continue;val slug=(obj["full_name"] as? kotlinx.serialization.json.JsonPrimitive)?.content?:continue;if(slug.matches(Regex("[A-Za-z0-9_.-]+/[A-Za-z0-9_.-]+")))names.add(slug)}
        }
        return names.toList()
    }
    @JvmStatic fun prepareEntry(indexUrl:String,entry:Catalog.Entry):Pending{
        require(entry.sha256.matches(Regex("[A-Fa-f0-9]{64}"))){"Repository must publish package SHA-256"}
        val p=prepare(Catalog.resolve(indexUrl,entry.url),entry.sha256)
        require(p.manifest.id==entry.id&&p.manifest.versionCode==entry.versionCode){"Index and package differ"}
        return p
    }
    @JvmStatic fun prepare(address:String,expected:String?):Pending{
        val u=URI(address.trim())
        require(u.scheme=="https"&&u.userInfo==null){"Use a trusted HTTPS URL"}
        val parts=u.path.trim('/').split('/')
        val bytes=if(u.host=="github.com"&&parts.size==2&&parts.all{it.matches(Regex("[A-Za-z0-9_.-]+"))}){
            val slug=parts.joinToString("/")
            try{fetch("https://github.com/$slug/releases/latest/download/extension.zip",ExtensionPackage.MAX_ZIP)}
            catch(e:IOException){Archive.toPackage(fetch("https://codeload.github.com/$slug/zip/HEAD",GitHub.MAX_ARCHIVE))}
        }else fetch(address,ExtensionPackage.MAX_ZIP)
        return inspect(bytes,expected,address)
    }
    @JvmStatic fun inspect(bytes:ByteArray,expected:String?,origin:String):Pending{
        val p=ExtensionPackage.read(bytes)
        if(!expected.isNullOrBlank())require(p.sha256.equals(expected,true)){"Package SHA-256 mismatch"}
        require(p.manifest.declares(Action.AUDIO_SOURCE)||p.manifest.declares(Action.DOWNLOAD_SOURCE)){"Not an audio or download source"}
        return Pending(bytes.copyOf(),p.manifest,p.sha256,origin)
    }
    @JvmStatic fun consent(p:Pending):String=buildString{
        append(p.manifest.name+" "+p.manifest.version+" — "+p.manifest.author+"\n\n")
        append(p.manifest.description+"\n\n")
        p.manifest.asks().forEach{a->append((if(a.critical)"CRITICAL " else "")+a.key+": "+a.why+"\n");if(a.hosts.isNotEmpty())append(a.hosts.joinToString(", ")+"\n")
            if(a.key !in supported)append("Not supported / not granted in LeviMusic\n")}
        append("\nSource: "+p.origin+"\nSHA-256: "+p.sha+"\n\nOnly install sources you trust and have permission to use. No Spotify credentials are shared.")
    }
    @JvmStatic fun install(p:Pending){ synchronized(lock){
        ensure()
        val verified=inspect(p.bytes,p.sha,p.origin)
        val id=verified.manifest.id
        require(ids().size<20||id in ids()){"Maximum 20 extensions"}
        val old=runCatching{pkg(id)}.getOrNull()
        if(old!=null)require(verified.manifest.versionCode>=old.manifest.versionCode){"Downgrades require removal first"}
        runtime.remove(id)?.close()
        atomic(File(dir(id),"extension.zip"),verified.bytes)
        atomic(File(dir(id),"origin.txt"),verified.origin.toByteArray())
        File(dir(id),"disabled").delete()
        writeOrder(listOf(id)+ids().filter{it!=id})
    } }
    @JvmStatic fun list():List<Installed> = synchronized(lock){ids().mapNotNull{id->runCatching{val p=pkg(id);Installed(id,p.manifest.name,p.manifest.version,enabled(id),p.manifest)}.getOrNull()}}
    @JvmStatic fun enable(id:String,on:Boolean){synchronized(lock){
        check(id in ids()); val f=File(dir(id),"disabled")
        if(on)f.delete() else {atomic(f,byteArrayOf(1));runtime.remove(id)?.close()}
    }}
    @JvmStatic fun moveFirst(id:String){synchronized(lock){check(id in ids());writeOrder(listOf(id)+ids().filter{it!=id})}}
    @JvmStatic fun remove(id:String){synchronized(lock){check(id in ids());runtime.remove(id)?.close();writeOrder(ids().filter{it!=id});stores.remove(id);dir(id).deleteRecursively()}}
    private fun settingFile(id:String,key:String):File{
        require(key.matches(Regex("[A-Za-z0-9_.-]{1,80}"))&&!key.contains("..")){"Invalid setting"}
        return File(dir(id),"settings/"+key)
    }
    @JvmStatic fun setting(id:String,key:String):String?=settingFile(id,key).takeIf{it.isFile}?.readText()
    @JvmStatic fun setSetting(id:String,key:String,json:String){synchronized(lock){
        require(pkg(id).manifest.settings.any{it.key==key}){"Unknown setting"}
        require(json.length<=16384);Json.parseToJsonElement(json)
        atomic(settingFile(id,key),json.toByteArray());runtime.remove(id)?.close()
    }}
    private class DiskStorage(private val file:File):Storage{
        private val values=ConcurrentHashMap<String,String>()
        init{runCatching{if(file.isFile)Json.parseToJsonElement(file.readText()).let{it as kotlinx.serialization.json.JsonObject}.forEach{(k,v)->values[k]=v.toString()}}}
        override fun get(key:String)=values[key]
        override fun size()=values.entries.sumOf{it.key.length+it.value.length}
        private fun persist(){val text=kotlinx.serialization.json.JsonObject(values.mapValues{Json.parseToJsonElement(it.value)}).toString();atomic(file,text.toByteArray())}
        @Synchronized override fun set(key:String,json:String){values[key]=json;persist()}
        @Synchronized override fun remove(key:String){values.remove(key);persist()}
    }
    private val host=object:Host{
        override fun log(extensionId:String,message:String){} // Do not log extension tokens or URLs.
        override fun storage(extensionId:String):Storage=stores.computeIfAbsent(extensionId){DiskStorage(File(dir(it),"storage.json"))}
        override fun setting(extensionId:String,key:String):String?=LeviSources.setting(extensionId,key)
        override fun userAgent(extensionId:String)="LeviMusic-Extension/1 ($extensionId)"
    }
    private val stores=ConcurrentHashMap<String,Storage>()
    private fun instance(id:String):ExtensionRuntime = synchronized(lock){
        require(id in ids()&&enabled(id)){"Extension disabled"}
        runtime[id]?.let{return it}
        val p=pkg(id)
        val grants=p.manifest.asks().map{it.key}.filter{it in supported}.toSet()
        val rt=ExtensionRuntime(p.manifest,p.script,host,grants)
        try{rt.start();runtime[id]=rt;rt}catch(e:Exception){rt.close();throw e}
    }
    @JvmStatic fun resolve(id:String,title:String,artist:String,album:String,duration:Long,cover:String?,isrc:String?):Resolved{
        val track=TrackInfo(id,if(id.isBlank()) "" else "spotify:track:$id",title,artist,artist.split(", ").filter{it.isNotBlank()},album,duration,isrc,cover)
        val input=AudioQuery.toJson(track,false)
        var reason="No enabled audio-source extension"
        for(p in list().filter{it.enabled&&it.manifest.declares(Action.AUDIO_SOURCE)}){
            try{
                val rt=instance(p.id)
                val raw=rt.call(Hook.AUDIO_SOURCE,input,15000)?:continue
                val outcome=Outcome.parse(Hook.AUDIO_SOURCE,raw)
                if(outcome!=null){reason=p.name+": "+outcome.key;continue}
                val audio=AudioStream.parse(raw)?:continue
                if(audio.url.isNotEmpty()) {val u=URI(audio.url);require(u.scheme=="https"&&!u.host.isNullOrBlank()&&!SpotifyHosts.isSpotify(u.host.lowercase())){"Only authorized HTTPS audio sources are supported"}}
                if(duration>0&&audio.durationMs!=null&&audio.durationMs>0&&kotlin.math.abs(audio.durationMs-duration)>maxOf(5000L,duration/30)) {reason=p.name+": duration mismatch";continue}
                return Resolved(p.name,audio.copy(providerId=p.id))
            }catch(e:Exception){reason=p.name+": source unavailable"}
        }
        throw IOException(reason)
    }
    @JvmStatic fun download(id:String,title:String,artist:String,album:String,duration:Long,cover:String?,isrc:String?):Download{
        val t=TrackInfo(id,if(id.isBlank()) "" else "spotify:track:$id",title,artist,artist.split(", ").filter{it.isNotBlank()},album,duration,isrc,cover)
        var reason="No enabled download-source extension"
        for(p in list().filter{it.enabled&&it.manifest.declares(Action.DOWNLOAD_SOURCE)}){
            try{
                val raw=instance(p.id).call(Hook.DOWNLOAD_SOURCE,DownloadQuery.toJson(t,"cd"),30000)?:continue
                val outcome=Outcome.parse(Hook.DOWNLOAD_SOURCE,raw)
                if(outcome!=null){reason=p.name+": "+outcome.key;continue}
                val file=DownloadFile.parseList(raw).firstOrNull{it.url?.startsWith("https://")==true&&it.manifest==null}?:continue
                return Download(p.name,file)
            }catch(e:Exception){reason=p.name+": download unavailable"}
        }
        throw IOException(reason)
    }
    @JvmStatic fun open(url:String,headers:Map<String,String>,fixed:Map<String,String>):ExtensionMediaHttp.Opened{
        val uri=URI(url)
        require(uri.scheme=="https"&&uri.userInfo==null&&!uri.host.isNullOrBlank()){"Only public HTTPS media is supported"}
        require(!SpotifyHosts.isSpotify(uri.host.lowercase())){"Spotify protected media is not an extension source"}
        return media.open(url,headers=headers,fixed=fixed,timeoutMs=15000)
    }
}
