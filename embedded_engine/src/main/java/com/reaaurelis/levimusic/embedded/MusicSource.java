package com.reaaurelis.levimusic.embedded;
import org.json.JSONObject;

/** Provider boundary intended for future extension adapters. */
interface MusicSource {
    String name();
    InnerTubeCatalog.Page search(String query,String continuation)throws Exception;
    InnerTubeCatalog.Page radio(String seed)throws Exception;
}
final class InnerTubeSource implements MusicSource {
    private final InnerTubeClient client;
    InnerTubeSource(InnerTubeClient client){this.client=client;}
    public String name(){return "ytmusic";}
    public InnerTubeCatalog.Page search(String query,String continuation)throws Exception{
        JSONObject body=new JSONObject().put("query",query)
            .put("params","EgWKAQIIAWoKEAkQChAFEAMQBA%3D%3D");
        return InnerTubeCatalog.parse(client.request("search",body,continuation));
    }
    public InnerTubeCatalog.Page radio(String seed)throws Exception{
        if(!seed.matches("[A-Za-z0-9_-]{11}"))throw new IllegalArgumentException("Invalid seed");
        return InnerTubeCatalog.parse(client.request("next",new JSONObject().put("videoId",seed).put("playlistId","RDAMVM"+seed).put("isAudioOnly",true),null));
    }
}
