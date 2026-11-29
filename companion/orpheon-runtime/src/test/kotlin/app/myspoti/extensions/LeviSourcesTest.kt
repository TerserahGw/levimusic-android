package app.myspoti.extensions

import org.junit.Test
import org.junit.Assert.*
import java.io.ByteArrayOutputStream
import java.util.zip.ZipOutputStream
import java.util.zip.ZipEntry
import java.nio.file.Files

class LeviSourcesTest {
    @Test fun installResolvePriorityAndRemove(){
        val root=Files.createTempDirectory("levi-extensions-test").toFile()
        LeviSources.init(root)
        fun packageBytes(id:String,script:String):ByteArray{
            val manifest="""{"id":"$id","name":"Demo source","version":"1.0.0","author":"LeviMusic test","actions":[{"name":"audio.source","why":"Return fixture audio metadata for tests"},{"name":"download.source","why":"Return fixture download metadata for tests"}]}"""
            val out=ByteArrayOutputStream()
            ZipOutputStream(out).use{z->
                for((name,value) in mapOf("manifest.json" to manifest,"main.js" to script)){
                    z.putNextEntry(ZipEntry(name));z.write(value.toByteArray());z.closeEntry()
                }
            }
            return out.toByteArray()
        }
        val script="""myspoti.provide('audio-source', function(t) {
          if(t.id !== '3n3Ppam7vgaVa1iaRUc9Lp' || t.title !== 'Demo') return null;
          return {url:'https://example.com/demo.flac',mimeType:'audio/flac',durationMs:1000,codec:'flac'};
        });
        myspoti.provide('download-source',function(t){return {url:'https://example.com/demo.flac',format:'flac'};});"""
        val first=LeviSources.inspect(packageBytes("test.levi.first",script),null,"test")
        assertTrue(LeviSources.consent(first).contains("audio.source"))
        LeviSources.install(first)
        val second=LeviSources.inspect(packageBytes("test.levi.second","myspoti.provide('audio-source',function(){return null;});"),null,"test")
        LeviSources.install(second)
        assertEquals("test.levi.second",LeviSources.list().first().id)
        val found=LeviSources.resolve("3n3Ppam7vgaVa1iaRUc9Lp","Demo","Artist","Album",1000,null,null)
        assertEquals("https://example.com/demo.flac",found.audio.url)
        assertEquals("test.levi.first",found.audio.providerId)
        val file=LeviSources.download("3n3Ppam7vgaVa1iaRUc9Lp","Demo","Artist","Album",1000,null,null)
        assertEquals("flac",file.file.format)
        LeviSources.moveFirst("test.levi.first")
        assertEquals("test.levi.first",LeviSources.list().first().id)
        LeviSources.enable("test.levi.first",false)
        assertFalse(LeviSources.list().first().enabled)
        assertTrue(runCatching{LeviSources.resolve("3n3Ppam7vgaVa1iaRUc9Lp","Demo","Artist","Album",1000,null,null)}.isFailure)
        assertTrue(runCatching{LeviSources.inspect(first.bytes,"0".repeat(64),"test")}.isFailure)
        assertTrue(runCatching{LeviSources.open("https://127.0.0.1/private",emptyMap(),emptyMap())}.isFailure)
        LeviSources.remove("test.levi.first");LeviSources.remove("test.levi.second")
        assertTrue(LeviSources.list().isEmpty())
        root.deleteRecursively()
    }
}
