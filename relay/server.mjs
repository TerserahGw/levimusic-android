// Deploy behind an HTTPS reverse proxy; binds localhost by default.
import {createServer} from 'node:http';
import {Relay} from './core.mjs';
const raw=process.env.LYRA_RELAY_SECRET;
if(!raw||!/^[a-fA-F0-9]{64,128}$/.test(raw)||raw.length%2)throw Error('Configure LYRA_RELAY_SECRET (32+ random bytes, hex)');
const relay=new Relay(Buffer.from(raw,'hex'));
const port=Number(process.env.PORT||8080),host=process.env.HOST||'127.0.0.1';
if(!Number.isInteger(port)||port<1||port>65535)throw Error('Invalid PORT');
const reply=(res,status,body={})=>{
  res.writeHead(status,{'Content-Type':'application/json','Cache-Control':'no-store','X-Content-Type-Options':'nosniff'});
  res.end(JSON.stringify(body));
};
const server=createServer(async(req,res)=>{
  if(req.method==='GET'&&req.url==='/health')return reply(res,200,{ok:true});
  if(req.method!=='POST'||req.url!=='/v1/poll')return reply(res,404);
  const authorization=req.headers.authorization;
  if(typeof authorization!=='string'||!authorization.startsWith('Bearer '))return reply(res,401);
  if(!/^application\/json(?:\s*;.*)?$/i.test(req.headers['content-type']||''))return reply(res,415);
  try{
    let size=0;const chunks=[];
    for await(const chunk of req){
      size+=chunk.length;
      if(size>12288){reply(res,413);req.destroy();return;}
      chunks.push(chunk);
    }
    const body=JSON.parse(Buffer.concat(chunks).toString('utf8'));
    const result=relay.poll(authorization.slice(7),body);
    return reply(res,result.status,result.status===200?{frames:result.frames}:{});
  }catch{if(!res.headersSent)reply(res,400);}
});
server.requestTimeout=5000;
server.headersTimeout=5000;
server.maxConnections=256;
server.listen(port,host,()=>console.log('Lyra relay listening',host,port));
