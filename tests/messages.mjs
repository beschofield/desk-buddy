import{writeFileSync}from'fs';
import fs from 'fs';import crypto from 'crypto';
const file=process.argv[2];
async function boot(flash){let lastT=0,pic=null,ms=0,finger=null,mot=[0,0,1],logs=[],frames=0,hash,rnd=7;const D=new TextDecoder;let X;const inn=[],out=[];
 const u=(p,n)=>new Uint8Array(X.memory.buffer,p,n);
 const board={millis:()=>ms,sleep:n=>{ms+=n},random:()=>(rnd=(rnd*1103515245+12345)>>>0)>>>8,draw(x,y,w,h,p){if(x<0||y<0||x+w>320||y+h>172)throw Error('outside');hash=crypto.createHash('md5').update(u(p,w*h*2)).digest('hex');frames++;if(ms-lastT>0)lastT=ms;pic=u(p,w*h*2).slice()},backlight(){},
 touch(p){const v=new Int32Array(X.memory.buffer,p,2);if(finger){v[0]=finger[0];v[1]=finger[1];return 1}return 0},motion(p){new Float32Array(X.memory.buffer,p,3).set(mot)},
 load(k,n,p,s){const v=flash[D.decode(u(k,n))];if(!v)return 0;const b=v.subarray(0,s);u(p,b.length).set(b);return b.length},save(k,n,p,s){flash[D.decode(u(k,n))]=u(p,s).slice();return 1},usb_read(p,n){const b=inn.splice(0,Math.min(n,1+(rnd%7)));u(p,b.length).set(b);return b.length},usb_write(p,n){out.push(D.decode(u(p,n)))},log(p,n){logs.push(D.decode(u(p,n)))}};
 const m=await WebAssembly.instantiate(fs.readFileSync(file),new Proxy({board},{get:(t,k)=>t[k]||new Proxy({},{get:()=>()=>0})}));X=m.instance.exports;X._initialize?.();X.setup();
 const run=s=>{const e=ms+s*1000;while(ms<e){ms+=11;X.loop()}};
 return{inn,out,ask(t,w=.2){out.length=0;inn.push(...new TextEncoder().encode(t+'\n'));run(w);return out.join('').trim().split('\n')},run,logs,take:()=>logs.splice(0),skip:h=>{ms+=h*3600e3},tap(){finger=[160,90];run(.05);finger=null;run(.05)},hold(s){finger=[160,90];run(s);finger=null;run(.05)},swipe(d){for(let i=0;i<=8;i++){finger=[160-d*i*15,90];run(.015)}finger=null;run(.8)},vert(){for(let i=0;i<=8;i++){finger=[160,40+i*12];run(.02)}finger=null;run(.1)},shake(){mot=[3,0,0];run(.03);mot=[0,0,1]},hash:()=>hash,pic:()=>pic,drag(x0,y0,x1,y1,sec=.12){for(let i=0;i<=8;i++){finger=[Math.round(x0+(x1-x0)*i/8),Math.round(y0+(y1-y0)*i/8)];run(sec/8)}finger=null;run(.8)},press(x,y){finger=[x,y];run(.05);finger=null;run(.05)}}}


