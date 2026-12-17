package com.reaaurelis.levimusic.embedded;
import java.util.*;
/** Keep bounded fallbacks and reject only clearly expired signed HTTPS URLs. */
final class StreamCandidatePolicy {
    private StreamCandidatePolicy(){}
    static boolean fresh(String url,long nowMs){
        if(url==null||!url.startsWith("https://")||url.length()>16000)return false;
        int q=url.indexOf('?');if(q<0)return true;
        int end=url.indexOf('#',q);if(end<0)end=url.length();
        for(String part:url.substring(q+1,end).split("&")){
            if(!part.startsWith("expire="))continue;
            try{
                long expires=Long.parseLong(part.substring(7));
                // Wall clock being unset must not invalidate an otherwise playable URL.
                if(expires>0&&nowMs>=1_500_000_000_000L&&expires<=nowMs/1000L+15L)return false;
            }catch(NumberFormatException ignored){}
        }
        return true;
    }
    static final class Candidate{
        final String url,format;final int rank,score;
        Candidate(String url,String format,int rank,int score){this.url=url;this.format=format==null?"":format;this.rank=rank;this.score=score;}
    }
    static List<String> select(List<Candidate> source,long nowMs){
        List<Candidate> sorted=new ArrayList<>();
        for(Candidate c:source)if(c!=null&&fresh(c.url,nowMs))sorted.add(c);
        sorted.sort((a,b)->{int r=Integer.compare(b.rank,a.rank);return r!=0?r:Integer.compare(b.score,a.score);});
        List<String> out=new ArrayList<>(3);Set<String> seen=new HashSet<>();
        if(sorted.isEmpty())return out;
        Candidate top=sorted.get(0);out.add(top.url);seen.add(top.url);
        // Prefer a genuinely different codec/container within the same title language.
        for(Candidate c:sorted)if(c.rank==top.rank&&!c.format.isEmpty()&&!c.format.equals(top.format)&&seen.add(c.url)){out.add(c.url);break;}
        for(Candidate c:sorted){
            if(out.size()>=3)break;
            if(seen.add(c.url))out.add(c.url);
        }
        return out;
    }
}
