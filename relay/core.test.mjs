import test from 'node:test';
import assert from 'node:assert/strict';
import {createHmac} from 'node:crypto';
import {Relay,decodeFrame,verifyTicket} from './core.mjs';
const secret=Buffer.alloc(32,7), t=100000;
function ticket(peer,room='world_overworld',exp=t+60000){
  const p=Buffer.from(JSON.stringify({peer,room,exp})).toString('base64url');
  return p+'.'+createHmac('sha256',secret).update(p).digest('base64url');
}
function frame(peer,room='world_overworld',seq=1n,playback=1){
  const b=Buffer.alloc(34);b.writeUInt32BE(0x4c595001);b.writeBigUInt64BE(seq,4);
  b[12]=playback;b[13]=32;b.writeUInt32BE(1000,14);b.writeUInt32BE(90000,18);
  b.writeFloatBE(2,22);b.writeFloatBE(64,26);b.writeFloatBE(3,30);
  return Buffer.concat([b,...[peer,room,'song_1'].flatMap(s=>[Buffer.from([s.length]),Buffer.from(s)])]).toString('base64');
}
test('ticket validation and malformed data',()=>{
  assert.equal(verifyTicket(secret,ticket('a'),t).peer,'a');
  assert.equal(verifyTicket(secret,ticket('a','world',t-1),t),null);
  assert.equal(verifyTicket(secret,ticket('a')+'x',t),null);
  assert.equal(decodeFrame(frame('a')).peer,'a');
  assert.equal(decodeFrame('AAAA'),null);
  assert.equal(decodeFrame(frame('a')+'!'),null);
});
test('automatic mutual discovery, isolation, replay, expiry',()=>{
  const r=new Relay(secret),a=ticket('a'),b=ticket('b'),other=ticket('c','other_world');
  const fa=frame('a');
  assert.deepEqual(r.poll(a,{seen:['b','c'],frame:fa},t),{status:200,frames:[]});
  assert.deepEqual(r.poll(other,{seen:['a'],frame:null},t),{status:200,frames:[]});
  assert.deepEqual(r.poll(b,{seen:[],frame:null},t),{status:200,frames:[]});
  assert.deepEqual(r.poll(b,{seen:['a'],frame:null},t+250),{status:200,frames:[fa]});
  assert.equal(r.poll(a,{seen:['b'],frame:fa},t+250).status,409);
  assert.equal(r.poll(b,{seen:['a'],frame:frame('a')},t+500).status,400);
  assert.deepEqual(r.poll(b,{seen:['a'],frame:null},t+4000),{status:200,frames:[]});
});
test('rate limits, opt out and stopped frames',()=>{
  const r=new Relay(secret),a=ticket('a'),b=ticket('b');
  assert.equal(r.poll(a,{seen:['b'],frame:frame('a')},t).status,200);
  assert.equal(r.poll(a,{seen:['b'],frame:null},t+100).status,429);
  assert.equal(r.poll(a,{seen:['b'],frame:frame('a','world_overworld',2n,2)},t+250).status,200);
  assert.deepEqual(r.poll(b,{seen:['a'],frame:null},t+250),{status:200,frames:[]});
  assert.equal(r.poll(a,{seen:[],frame:null},t+500).status,200);
  assert.deepEqual(r.poll(b,{seen:['a'],frame:null},t+500),{status:200,frames:[]});
});
