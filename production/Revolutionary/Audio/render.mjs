// Revolutionary | starter Foley bank. No external audio inputs.
import fs from 'node:fs';
import path from 'node:path';
import {createHash} from 'node:crypto';
const root=path.resolve(process.argv[2]||'render'), SR=48000, pi=Math.PI, tau=2*pi;
const {sin,exp,cos,sqrt,pow,abs,log10,min,max,round}=Math;
fs.mkdirSync(path.join(root,'Waves'),{recursive:true});
let state=1776;
function rand(){state=(Math.imul(1664525,state)+1013904223)>>>0;return state/4294967296}
const range=(a,b)=>a+rand()*(b-a), buffer=d=>new Float64Array(round(d*SR)), db=x=>pow(10,x/20);
function add(b,t,a,g=1){
  const k=round(t*SR);
  for(let i=max(0,-k);i<min(a.length,b.length-k);i++)b[i+k]+=g*a[i];
}
function tone(b,t,f,v,d,fall=0,attack=.001){
  let k=round(t*SR),p=0;
  for(let i=0;i<min(b.length-k,d*8*SR);i++){
    const s=i/SR;p+=tau*(f+fall*exp(-s/.018))/SR;
    b[k+i]+=v*sin(p)*exp(-s/d)*min(1,s/attack);
  }
}
// Cascaded filters with independent high and low cutoffs.
function band(d,lo,hi){
  let a=buffer(d),l=0,m=0,n=0,o=0,q=1-exp(-tau*hi/SR),r=1-exp(-tau*lo/SR),ss=0;
  for(let i=0;i<a.length;i++){
    l+=q*(2*rand()-1-l);m+=q*(l-m);n+=r*(m-n);o+=r*(m-n-o);
    a[i]=m-n-o;ss+=a[i]**2;
  }
  const factor=sqrt(a.length/ss);
  for(let i=0;i<a.length;i++)a[i]*=factor;
  return a;
}
function noise(b,t,lo,hi,v,d,attack=.001,env=null){
  const a=band(d*7+attack,lo,hi);
  for(let i=0;i<a.length;i++){
    const u=i/SR;a[i]*=min(1,u/attack)*exp(-max(0,u-attack)/d)*(env?env(u):1);
  }add(b,t,a,v);
}
function knock(b,t,p,v){
  noise(b,t,150,3300,v*.48,.007);
  for(let [f,g,d] of [[1,1,.033],[1.66,.73,.044],[2.83,.38,.028],[4.15,.34,.021],[6.23,.2,.015]])
    tone(b,t,p*f*range(.988,1.012),v*g,d);
}
function step(wood){
  const b=buffer(.5),p=range(.91,1.12);
  for(const [t,v] of [[0,1],[range(.067,.114),range(.4,.76)]]){
    tone(b,t,67*p,.75*v,.032,83,.003);
    noise(b,t,57,275,.54*v,.028,.004);
    if(wood)knock(b,t,158*p,1.1*v);
    else{
      noise(b,t,180,1470,.33*v,.04,.009);
      noise(b,t,1900,5900,.087*v,.06,.013);
      for(let i=0;i<38;i++)noise(b,t+range(.001,.109),530,range(1400,6000),range(.03,.19)*v,.0023,.0003);
    }
  }
  return b;
}
function peak(a){let p=0;for(const x of a)p=max(p,abs(x));return p}
function finish(b,target,loop=false){
  let last=0,h=0;
  for(let i=0;i<b.length;i++){
    h=.9968*(h+b[i]-last);last=b[i];b[i]=h;
    if(!loop)b[i]*=min(1,i/16,(b.length-1-i)/850);
  }
  const scale=db(target)/peak(b);for(let i=0;i<b.length;i++)b[i]*=scale;
  return b;
}
function wave(file,channels){
  const n=channels[0].length,c=channels.length,size=n*c*2,a=Buffer.alloc(size+44);
  a.write('RIFF');a.writeUInt32LE(size+36,4);a.write('WAVEfmt ',8);a.writeUInt32LE(16,16);
  a.writeUInt16LE(1,20);a.writeUInt16LE(c,22);a.writeUInt32LE(SR,24);a.writeUInt32LE(SR*c*2,28);
  a.writeUInt16LE(c*2,32);a.writeUInt16LE(16,34);a.write('data',36);a.writeUInt32LE(size,40);
  for(let i=0;i<n;i++)for(let j=0;j<c;j++)a.writeInt16LE(round(32767*channels[j][i]),44+2*(c*i+j));
  fs.writeFileSync(path.join(root,file),a);
  return createHash('sha256').update(a).digest('hex');
}
if(process.argv.includes('--first')){
  const a=buffer(3.3);for(let i=0;i<6;i++)add(a,i*.51,finish(step(i>=3),-10));
  wave('First.wav',[a]);process.exit();
}

