package com.reaaurelis.levimusic.bridge;

import java.util.Locale;
import java.util.regex.Matcher;
import java.util.regex.Pattern;

/** NetEase native absolute millisecond word timing. */
final class WordTimedYrc {
    private static final Pattern LINE=Pattern.compile("^\\[(\\d+),(\\d+)\\](.*)$");
    private static final Pattern WORD=Pattern.compile("\\((\\d+),(\\d+),\\d+\\)");
    private WordTimedYrc(){}
    private static String stamp(long ms,char open,char close){
        return String.format(Locale.ROOT,"%c%02d:%02d.%03d%c",open,ms/60000,(ms/1000)%60,ms%1000,close);
    }
    static String convert(String source,int duration){
        if(source==null||source.length()>500000)return "";
        StringBuilder out=new StringBuilder();long previous=-1;
        try{
            for(String row:source.split("\\r?\\n")){
                Matcher line=LINE.matcher(row.trim());if(!line.matches())continue;
                long start=Long.parseLong(line.group(1)),span=Long.parseLong(line.group(2));
                if(start<previous||start>36000000||span<=0||span>120000||duration>0&&start>duration+3000L)continue;
                String payload=line.group(3);
                Matcher word=WORD.matcher(payload);
                StringBuilder rich=new StringBuilder();long last=-1,lastEnd=-1;
                int from=-1;boolean valid=true;
                while(word.find()){
                    long at=Long.parseLong(word.group(1)),len=Long.parseLong(word.group(2));
                    if(at<start||at<last||len<=0||len>120000||at+len>start+span+1000){valid=false;break;}
                    if(from>=0)rich.append(payload,from,word.start());
                    else if(word.start()!=0){valid=false;break;}
                    rich.append(stamp(at,'<','>'));from=word.end();last=at;lastEnd=at+len;
                }
                if(!valid||from<0||from>=payload.length())continue;
                rich.append(payload.substring(from));
                if(rich.toString().replaceAll("<[^>]*>","").trim().isEmpty())continue;
                out.append(stamp(start,'[',']')).append(' ').append(rich).append(stamp(lastEnd,'<','>')).append('\n');
                previous=start;
            }
        }catch(RuntimeException ignored){return "";}
        return out.toString();
    }
}
