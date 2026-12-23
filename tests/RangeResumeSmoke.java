package com.reaaurelis.levimusic.embedded;
import com.reaaurelis.levimusic.embedded.RangeResume.Action;
import com.reaaurelis.levimusic.embedded.RangeResume.Decision;
public final class RangeResumeSmoke {
 static void expect(Action action,long total,Decision d,String label){
  if(d.action!=action||d.total!=total)
   throw new AssertionError(label+": expected "+action+"/"+total+" got "+d.action+"/"+d.total);
 }
 public static void main(String[] args){
  // Fresh download, no partial.
  expect(Action.FRESH,1000,RangeResume.decide(200,0,null,1000,0),"fresh 200");
  expect(Action.FRESH,-1,RangeResume.decide(200,0,null,-1,0),"fresh chunked");
  expect(Action.FRESH,1000,RangeResume.decide(206,0,"bytes 0-999/1000",1000,0),"206 at zero");
  expect(Action.REFETCH,-1,RangeResume.decide(206,0,"bytes 5-999/1000",995,0),"206 nonzero at zero");
  // Resume: server honors Range.
  expect(Action.APPEND,1000,RangeResume.decide(206,400,"bytes 400-999/1000",600,1000),"append");
  expect(Action.APPEND,1000,RangeResume.decide(206,400,"bytes 400-999/*",600,0),"append unknown total");
  expect(Action.APPEND,-1,RangeResume.decide(206,400,"bytes 400-999/*",-1,0),"append chunked");
  // Resume: server ignores Range and sends the whole file.
  expect(Action.FRESH,1000,RangeResume.decide(200,400,null,1000,1000),"range ignored");
  // Resume: wrong segment start, missing/malformed Content-Range.
  expect(Action.REFETCH,-1,RangeResume.decide(206,400,"bytes 0-999/1000",1000,1000),"wrong start");
  expect(Action.REFETCH,-1,RangeResume.decide(206,400,null,600,1000),"missing content-range");
  expect(Action.REFETCH,-1,RangeResume.decide(206,400,"bytes */1000",600,1000),"star range on 206");
  expect(Action.REFETCH,-1,RangeResume.decide(206,400,"nonsense",600,1000),"malformed content-range");
  // Different encode candidate (total changed) must not append.
  expect(Action.REFETCH,1200,RangeResume.decide(206,400,"bytes 400-1199/1200",800,1000),"total mismatch");
  // Segment length disagreeing with Content-Length.
  expect(Action.REFETCH,1000,RangeResume.decide(206,400,"bytes 400-999/1000",500,1000),"length mismatch");
  // Offset already at/past total on a 206.
  expect(Action.REFETCH,-1,RangeResume.decide(206,1000,"bytes 1000-1000/1000",1,1000),"offset at total, invalid range");
  // 416: partial already complete vs. oversized/stale partial.
  expect(Action.COMPLETE,1000,RangeResume.decide(416,1000,"bytes */1000",-1,1000),"416 complete");
  expect(Action.COMPLETE,1000,RangeResume.decide(416,1000,"bytes */1000",-1,0),"416 complete no sidecar");
  expect(Action.REFETCH,1000,RangeResume.decide(416,1200,"bytes */1000",-1,1000),"416 oversized");
  expect(Action.REFETCH,1000,RangeResume.decide(416,400,"bytes */1000",-1,1000),"416 short");
  expect(Action.REFETCH,1000,RangeResume.decide(416,1000,"bytes */1000",-1,900),"416 sidecar mismatch");
  expect(Action.REFETCH,-1,RangeResume.decide(416,400,null,-1,0),"416 no header");
  // Errors keep the partial for a later resume.
  expect(Action.FAIL,-1,RangeResume.decide(403,400,null,-1,1000),"403");
  expect(Action.FAIL,-1,RangeResume.decide(500,0,null,-1,0),"500");
  expect(Action.FAIL,-1,RangeResume.decide(204,0,null,0,0),"204");
  // Parser edges.
  long[] cr=RangeResume.parseContentRange("Bytes 10-19/100");
  if(cr==null||cr[0]!=10||cr[1]!=19||cr[2]!=100)throw new AssertionError("parse case/space");
  if(RangeResume.parseContentRange("bytes 19-10/100")!=null)throw new AssertionError("parse reversed");
  if(RangeResume.parseContentRange("bytes 0-100/100")!=null)throw new AssertionError("parse end past total");
  if(RangeResume.parseContentRange(null)!=null)throw new AssertionError("parse null");
  System.out.println("RangeResumeSmoke OK");
 }
}