function swish(type){
  const b=buffer(.65),paper=type==='paper',d=range(.09,.15);
  const env=t=>(.74+.2*sin(109*t)+.14*sin(161*t))*(.7+.3*cos(48*t));
  noise(b,0,380,paper?3900:1850,.6,d*.7,.052,env);
  noise(b,.101,1180,paper?7500:4200,.27,d*.61,.072,env);
  if(paper)for(let j=0;j<61;j++)
    noise(b,range(.012,.29),1160,range(2100,8300),range(.09,.6),range(.001,.007),.0004);
  return b;
}
function clink(b,t,p,v){
  noise(b,t,1500,10900,v,.005,.0003);
  for(const [f,g,d] of [[1,.6,.021],[1.38,.85,.046],[2.39,.5,.04],[3.3,.43,.037],[4.71,.33,.023]])
    tone(b,t,p*f,v*g,d,0,.0006);
}
function tick(){
  const b=buffer(.49),t=range(.047,.091),p=range(900,1160);
  clink(b,0,p,.39);knock(b,t,350,.6);clink(b,t,p*.8,.79);clink(b,t+.016,p,.29);return b;
}
function report(){
  const a=buffer(.62),b=buffer(3.2);
  noise(a,0,1200,11500,1.1,.009,.00023);
  noise(a,.001,420,3200,.93,.026,.0008);
  noise(a,.003,58,590,1.12,.046,.0021);
  noise(a,.007,43,162,1.02,.073,.006);
  tone(a,.002,range(49,64),1.16,.077,134);
  for(let j=0;j<5;j++)noise(a,range(.012,.082),390,2400,.27,.01);
  for(let i=0;i<a.length;i++)a[i]=Math.tanh(.75*a[i]);
  // Diffuse field plus irregular early reflections.
  for(let j=0;j<24;j++){
    const t=range(.059,.78);
    noise(b,t,100,range(500,1600),range(.28,1.1)*exp(-t/.21),range(.015,.079),.002);
  }
  noise(b,.039,51,260,.43,.44,.085);
  noise(b,.06,190,740,.33,.3,.048);
  noise(b,.052,520,3100,.15,.15,.035);
  return [a,b];
}
function creak(b,t,v){
  const d=range(.14,.42),p=range(235,465);let ph=0;
  for(let i=0;i<d*SR;i++){
    const u=i/SR/d;
    ph+=tau*p*(1+.12*sin(4*u)+.053*sin(19*u)+range(-.04,.04))/SR;
    b[round(t*SR)+i]+=v*(sin(ph)+.45*sin(2*ph)+.15*sin(3*ph))*sin(pi*u)**2*(.66+.33*sin(53*u));
  }
}
function road(){
  const b=band(13,45,215),a=band(13,340,2160);
  for(let i=0;i<b.length;i++)b[i]=(b[i]*.22+a[i]*.057)*(.82+.12*sin(15*i/SR)+.1*cos(21*i/SR));
  for(let j=0;j<140;j++)noise(b,range(0,12.89),60,570,range(.055,.27),.014);
  for(let t=.11;t<12.72;t+=range(.31,.43)){
    knock(b,t,range(93,148),range(.35,.81));
    knock(b,t+range(.076,.14),range(166,206),range(.14,.47));
    if(rand()<.54)clink(b,t+.045,range(610,1150),range(.04,.17));
    if(rand()<.23&&t<12.5)creak(b,t,.29);
  }
  return [b];
}
function bird(b,t,f,h,d,v){
  let ph=0;for(let i=0;i<d*SR;i++){
    let u=i/(d*SR);ph+=tau*(f+h*sin(3.9*u)+73*sin(22*u))/SR;
    b[round(t*SR)+i]+=v*sin(pi*u)**1.3*(sin(ph)+.164*sin(ph*2));
  }
}
function village(){
  const d=34, shared=band(d,86,421),sides=[];
  for(let c=0;c<2;c++){
    const b=band(d,104,790),leaves=band(d,1150,4900);
    for(let i=0;i<b.length;i++){
      const u=i/SR,sw=1+.23*sin(.85*u)+.13*cos(1.3*u+c)+.17*cos(.477*u);
      b[i]=sw*(.37*shared[i]+.38*b[i]+(.08+.026*cos(2.5*u))*leaves[i]);
    }sides.push(b);
  }
  function place(a,t,pan,g){
    for(let j=0;j<2;j++){
      const v=g*(1+(j?pan:-pan)*.62);
      add(sides[j],t,a,v);add(sides[j],t+.074+j*.013,a,.126*v);
    }
  }
  for(let [t,p,count,f] of [[2.8,-.53,3,2360],[5.4,.74,2,2780],[12.6,-.36,4,2060],[18.8,.17,3,2960],[27,.63,5,2160],[30.7,-.66,2,2540]]){
    const a=buffer(1.7);
    for(let j=0;j<count;j++)bird(a,j*.215+range(.001,.038),f*range(.93,1.15),range(310,790),range(.095,.186),range(.52,1.04));
    place(a,t,p,1);
  }
  for(let t of [6.8,7.53,8.14,15.61,16.29,22.8,23.57,24.22,25.1]){
    const a=buffer(.74);knock(a,0,range(179,201),1.24);clink(a,.012,817,.22);place(a,t,-.4,1);
  }
  for(let t of [10.06,10.74,11.43,28.54,29.21]){
    const a=buffer(.71);noise(a,0,360,1480,.35,.112,.158,u=>.85+.15*sin(310*u));place(a,t,.5,1);
  }
  return sides;
}
// Rotate through an equal-power overlap. The wrap is a pair of adjacent samples.
function looped(b,seconds){
  const y=buffer(seconds),n=b.length-y.length;
  for(let i=0;i<y.length;i++){
    const x=i/n*pi/2;
    y[i]=i>=n?b[i]:b[y.length+i]*cos(x)+b[i]*sin(x);
  }
  return y;
}
function rms(a){let s=0;for(const x of a)s+=x*x;return sqrt(s/a.length)}
function gain(a,g){for(let i=0;i<a.length;i++)a[i]*=g}
const bank=[],sounds={};
function write(key,idx,channels,loop=false){
  const name='SW_RV_'+key+'_'+('0'+idx).slice(-2),file='Waves/'+name+'.wav';
  const sha256=wave(file,channels);
  bank.push({name,file,group:key,variant:idx,loop,frames:channels[0].length,channels:channels.length,sha256});
  sounds[key]??=[];sounds[key].push(channels);
}
function group(key,n,fn,limit){
  const list=Array.from({length:n},()=>finish(fn(),limit)),target=min(...list.map(rms));
  list.forEach((b,i)=>{gain(b,target/rms(b));write(key,i+1,[b])});
}
group('StepDirt',5,()=>step(false),-12);
group('StepBoard',5,()=>step(true),-12);
group('Cloth',4,()=>swish('cloth'),-19);
group('ReloadRustle',3,()=>swish('paper'),-15);
group('ReloadClick',3,tick,-13);
const shots=Array.from({length:3},()=>report());
for(const [ix,key,limit] of [[0,'MusketDirect',-6],[1,'MusketTail',-14]]){
  for(const pair of shots)finish(pair[ix],limit);
  const target=min(...shots.map(p=>rms(p[ix])));
  shots.forEach((p,i)=>{gain(p[ix],target/rms(p[ix]));write(key,i+1,[p[ix]])});
}
shots.forEach(([a,b],i)=>{let sum=buffer(3.2);add(sum,0,a);add(sum,0,b);write('MusketFull',i+1,[sum])});
for(const [key,fn,d,level] of [['Wagon',road,12,-13],['Village',village,32,-18]]){
  const channels=fn().map(b=>looped(finish(b,0,true),d));
  const scale=db(level)/max(...channels.map(peak));
  for(const b of channels)gain(b,scale);
  write(key,1,channels,true);
}
fs.writeFileSync(path.join(root,'bank.json'),JSON.stringify({version:1,rate:SR,source:'Original procedural placeholders, render.mjs, seed 1776',waves:bank},null,2)+'\n');
console.log(bank.length+' PCM waves rendered');

