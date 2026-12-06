package com.reaaurelis.levimusic.embedded;
import org.json.*;
import java.util.Locale;
import java.util.Set;
/** Loop-free, bounded metadata script interpreter. No eval, Java reflection, filesystem or network access. */
final class CatalogScript {
    private static final Set<String> OPS=Set.of("trim","replace","prefix","suffix","lowercase","dropIfEmpty","dropIfContains");
    private CatalogScript(){}
    static boolean valid(JSONObject spec){
        if(!spec.has("script"))return true;
        JSONArray code=spec.optJSONArray("script");
        if(code==null||code.length()>12)return false;
        for(int i=0;i<code.length();i++){
            JSONObject op=code.optJSONObject(i);if(op==null)return false;
            String name=op.optString("op"),field=op.optString("field");
            if(!OPS.contains(name)||!(field.equals("title")||field.equals("artist")))return false;
            String value=op.optString("value"),from=op.optString("from"),to=op.optString("to");
            if(value.length()>80||from.length()>80||to.length()>80)return false;
            if(name.equals("replace")&&from.isEmpty()||name.equals("dropIfContains")&&value.isEmpty())return false;
        }
        return true;
    }
    static boolean run(JSONObject spec,JSONObject row)throws JSONException{
        if(!valid(spec))return false;
        JSONArray code=spec.optJSONArray("script");if(code==null)return true;
        for(int i=0;i<code.length();i++){
            JSONObject instruction=code.getJSONObject(i);
            String op=instruction.optString("op"),field=instruction.optString("field"),s=row.optString(field),value=instruction.optString("value");
            if(s.length()>400)return false;
            switch(op){
                case "trim":s=s.trim();break;
                case "replace":s=s.replace(instruction.optString("from"),instruction.optString("to"));break;
                case "prefix":s=value+s;break;
                case "suffix":s=s+value;break;
                case "lowercase":s=s.toLowerCase(Locale.ROOT);break;
                case "dropIfEmpty":if(s.trim().isEmpty())return false;break;
                case "dropIfContains":if(s.contains(value))return false;break;
                default:return false;
            }
            if(s.length()>(field.equals("title")?400:350))return false;
            row.put(field,s);
        }
        return !row.optString("title").trim().isEmpty();
    }
}
