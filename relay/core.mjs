// Standalone Node.js relay for automatic, verified world discovery.
// A trusted identity issuer must mint a short-lived ticket from verified
// multiplayer membership. The relay never accepts client-chosen world IDs.
import {createHmac,timingSafeEqual} from 'node:crypto';
const id = v => typeof v==='string' && /^[A-Za-z0-9_-]{1,128}$/.test(v);
const ttl=3500, maxPeers=512, maxSeen=64;
export function verifyTicket(secret, token, now=Date.now()){
  if(typeof token!=='string'||token.length>2048||secret.length<32)return null;
  const parts=token.split('.');
  if(parts.length!==2||!parts.every(x=>/^[A-Za-z0-9_-]+$/.test(x)))return null;
  try{
    const mac=createHmac('sha256',secret).update(parts[0]).digest();
    const actual=Buffer.from(parts[1],'base64url');
    if(actual.length!==mac.length||!timingSafeEqual(actual,mac))return null;
    const p=JSON.parse(Buffer.from(parts[0],'base64url').toString('utf8'));
    if(!p||!id(p.peer)||!id(p.room)||!Number.isSafeInteger(p.exp)||
       p.exp<=now||p.exp-now>120000)return null;
    return {peer:p.peer,room:p.room,exp:p.exp};
  }catch{return null}
}
export function decodeFrame(encoded){
  if(typeof encoded!=='string'||encoded.length>564||!/^[A-Za-z0-9+/]+={0,2}$/.test(encoded))return null;
  try{
    const b=Buffer.from(encoded,'base64');
    if(b.toString('base64')!==encoded||b.length<37||b.length>421||
       b.readUInt32BE(0)!==0x4c595001)return null;
    const sequence=b.readBigUInt64BE(4),playback=b[12],radius=b[13];
    const position=b.readUInt32BE(14),duration=b.readUInt32BE(18);
    const xyz=[b.readFloatBE(22),b.readFloatBE(26),b.readFloatBE(30)];
    let at=34;
    function readId(allowEmpty=false){
      if(at>=b.length)throw Error('length');
      const n=b[at++];if(n>128||at+n>b.length)throw Error('bounds');
      const raw=b.subarray(at,at+n);at+=n;
      if(raw.some(v=>v>127))throw Error('ascii');
      const s=raw.toString('ascii');
      if(!(allowEmpty&&s==='')&&!id(s))throw Error('id');return s;
    }
    const peer=readId(),room=readId(),track=readId(playback===2);
    if(at!==b.length||sequence===0n||playback>2||radius<8||radius>128||
      duration>86400000||position>duration||!xyz.every(Number.isFinite)||
      Math.abs(xyz[0])>3e7||Math.abs(xyz[2])>3e7||Math.abs(xyz[1])>4096)return null;
    return {sequence,peer,room,track,playback,encoded};
  }catch{return null}
}
export class Relay {
  #peers=new Map();
  constructor(secret){if(!Buffer.isBuffer(secret)||secret.length<32)throw Error('relay secret missing');this.secret=secret;}
  prune(now){
    for(const [key,p] of this.#peers)if(p.exp<=now||now-p.stamp>ttl||now<p.stamp)this.#peers.delete(key);
  }
  poll(token,body,now=Date.now()){
    const auth=verifyTicket(this.secret,token,now);
    if(!auth)return {status:401};
    if(!body||typeof body!=='object'||Array.isArray(body)||
      !Array.isArray(body.seen)||body.seen.length>maxSeen||
      !body.seen.every(id)||!(body.frame===null||typeof body.frame==='string'))return {status:400};
    const frame=body.frame===null?null:decodeFrame(body.frame);
    if(body.frame!==null&&(!frame||frame.peer!==auth.peer||frame.room!==auth.room))return {status:400};
    this.prune(now);
    const key=auth.room+':'+auth.peer;
    const old=this.#peers.get(key);
    if(old&&now-old.stamp<250)return {status:429};
    if(!old&&this.#peers.size>=maxPeers)return {status:503};
    if(frame&&old&&frame.sequence<=old.sequence)return {status:409};
    const seen=new Set(body.seen);seen.delete(auth.peer);
    this.#peers.set(key,{...auth,stamp:now,seen,frame,sequence:frame?.sequence??old?.sequence??0n});
    const frames=[];
    for(const peer of seen){
      const other=this.#peers.get(auth.room+':'+peer);
      if(other?.seen.has(auth.peer)&&other.frame&&other.frame.playback!==2)
        frames.push(other.frame.encoded);
    }
    return {status:200,frames};
  }
}