const length=21,mix=[buffer(length),buffer(length)];
function play(key,ix,t,pan=0,g=1){
  const s=sounds[key][ix-1];
  for(let j=0;j<2;j++){
    const ch=s[j]||s[0];add(mix[j],t,ch,g*(s.length===2?1:sqrt(.5*(1+(j?pan:-pan)))));
  }
}
play('Village',1,0,0,.58);
for(let i=0;i<8;i++){
  const t=1.63+.493*i+.042*sin(i*15);
  play(i<4?'StepDirt':'StepBoard',1+i%5,t,.12*(-1)**i,.73);
  play('Cloth',1+(i%4),t-.136,.16*(-1)**i,.7);
}
const wagon=sounds.Wagon[0][0];
for(let i=0;i<wagon.length;i++){
  const u=i/wagon.length;
  for(let j=0;j<2;j++)mix[j][i+round(SR*2.5)]+=wagon[i]*sin(pi*u)**2*(.91+(j?1:-1)*.56*(2*u-1));
}
play('MusketTail',3,9.64,.64,.8);
play('MusketFull',1,11.22,-.14,.78);
play('Cloth',3,12.71,.17);
play('ReloadRustle',1,13.13,-.15,.82);
play('ReloadClick',2,14.08,.02,.85);
play('MusketFull',3,15.41,-.42,.4);
play('MusketFull',2,15.63,.36,.55);
play('MusketTail',1,15.97,.71,.72);
for(const b of mix)for(let i=0;i<b.length;i++)b[i]*=min(1,i/(.48*SR),(b.length-1-i)/(1.42*SR));
const scale=db(-4)/max(...mix.map(peak));mix.forEach(b=>gain(b,scale));wave('Crossing.wav',mix);
const groups=Object.keys(sounds);
const titles=['Packed dirt','Timber boards','Clothing','Reload · rustle','Reload · click','Report · direct','Report · reflections','Report · full mix','Wagon in motion','Village morning'];
const rows=groups.map((k,i)=>{
 const items=bank.filter(x=>x.group===k);
 return '<section><div><strong>'+titles[i]+'</strong><small>'+(items[0].frames/SR).toFixed(2)+' s &nbsp;·&nbsp; '+(items[0].channels===2?'stereo':'mono')+(items[0].loop?' &nbsp;·&nbsp; loop':'')+'</small></div><div class="buttons">'+items.map(x=>'<button data-src="'+x.file+'" data-loop="'+x.loop+'" aria-label="'+titles[i]+' '+x.variant+'">'+('0'+x.variant).slice(-2)+'</button>').join('')+'</div></section>';
}).join('\n');
fs.writeFileSync(path.join(root,'Audition.html'),`<!doctype html>
<html lang="en"><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>Revolutionary • The crossing</title>
<style>
*{box-sizing:border-box}body{background:#151d20;color:#efe8d8;margin:0 auto;padding:28px 5vw 50px;max-width:1010px;font:16px system-ui}header{letter-spacing:.2em;color:#e1b87d;font:bold 12px system-ui}h1{font:normal clamp(36px,6vw,58px) Georgia;margin:14px 0}p,small{color:#bac9c8}small{display:block;margin-top:3px}article{position:sticky;top:0;background:#151d20;padding:10px 0 16px;border-bottom:2px solid #b89568}aside{display:flex;gap:8px;align-items:center;flex-wrap:wrap}audio{flex:1;min-width:200px;width:100%;height:43px}section{padding:11px 0;border-bottom:1px solid #445053;display:flex;align-items:center;justify-content:space-between;flex-wrap:wrap;gap:10px}button{color:#f7eede;font:600 15px system-ui;background:#263439;border:1px solid #617174;padding:9px 13px;cursor:pointer;border-radius:4px}button:hover,button:focus-visible{border-color:#edbe77}button.active{color:#151d20;background:#e5bb80}output{display:block;margin-top:8px;color:#e5bb80;font:14px system-ui}.buttons{display:flex;gap:5px}footer{margin-top:20px;font-size:14px;color:#bac9c8}
</style>
<header>REVOLUTIONARY &nbsp; / &nbsp; SOUND STUDY 01</header>
<h1>The crossing</h1>
<p>21 seconds from village paths to the timber crossing. Start low for the louder reports around 11 and 15 seconds.</p>
<article><aside><button data-src="Crossing.wav" class="active">Play scene</button><audio controls src="Crossing.wav" preload="metadata"></audio><button id="stop">Stop</button></aside><output aria-live="polite">Crossing.wav</output></article>
${rows}
<footer>31 original synthesized placeholders &nbsp;·&nbsp; 48 kHz PCM &nbsp;·&nbsp; Choose a number to hear a take. Loop tracks repeat until stopped. Full mixes combine matching direct and reflection takes.</footer>
<script>
const player=document.querySelector('audio'),statusLine=document.querySelector('output');
player.volume=.55;
for(const btn of document.querySelectorAll('[data-src]'))btn.onclick=()=>{
 document.querySelectorAll('.active').forEach(el=>el.classList.remove('active'));btn.classList.add('active');
 player.loop=btn.dataset.loop==='true';player.src=btn.dataset.src;statusLine.textContent=btn.dataset.src.split('/').pop();
 player.play().catch(e=>{if(e.name!=='AbortError')statusLine.textContent='Check the WAV file beside this page.'});
};
document.querySelector('#stop').onclick=()=>{player.pause();player.currentTime=0};
</script></html>`);