const f=process.argv[2],flash={};let b=await boot(flash),bad=0;const ok=(n,a,e)=>{const g=JSON.stringify(a)===JSON.stringify(e);if(!g)bad++;console.log(g?'ok  ':'FAIL',n,g?'':JSON.stringify(a)+' wanted '+JSON.stringify(e))};
const T=(...w)=>w.join('\t');const reboot=async()=>{b=await boot(flash);return b.take()};
b.run(1);b.take();const h=b.ask('\nhello');ok('hello',[h[0],h.length,h[1],h.at(-2),h.at(-1)],['@buddies\t1',38,'@buddy\tPea trio\tThe Peabodys\tThe Peabodys\t0\t0','@showing\tPea trio','@ready']);
const ids=h.slice(1,36).map(l=>l.split('\t')[1]);ok('resting ones',h.filter(l=>l.endsWith('\t-1\t-1')).length,14);
b.run(3);b.take();b.vert();b.run(1);ok('swipe down does nothing',b.take(),[]);b.drag(160,130,160,20);ok('swipe up does nothing',b.take(),[]);
ok('awake',b.ask(T('awake','Frog','Cactus','Moth')),['@ok','@showing\tFrog']);b.swipe(1);b.swipe(1);b.swipe(1);ok('swipes through just those, in that order',b.take(),['Fanny','Cassidy','Timothy','Fanny'].map(x=>'Now showing: '+x));
ok('swiping tells the computer',b.out.slice(-1),['@showing\tFrog\n']);
ok('show',b.ask(T('show','Moth')),['@ok','@showing\tMoth']);ok('show someone resting',b.ask(T('show','Kelp')),["@no\tThat buddy isn't awake"]);
ok('nobody',b.ask('awake'),['@no\tSomeone has to stay']);ok('stranger',b.ask(T('awake','Frog','Bob')),["@no\tThere's no such buddy"]);ok('twice',b.ask(T('awake','Frog','Frog')),['@no\tSomeone is there twice']);
ok('names',b.ask(T('names','Moth','Sir Flap','Kelp','Wavy')),['@ok']);b.take();b.ask(T('show','Moth'));ok('says the new name',b.take(),['Now showing: Sir Flap']);
for(const [w,n] of[['17 letters','abcdefgh ijklmnop'],['12 in a word','abcdefghijkl'],['not plain','Zo\u00eb'],['blank',''],['space',' a']])ok('refuses '+w,b.ask(T('names','Moth',n)),["@no\tThat name doesn't fit"]);
ok('odd one out',b.ask(T('names','Moth')),["@no\tThat name doesn't fit"]);
ok('after unplugging',await reboot(),['Remembered the last buddy']);const h2=b.ask('hello');ok('kept',[h2.filter(l=>/Sir Flap|Wavy/.test(l)),h2.filter(l=>l.startsWith('@buddy')&&+l.split('\t')[4]>=0).length],[['@buddy\tKelp\tWavy\tKelsey\t-1\t3','@buddy\tMoth\tSir Flap\tTimothy\t2\t-1'],3]);
ok('clearing names',[b.ask('names'),b.ask('hello').some(l=>/Flap/.test(l))],[['@ok'],false]);
ok('everyone, longest names',b.ask(T('names',...ids.flatMap(i=>[i,'Abcdefghijk Mnop'])),4),['@ok']);ok('everyone awake',b.ask(T('awake',...ids),4),['@ok']);await reboot();ok('all kept',b.ask('hello',2).filter(l=>/Abcdefghijk Mnop/.test(l)).length,35);
ok('far too long',b.ask('awake\t'+'x'.repeat(5000),12),['@no\tThat was too long']);ok('fine afterwards',b.ask(T('show','Seal')),['@ok','@showing\tSeal']);
ok('nonsense',b.ask('blah'),['@no\tWhat?']);ok('blank line',b.ask(''),['']);
// a change while a finger is on the screen
b.run(3);b.take();b.ask(T('awake','Seal','Frog'));b.inn.push(...new TextEncoder().encode(T('awake','Seal')+'\n'));b.drag(260,80,60,80,.3);b.run(1);ok('mid-swipe, the next one goes to rest',b.take().filter(x=>/Fanny/.test(x)),[]);b.tap();ok('and touch still works',b.take(),['Hello']);
let h3=0;for(let i=0;i<4000;i++){b.inn.push((i*7919+h3)%256);h3=(h3*31+i)%997}b.inn.push(10);b.run(12);ok('survives noise',b.ask('hello',1).at(-1),'@ready');
console.log(bad?bad+' FAILED':'all passed');process.exitCode=bad?1:0;