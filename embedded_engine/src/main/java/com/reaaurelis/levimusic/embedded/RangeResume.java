package com.reaaurelis.levimusic.embedded;

/** Pure byte-range resume decisions for offline downloads; no I/O, unit-smokeable.
 *
 * Given the HTTP status of a (possibly ranged) GET, the size of the existing
 * .part file (offset), the Content-Range header, the body Content-Length and
 * the total recorded when the .part was started, decide what to do with the
 * response body:
 *  FRESH    - truncate .part, write this body from byte 0 (200, or 206 at 0)
 *  APPEND   - append this body at offset (validated 206)
 *  REFETCH  - discard this body, delete .part, retry once without Range
 *  COMPLETE - .part already holds the whole file (416 with matching total)
 *  FAIL     - unusable response; keep .part for a later resume
 * total is the full file size when known, else -1.
 */
final class RangeResume {
    enum Action { FRESH, APPEND, REFETCH, COMPLETE, FAIL }
    static final class Decision {
        final Action action; final long total;
        Decision(Action a,long t){action=a;total=t;}
    }
    private RangeResume(){}

    /** Parses "bytes start-end/total" or the star form used with 416.
     * Returns {start,end,total} with -1 for absent parts, or null if malformed. */
    static long[] parseContentRange(String header){
        if(header==null)return null;
        String h=header.trim();
        if(h.length()<6||!h.substring(0,5).equalsIgnoreCase("bytes"))return null;
        h=h.substring(5).trim();
        int slash=h.indexOf('/');
        if(slash<0)return null;
        String range=h.substring(0,slash).trim(),totalPart=h.substring(slash+1).trim();
        long total;
        if(totalPart.equals("*"))total=-1;
        else{try{total=Long.parseLong(totalPart);}catch(NumberFormatException e){return null;}if(total<0)return null;}
        if(range.equals("*"))return new long[]{-1,-1,total};
        int dash=range.indexOf('-');
        if(dash<=0)return null;
        try{
            long start=Long.parseLong(range.substring(0,dash).trim());
            long end=Long.parseLong(range.substring(dash+1).trim());
            if(start<0||end<start)return null;
            if(total>=0&&end>=total)return null;
            return new long[]{start,end,total};
        }catch(NumberFormatException e){return null;}
    }

    static Decision decide(int status,long offset,String contentRange,long contentLength,long recordedTotal){
        if(offset<0)offset=0;
        if(status==200){
            // Range ignored (or never sent): this body is the whole file.
            return new Decision(Action.FRESH,contentLength);
        }
        if(status==416){
            long[] cr=parseContentRange(contentRange);
            long total=cr==null?-1:cr[2];
            if(offset>0&&total==offset&&(recordedTotal<=0||recordedTotal==total))
                return new Decision(Action.COMPLETE,total);
            return new Decision(Action.REFETCH,total);
        }
        if(status!=206)return new Decision(Action.FAIL,-1);
        long[] cr=parseContentRange(contentRange);
        if(offset==0){
            if(cr!=null&&cr[0]!=0)return new Decision(Action.REFETCH,-1);
            long total=cr!=null&&cr[2]>=0?cr[2]:contentLength;
            return new Decision(Action.FRESH,total);
        }
        // Appending is only safe with a Content-Range proving the segment
        // starts exactly where the .part ends.
        if(cr==null||cr[0]!=offset)return new Decision(Action.REFETCH,-1);
        long total=cr[2]>=0?cr[2]:(contentLength>=0?contentLength+offset:-1);
        if(total>0&&offset>=total)return new Decision(Action.REFETCH,total);
        // A different total than the .part was started with means a different
        // encode/format candidate; appending would corrupt the file.
        if(recordedTotal>0&&total>0&&total!=recordedTotal)return new Decision(Action.REFETCH,total);
        if(contentLength>=0&&contentLength!=cr[1]-cr[0]+1)return new Decision(Action.REFETCH,total);
        return new Decision(Action.APPEND,total);
    }
}
