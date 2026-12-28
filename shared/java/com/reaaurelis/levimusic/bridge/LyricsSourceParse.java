package com.reaaurelis.levimusic.bridge;

import java.util.ArrayList;
import java.util.List;
import java.util.Locale;

/** Beta22 lyrics-source parsers with no Android dependencies, so the
 *  host smoke tests compile them standalone like the TTML/QRC parsers:
 *  LRCLIB Lyricsfile YAML (word timing) and plain-lyrics tier timing. */
public final class LyricsSourceParse {
    private LyricsSourceParse(){}
    private static String mark(long ms,char open,char close){
        return String.format(Locale.ROOT,"%c%02d:%02d.%03d%c",open,ms/60000,(ms/1000)%60,ms%1000,close);
    }
// Plain lyrics on evenly estimated timestamps (labelled plain in
// diagnostics; never cached or scored as synced).
public static String plainToLrc(String plain,int duration){
    if(plain==null)return "";
    java.util.List<String> lines=new ArrayList<>();
    for(String row:plain.split("\\r?\\n")){
        String text=row.trim();
        if(!text.isEmpty()&&!text.matches("\\[[^]]*\\]"))lines.add(text);
    }
    if(lines.size()<3)return "";
    long span=duration>20000?duration-10000L:lines.size()*3000L;
    StringBuilder out=new StringBuilder();
    for(int i=0;i<lines.size();i++){
        long at=5000L+span*i/Math.max(1,lines.size()-1);
        out.append(mark(at,'[',']')).append(' ').append(lines.get(i)).append('\n');
    }
    return out.toString();
}
private static String yamlScalar(String value){
    value=value.trim();
    if(value.length()>=2&&value.startsWith("'")&&value.endsWith("'"))
        return value.substring(1,value.length()-1).replace("''","'");
    if(value.length()>=2&&value.startsWith("\"")&&value.endsWith("\""))
        return value.substring(1,value.length()-1)
            .replace("\\\\","\\u0001").replace("\\\"","\"")
            .replace("\\n"," ").replace("\u0001","\\");
    return value;
}
// Beta22: LRCLIB Lyricsfile YAML subset (lines[].words, start_ms /
// end_ms) -> enhanced LRC, so hasWordSync records keep word timing
// instead of degrading to line-synced LRC. Block and flow word
// entries; anything unparseable returns "" and syncedLyrics is used.
public static String lyricsfile(String yaml){
    if(yaml==null||yaml.length()>500000||!yaml.contains("lines:"))return "";
    try{
        StringBuilder out=new StringBuilder();
        boolean inLines=false,inWords=false;
        long lineStart=-1,lineEnd=-1,wordStart=-1,wordEnd=-1,lastLine=-1;
        String lineText="",wordText="";
        java.util.List<long[]> wordTimes=new ArrayList<>();
        java.util.List<String> wordTexts=new ArrayList<>();
        // Flush helpers are inlined via arrays for the line state.
        for(String rawRow:yaml.split("\\r?\\n")){
            String row=rawRow.replace("\t","  ");
            String trimmed=row.trim();
            if(trimmed.equals("lines:")){inLines=true;continue;}
            if(!inLines)continue;
            if(trimmed.equals("plain:")||trimmed.startsWith("plain: |"))break;
            java.util.regex.Matcher flow=java.util.regex.Pattern.compile(
                "^-\\s*\\{\\s*text:\\s*('(?:[^']|'')*'|\"[^\"]*\"|[^,}]+),\\s*start_ms:\\s*(\\d+)(?:,\\s*end_ms:\\s*(\\d+))?").matcher(trimmed);
            if(flow.find()){
                if(!wordText.isEmpty()&&wordStart>=0){
                    wordTexts.add(wordText);wordTimes.add(new long[]{wordStart,wordEnd});
                    wordText="";wordStart=-1;wordEnd=-1;
                }
                wordTexts.add(yamlScalar(flow.group(1)));
                wordTimes.add(new long[]{Long.parseLong(flow.group(2)),
                    flow.group(3)==null?-1:Long.parseLong(flow.group(3))});
                continue;
            }
            boolean dash=trimmed.startsWith("- ");
            String body=dash?trimmed.substring(2).trim():trimmed;
            int indent=row.length()-row.replaceFirst("^ +","").length();
            if(dash&&body.startsWith("text:")&&indent<=4){
                if(!wordText.isEmpty()&&wordStart>=0){
                    wordTexts.add(wordText);wordTimes.add(new long[]{wordStart,wordEnd});
                    wordText="";wordStart=-1;wordEnd=-1;
                }
                // New line entry: flush the previous one.
                if(lineStart>=0&&!lineText.isEmpty()&&lineStart>=lastLine){
                    lastLine=lineStart;
                    out.append(mark(lineStart,'[',']')).append(' ');
                    if(wordTexts.isEmpty())out.append(lineText);
                    else{
                        long lastEnd=-1;
                        for(int i=0;i<wordTexts.size();i++){
                            long at=wordTimes.get(i)[0];
                            if(lastEnd>0&&lastEnd<at)out.append(mark(lastEnd,'<','>'));
                            out.append(mark(at,'<','>')).append(wordTexts.get(i));
                            lastEnd=wordTimes.get(i)[1];
                        }
                        if(lastEnd>0)out.append(mark(lastEnd,'<','>'));
                    }
                    out.append('\n');
                }
                lineText=yamlScalar(body.substring(5));lineStart=-1;lineEnd=-1;
                inWords=false;wordTexts.clear();wordTimes.clear();
                wordText="";wordStart=-1;wordEnd=-1;
            }else if(dash&&body.startsWith("text:")){
                if(!wordText.isEmpty()&&wordStart>=0){
                    wordTexts.add(wordText);wordTimes.add(new long[]{wordStart,wordEnd});
                }
                wordText=yamlScalar(body.substring(5));wordStart=-1;wordEnd=-1;
            }else if(body.equals("words:")){inWords=true;}
            else if(body.startsWith("start_ms:")){
                long value=Long.parseLong(body.substring(9).trim());
                if(inWords)wordStart=value;else lineStart=value;
            }else if(body.startsWith("end_ms:")){
                long value=Long.parseLong(body.substring(7).trim());
                if(inWords)wordEnd=value;else lineEnd=value;
            }
        }
        if(!wordText.isEmpty()&&wordStart>=0){
            wordTexts.add(wordText);wordTimes.add(new long[]{wordStart,wordEnd});
        }
        if(lineStart>=0&&!lineText.isEmpty()&&lineStart>=lastLine){
            out.append(mark(lineStart,'[',']')).append(' ');
            if(wordTexts.isEmpty())out.append(lineText);
            else{
                long lastEnd=-1;
                for(int i=0;i<wordTexts.size();i++){
                    long at=wordTimes.get(i)[0];
                    if(lastEnd>0&&lastEnd<at)out.append(mark(lastEnd,'<','>'));
                    out.append(mark(at,'<','>')).append(wordTexts.get(i));
                    lastEnd=wordTimes.get(i)[1];
                }
                if(lastEnd>0)out.append(mark(lastEnd,'<','>'));
            }
            out.append('\n');
        }
        return out.toString();
    }catch(Exception ignored){return "";}
}
}
