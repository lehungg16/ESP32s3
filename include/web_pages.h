#pragma once
#include <Arduino.h>


const char INDEX_HTML[] PROGMEM = R"HTML(<!doctype html>
<html lang="vi"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>ESP32-S3</title>
<style>
:root{--bg:#e9edf6;--card:#fff;--fg:#172038;--mute:#5d6884;--line:#d5dbea;--ac:#3f55e8;--on:#fff;--soft:#eef0fd;color-scheme:light dark}
@media(prefers-color-scheme:dark){:root{--bg:#0f1424;--card:#1a2138;--fg:#e8ebf7;--mute:#9aa5c6;--line:#2e3857;--ac:#8b9bff;--on:#0f1424;--soft:#232c4b}}
*{box-sizing:border-box}
[hidden]{display:none!important}
body{margin:0 auto;max-width:42rem;padding:1rem;background:var(--bg);color:var(--fg);font:16px/1.5 system-ui,sans-serif}
header{display:flex;align-items:center;gap:1rem;padding:1.1rem 1.2rem;border-radius:20px;background:linear-gradient(135deg,#1b2450,#312a6e);color:#fff}
#dot{width:2.6rem;height:2.6rem;flex:none;border-radius:8px;border:3px solid #e9e9f2;background:var(--led,#ffb020);box-shadow:0 0 22px 4px var(--led,#ffb020)}
h1{margin:0;font-size:1.5rem;letter-spacing:-.02em}
header p{margin:0;color:#c9cdf5;font-size:.9rem}
nav{position:sticky;top:0;z-index:2;display:flex;gap:.3rem;margin:.8rem 0;padding:.3rem;background:var(--card);border-radius:14px}
nav button{flex:1;border:0;background:none;color:var(--mute)}
nav button[aria-selected=true]{background:var(--ac);color:var(--on)}
section{background:var(--card);border-radius:18px;padding:1.1rem;margin-bottom:.8rem}
h2{margin:0 0 .7rem;font-size:1.05rem}
input,select,button{font:inherit;border-radius:10px;padding:.6rem .8rem;border:1px solid var(--line);background:var(--card);color:var(--fg)}
input:not([type=color]):not([type=file]),select{width:100%;margin-bottom:.55rem}
button{cursor:pointer;font-weight:600}
button.main{background:var(--ac);border-color:var(--ac);color:var(--on);width:100%}
button.on{background:var(--ac);color:var(--on)}
:focus-visible{outline:3px solid var(--ac);outline-offset:2px}
#info{display:grid;grid-template-columns:repeat(auto-fill,minmax(11rem,1fr));gap:.5rem}
#info div{background:var(--soft);border-radius:12px;padding:.55rem .75rem;word-break:break-word}
small{display:block;color:var(--mute)}
.drop{display:block;border:2px dashed var(--line);border-radius:14px;padding:1.2rem;text-align:center;margin-bottom:.6rem;cursor:pointer}
.drop.over{border-color:var(--ac);background:var(--soft)}
.drop input{max-width:100%;margin-top:.5rem}
video{width:100%;aspect-ratio:16/9;background:#000;border-radius:14px}
progress{width:100%;accent-color:var(--ac)}
.file{display:flex;flex-wrap:wrap;align-items:center;gap:.4rem;padding:.6rem 0;border-top:1px solid var(--line)}
.file span{flex:1 1 10rem;word-break:break-all}
.file button,.file a{padding:.35rem .7rem;font-size:.9rem}
.file a{color:var(--ac);text-decoration:none;font-weight:600}
.row{display:flex;flex-wrap:wrap;gap:.5rem;align-items:center}
#bgame{border:0;color:#fff;text-shadow:0 1px 3px #000;background:linear-gradient(90deg,#f0364f,#e8a200,#16a86b,#2f6bff,#a13ee8)}
#col{width:4rem;height:2.8rem;padding:.2rem}
.sw{width:2.8rem;height:2.8rem;border:0;border-radius:50%}
#pins{display:grid;grid-template-columns:repeat(auto-fill,minmax(5.5rem,1fr));gap:.4rem}
#msg{position:fixed;left:1rem;right:1rem;bottom:1rem;max-width:30rem;margin:auto;padding:.7rem 1rem;border-radius:12px;background:var(--fg);color:var(--bg);text-align:center;z-index:3}
</style></head><body>
<header><div id="dot"></div><div><h1>ESP32-S3</h1><p id="head">Đang đọc trạng thái</p></div></header>
<nav role="tablist">
<button role="tab" data-t="wifi">WiFi Setup</button>
<button role="tab" data-t="fun">Giải trí</button>
<button role="tab" data-t="music">Nhạc</button>
<button role="tab" data-t="cmd">Lệnh</button>
<button role="tab" data-t="update">Update</button>
</nav>

<main id="t-wifi">
<section><h2>Thông tin hệ thống</h2><div id="info"></div></section>
<section><h2>WiFi và IP</h2>
<select id="nets"><option value="">Bấm Quét để tìm mạng</option></select>
<p><button id="bscan">Quét WiFi</button></p>
<input id="ssid" placeholder="Tên WiFi">
<input id="pass" type="password" placeholder="Mật khẩu WiFi">
<select id="mode"><option value="dhcp">DHCP (router tự cấp IP)</option><option value="static">IP tĩnh</option></select>
<div id="st" hidden>
<input id="ip" placeholder="IP, ví dụ 192.168.1.200">
<input id="gw" placeholder="Gateway, ví dụ 192.168.1.1">
<input id="mask" value="255.255.255.0" aria-label="Subnet mask">
<input id="dns" value="8.8.8.8" aria-label="DNS">
</div>
<button class="main" id="bsave">Lưu và kết nối</button></section>
<section><h2>Mật khẩu quản trị</h2>
<input id="np" type="password" placeholder="Mật khẩu mới, ít nhất 6 ký tự">
<button class="main" id="bpw">Đổi mật khẩu</button></section>
<section><h2>Telegram Bot</h2>
<input id="tgt" type="password" placeholder="Token (để trống nếu giữ token cũ)">
<input id="tgc" placeholder="Chat ID">
<button class="main" id="btg">Lưu Telegram</button></section>
</main>

<main id="t-fun" hidden>
<section id="stage" hidden><h2 id="now"></h2><video id="player" controls playsinline></video></section>
<section><h2>Tải video lên</h2>
<label class="drop" id="drop">Kéo thả hoặc chọn file<br><input id="vf" type="file"></label>
<progress id="vp" max="100" value="0" hidden></progress>
<button class="main" id="bup">Tải lên</button></section>
<section><h2>Thư viện</h2><small id="path"></small><div id="files"></div></section>
</main>

<main id="t-music" hidden>
<section><h2>Gọi nhạc</h2>
<input id="mq" placeholder="Gõ tên bài rồi bấm Phát">
<div class="row"><button class="on" id="mplay">Phát</button><button id="mstop">Dừng</button></div>
<p id="mnow">Chưa phát bài nào</p>
<small>Âm lượng</small><input id="mvol" type="range" min="0" max="100" value="30" style="width:100%"></section>
<section><h2>Danh sách bài</h2><div id="songs"></div></section>
<section><h2>Tải MP3 lên</h2>
<input id="mf" type="file" accept=".mp3">
<progress id="mp" max="100" value="0" hidden></progress>
<button class="main" id="bmup">Tải lên</button></section>
</main>

<main id="t-cmd" hidden>
<section><h2>Lệnh giả bàn phím</h2>
<p><small>Cắm cổng USB-OTG của ESP32-S3 vào máy cần điều khiển (Windows).</small></p>
<div id="cmds" style="display:grid;gap:.5rem"></div></section>
</main>

<main id="t-update" hidden>
<section><h2>Đèn LED RGB</h2>
<div class="row" id="sws"><input id="col" type="color" value="#001e00" aria-label="Màu LED"></div>
<p><small>Chân LED (đổi sang 38 nếu đèn không sáng)</small><select id="lp"><option>48</option><option>38</option></select></p>
<div class="row"><button class="on" id="bled">Đặt màu</button><button id="bauto">Theo trạng thái</button><button id="boff">Tắt đèn</button><button id="bgame">Gaming</button></div></section>
<section><h2>Chân GPIO</h2><div id="pins"></div></section>
<section><h2>Nạp firmware (OTA)</h2>
<input id="fw" type="file" accept=".bin">
<progress id="fp" max="100" value="0" hidden></progress>
<button class="main" id="bota">Nạp firmware</button></section>
</main>
<div id="msg" hidden></div>

<script>
const $=id=>document.getElementById(id);
let timer;
function say(t){$('msg').textContent=t;$('msg').hidden=false;clearTimeout(timer);timer=setTimeout(()=>$('msg').hidden=true,4000)}
const get=async u=>{const r=await fetch(u);if(!r.ok)throw 0;return r.json()};
async function post(u,d){
  try{const r=await fetch(u,{method:'POST',body:new URLSearchParams(d)});say(await r.text())}
  catch(e){say('Mất kết nối với ESP, hãy thử lại')}
}
function el(tag,text,parent){const e=document.createElement(tag);e.textContent=text;parent.appendChild(e);return e}

const tabs=document.querySelectorAll('nav button');
function show(t){
  if(!$('t-'+t))t='wifi';
  tabs.forEach(b=>{b.setAttribute('aria-selected',b.dataset.t==t);$('t-'+b.dataset.t).hidden=b.dataset.t!=t});
  if(t!='fun')$('player').pause();
  history.replaceState(null,'','#'+t);
  if(t=='music')songs();
}
tabs.forEach(b=>b.onclick=()=>show(b.dataset.t));

async function info(){
  try{const d=await get('/api/info');$('info').textContent='';
    for(const k in d){const c=el('div','',$('info'));el('small',k,c);el('span',d[k],c)}
    const s=d['Trạng thái'];
    $('head').textContent=s+(d.IP!='-'?' tại '+d.IP:'');
    document.body.style.setProperty('--led',s=='Đã kết nối'?'#2ee59d':s=='Kết nối thất bại'?'#ff5470':'#ffb020');
  }catch(e){$('head').textContent='Mất kết nối với ESP';document.body.style.setProperty('--led','#ff5470')}
  setTimeout(info,3000);
}
async function scan(){
  say('Đang quét');
  try{const d=await get('/api/scan');
    if(d.scanning)return setTimeout(scan,1500);
    $('nets').length=0;$('nets').add(new Option('Chọn mạng',''));
    d.list.forEach(n=>$('nets').add(new Option(n.s+' ('+n.r+' dBm)',n.s)));
    say('Tìm thấy '+d.list.length+' mạng');
  }catch(e){say('Quét thất bại, hãy thử lại')}
}
$('bscan').onclick=scan;
$('nets').onchange=()=>$('ssid').value=$('nets').value;
$('mode').onchange=()=>$('st').hidden=$('mode').value!='static';
$('bsave').onclick=()=>{const d={};['ssid','pass','mode','ip','gw','mask','dns'].forEach(i=>d[i]=$(i).value);post('/api/save',d)};
$('bpw').onclick=()=>post('/api/pass',{p:$('np').value});
$('btg').onclick=()=>post('/api/tg',{token:$('tgt').value,chat:$('tgc').value});

function stop(){const p=$('player');p.removeAttribute('src');p.load();$('stage').hidden=true}
async function ls(p){
  try{const d=await get('/api/ls?path='+encodeURIComponent(p)),box=$('files');
    $('path').textContent=p;box.textContent='';
    const row=text=>{const r=el('div','',box);r.className='file';el('span',text,r);return r};
    if(p!='/')el('button','Lên thư mục trên',row('')).onclick=()=>ls(p.slice(0,p.lastIndexOf('/'))||'/');
    d.filter(f=>f.n!='_upload.tmp').forEach(f=>{
      const full=(p=='/'?'':p)+'/'+f.n,q=encodeURIComponent(full);
      if(f.d){el('button','Mở',row(f.n+'/')).onclick=()=>ls(full);return}
      const r=row(f.n);el('small',(f.s/1048576).toFixed(2)+' MB',r.firstChild);
      if(/\.(mp4|webm)$/i.test(f.n))el('button','Xem',r).onclick=()=>{
        $('stage').hidden=false;$('now').textContent=f.n;$('player').src='/api/video?path='+q;
        $('player').play().catch(()=>{});scrollTo({top:0,behavior:'smooth'})};
      el('a','Tải về',r).href='/api/dl?path='+q;
      el('button','Xóa',r).onclick=async()=>{if(!confirm('Xóa '+f.n+'?'))return;stop();await post('/api/rm',{path:full});ls(p)};
    });
    if(!box.children.length)el('p','Chưa có file nào. Hãy tải một video lên.',box);
  }catch(e){say('Không đọc được thư mục')}
}

function send(url,input,bar,done){
  const file=$(input).files[0];
  if(!file)return say('Chưa chọn file');
  const f=new FormData(),x=new XMLHttpRequest(),b=$(bar);f.append('f',file);
  x.open('POST',url);b.hidden=false;b.value=0;
  x.upload.onprogress=e=>b.value=e.loaded*100/e.total;
  x.onload=()=>{b.hidden=true;say(x.responseText);done()};
  x.onerror=()=>{b.hidden=true;say('Mất kết nối, hãy thử lại')};
  x.send(f);
}
$('bup').onclick=()=>send('/api/up','vf','vp',()=>ls('/'));
$('bota').onclick=()=>send('/update','fw','fp',()=>{});
const drop=$('drop');
drop.ondragover=e=>{e.preventDefault();drop.classList.add('over')};
drop.ondragleave=()=>drop.classList.remove('over');
drop.ondrop=e=>{e.preventDefault();drop.classList.remove('over');$('vf').files=e.dataTransfer.files};

const led=(auto,color)=>post('/api/led',{pin:$('lp').value,auto:auto,color:color||$('col').value.slice(1)});
['200000','201000','002000','000030','180028','202020'].forEach(c=>{
  const b=el('button','',$('sws'));b.className='sw';b.setAttribute('aria-label','Màu '+c);
  b.style.background='#'+c.match(/../g).map(h=>Math.min(255,parseInt(h,16)*7).toString(16).padStart(2,'0')).join('');
  b.onclick=()=>{$('col').value='#'+c;led(0,c)};
});
$('bled').onclick=()=>led(0);
$('bauto').onclick=()=>led(1);
$('boff').onclick=()=>led(0,'000000');
$('bgame').onclick=()=>led(2);


let list=[];
const plain=s=>s.toLowerCase().normalize('NFD').replace(/[\u0300-\u036f]/g,'').replace(/đ/g,'d').replace(/\.mp3$/,'').replace(/[^a-z0-9]+/g,' ').trim();
async function play(n){await post('/api/play',{path:n?'/'+n:''});setTimeout(music,300)}
function draw(){
  const box=$('songs'),q=plain($('mq').value);box.textContent='';
  list.filter(n=>plain(n).includes(q)).forEach(n=>{
    const r=el('div','',box);r.className='file';el('span',n,r);
    el('button','Phát',r).onclick=()=>play(n);
  });
  if(!box.children.length)el('p','Không có bài phù hợp',box);
}
async function songs(){
  try{const d=await get('/api/ls?path=/');
    list=d.filter(f=>!f.d&&/\.mp3$/i.test(f.n)).map(f=>f.n);draw()}
  catch(e){say('Không đọc được danh sách nhạc')}
}
async function music(){
  try{const d=await get('/api/music');
    $('mnow').textContent=d.now?'Đang phát: '+d.now.slice(1):'Chưa phát bài nào';
    if(document.activeElement!=$('mvol'))$('mvol').value=d.vol}catch(e){}
}
function call(){
  const q=plain($('mq').value),n=q&&list.find(x=>plain(x).includes(q));
  if(!n)return say(q?'Không tìm thấy bài này':'Hãy gõ tên bài');
  play(n);
}
$('mq').oninput=draw;
$('mq').onkeydown=e=>{if(e.key=='Enter')call()};
$('mplay').onclick=call;
$('mstop').onclick=()=>play('');
$('mvol').onchange=()=>post('/api/vol',{v:$('mvol').value});
$('bmup').onclick=()=>send('/api/up','mf','mp',songs);
setInterval(()=>{if(!$('t-music').hidden)music()},2000);

async function cmds(){
  try{const d=await get('/api/cmds');
    d.forEach(c=>{el('button',c.l,$('cmds')).className='main';
      $('cmds').lastChild.onclick=()=>post('/api/cmd',{c:c.i})})}
  catch(e){say('Không đọc được danh sách lệnh')}
}
cmds();

async function pins(){
  try{const d=await get('/api/pins');$('pins').textContent='';
    d.forEach(([p,v])=>{const b=el('button','IO'+p+(v?' bật':' tắt'),$('pins'));b.className=v?'on':'';
      b.onclick=async()=>{await post('/api/gpio',{pin:p,v:v?0:1});pins()}})}catch(e){}
}
show(location.hash.slice(1));
info();ls('/');pins();
</script></body></html>)HTML";
