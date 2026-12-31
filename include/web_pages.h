#pragma once
#include <Arduino.h>


const char INDEX_HTML[] PROGMEM = R"HTML(<!doctype html>
<html lang="vi"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>ESP32-S3</title>
<style>
:root{color-scheme:dark;--bg:#0b0d12;--panel:#121620;--panel2:#171d29;--line:#252d3b;--text:#edf2fa;--muted:#929daf;--blue:#6c8cff;--cyan:#62d6d0;--green:#55d69a;--red:#ff7185}
*{box-sizing:border-box}body{margin:0;background:var(--bg);color:var(--text);font:15px/1.5 Inter,ui-sans-serif,system-ui,-apple-system,"Segoe UI",sans-serif}
button,input,textarea,select{font:inherit}button{cursor:pointer;color:inherit;border:1px solid var(--line);background:var(--panel2);border-radius:11px;padding:10px 14px;transition:.18s}button:hover{border-color:#53658a;transform:translateY(-1px)}button.primary{background:linear-gradient(135deg,#6687ff,#7968ed);border:0;color:white;font-weight:650}button.ghost{background:transparent}input,textarea,select{width:100%;background:#0e131c;border:1px solid var(--line);border-radius:11px;color:var(--text);padding:12px;outline:none}input:focus,textarea:focus,select:focus{border-color:var(--blue);box-shadow:0 0 0 3px #6c8cff20}
.app{min-height:100vh}.sidebar{position:fixed;z-index:5;inset:0 auto 0 0;width:258px;background:#0e121a;border-right:1px solid var(--line);padding:20px 14px;display:flex;flex-direction:column;transition:width .25s,transform .25s}.brand{display:flex;align-items:center;gap:11px;padding:5px 9px 25px;font-weight:800;font-size:18px;white-space:nowrap}.brand-mark{width:36px;height:36px;border-radius:12px;background:linear-gradient(135deg,#6d8cff,#59d5cc);display:grid;place-items:center;color:#08101d;font-weight:900}.nav-label{padding:13px 11px 7px;color:#687489;font-size:11px;text-transform:uppercase;letter-spacing:1.3px}.nav button{display:flex;align-items:center;gap:13px;width:100%;padding:11px 12px;margin:3px 0;text-align:left;border:1px solid transparent;background:transparent;color:#aab4c5}.nav button[aria-selected=true]{background:#202a40;border-color:#2d3b5a;color:#fff}.nav .ico{width:21px;text-align:center;font-size:17px}.side-bottom{margin-top:auto;border-top:1px solid var(--line);padding:14px 8px 0;color:var(--muted);font-size:12px}.main{margin-left:258px;min-height:100vh;transition:margin-left .25s}.topbar{height:70px;position:sticky;top:0;z-index:4;display:flex;align-items:center;gap:15px;padding:0 28px;background:#0b0d12ed;backdrop-filter:blur(16px);border-bottom:1px solid var(--line)}.hamb{width:42px;height:42px;padding:0;font-size:21px;background:var(--panel)}.page-title{font-size:17px;font-weight:700}.top-right{margin-left:auto;display:flex;align-items:center;gap:10px}.status{display:flex;align-items:center;gap:8px;color:var(--muted);font-size:12px}.dot{width:8px;height:8px;border-radius:50%;background:var(--green);box-shadow:0 0 12px #55d69a88}.avatar{width:35px;height:35px;border-radius:50%;display:grid;place-items:center;background:#283650;color:#a9c2ff;font-weight:700}
.content{max-width:1250px;margin:auto;padding:28px}.view{display:none}.view.active{display:block}.heading{margin:0 0 6px;font-size:25px;letter-spacing:-.5px}.sub{margin:0 0 24px;color:var(--muted)}.grid{display:grid;gap:18px}.grid.two{grid-template-columns:repeat(2,minmax(0,1fr))}.grid.three{grid-template-columns:repeat(3,minmax(0,1fr))}.card{background:var(--panel);border:1px solid var(--line);border-radius:17px;padding:20px;min-width:0}.card h3{margin:0 0 5px;font-size:16px}.muted{color:var(--muted)}.small{font-size:12px;color:var(--muted)}.hero{padding:28px;border-radius:20px;background:radial-gradient(circle at 85% 20%,#5c7bff55,transparent 35%),linear-gradient(115deg,#18233a,#172c37);border:1px solid #34445c;margin-bottom:18px}.hero h2{font-size:30px;line-height:1.2;margin:0 0 9px}.hero p{color:#bdc9dc;margin:0 0 20px}.quick{display:grid;grid-template-columns:repeat(4,1fr);gap:14px}.quick .card{cursor:pointer}.quick .symbol{font-size:22px;margin-bottom:12px}.quick strong{display:block}.quick span{font-size:12px;color:var(--muted)}
/* chat */
.chat-shell{height:calc(100vh - 126px);min-height:570px;display:flex;flex-direction:column;background:var(--panel);border:1px solid var(--line);border-radius:18px;overflow:hidden}.chat-head{padding:16px 20px;border-bottom:1px solid var(--line);display:flex;align-items:center;gap:12px}.bot-avatar{width:40px;height:40px;border-radius:14px;background:linear-gradient(135deg,#6d8cff,#57d4cb);display:grid;place-items:center;color:#08111e;font-size:20px}.chat-head strong{display:block}.chat-head .small{display:block}.messages{flex:1;overflow:auto;padding:24px clamp(14px,5vw,70px);display:flex;flex-direction:column;gap:18px}.message{display:flex;gap:10px;max-width:82%;align-items:flex-end}.message.user{align-self:flex-end;flex-direction:row-reverse}.bubble{padding:12px 15px;border:1px solid var(--line);background:#1a2230;border-radius:16px 16px 16px 5px;white-space:pre-wrap;overflow-wrap:anywhere}.user .bubble{background:#344b83;border-color:#435f9e;border-radius:16px 16px 5px 16px}.msg-avatar{width:29px;height:29px;flex:none;border-radius:10px;background:#25334a;display:grid;place-items:center;font-size:13px}.user .msg-avatar{background:#3d568e}.msg-time{font-size:10px;color:#8995a8;margin-top:5px}.composer{padding:15px 18px 18px;border-top:1px solid var(--line);background:#10151e}.compose-wrap{display:flex;gap:10px;align-items:flex-end;background:#0c1119;border:1px solid #303b4d;border-radius:15px;padding:8px}.compose-wrap textarea{resize:none;border:0;box-shadow:none;background:transparent;min-height:45px;max-height:130px;padding:10px}.compose-wrap button{height:43px;min-width:45px;padding:8px}.hint{text-align:center;color:#758196;font-size:11px;margin-top:8px}
.field{margin:13px 0}.field label{display:block;font-size:12px;color:#aab5c7;margin-bottom:7px}.progress{height:7px;background:#252d3b;border-radius:20px;overflow:hidden;margin:14px 0}.progress span{display:block;width:0;height:100%;background:linear-gradient(90deg,var(--blue),var(--cyan));transition:width .3s}.device-row{display:flex;align-items:center;gap:13px;padding:13px 0;border-bottom:1px solid var(--line)}.device-row:last-child{border:0}.device-icon{width:42px;height:42px;display:grid;place-items:center;background:#202a3b;border-radius:13px;font-size:20px}.device-info{flex:1;min-width:0}.device-info strong{display:block}
.collapsed .sidebar{width:76px}.collapsed .brand{padding-left:6px}.collapsed .brand-name,.collapsed .nav-label,.collapsed .nav button .nav-text,.collapsed .side-bottom{display:none}.collapsed .nav button{justify-content:center;padding:13px 5px}.collapsed .main{margin-left:76px}
@media(max-width:850px){.sidebar{transform:translateX(-100%);width:258px}.main{margin-left:0}.mobile-open .sidebar{transform:translateX(0)}.collapsed .sidebar{width:258px}.collapsed .main{margin-left:0}.collapsed .brand-name,.collapsed .nav-label,.collapsed .nav button .nav-text,.collapsed .side-bottom{display:initial}.collapsed .nav button{justify-content:flex-start;padding:11px 12px}.grid.two,.grid.three{grid-template-columns:1fr}.quick{grid-template-columns:repeat(2,1fr)}.content{padding:20px 14px}.topbar{padding:0 14px}.chat-shell{height:calc(100vh - 110px);min-height:520px}.message{max-width:95%}}
@media(min-width:851px){.mobile-open .sidebar{transform:none}}
@media(max-width:450px){.quick{grid-template-columns:1fr 1fr}.hero{padding:21px}.hero h2{font-size:25px}.status{display:none}.topbar{height:62px}}
:root{--card:var(--panel);--fg:var(--text);--mute:var(--muted);--ac:var(--blue);--on:#fff;--soft:var(--panel2);--ok:var(--green);--bad:var(--red)}
.main{margin-left:258px}
input[type=color]{width:4rem}
input,select{margin-bottom:8px}
.content section{margin-bottom:18px}
.content h2{margin:0 0 12px;font-size:16px}
.hero h2{font-size:28px}
#dot{width:36px;height:36px;border-radius:50%;background:var(--led,#ffb020);box-shadow:0 0 16px var(--led,#ffb020)}
@media(max-width:850px){.main{margin-left:0}}
[hidden]{display:none!important}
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
#msg{position:fixed;inset:0;display:grid;place-items:center;padding:1rem;background:#0009;z-index:9}
.box{width:min(19rem,100%);padding:1.6rem 1.2rem 1.2rem;border-radius:24px;background:var(--card);text-align:center;box-shadow:0 20px 50px #0007;animation:pop .25s ease-out}
.box svg{width:6rem;height:6rem;fill:none;stroke-width:6;stroke-linecap:round;stroke-linejoin:round;stroke:var(--c)}
.box h3{margin:.6rem 0 .2rem;font-size:1.4rem;color:var(--c)}
.box p{margin:0 0 1rem;color:var(--mute);word-break:break-word}
.ring{stroke-dasharray:264;transform-origin:50% 50%;transform:rotate(-90deg)}
.mark{stroke-dasharray:100;animation:draw .35s .55s ease-out both}
.ok{--c:var(--ok)}.err{--c:var(--bad)}.load,.info{--c:var(--ac)}
.ok .ring,.err .ring{animation:spin .7s ease-in-out both}
.load .ring{stroke-dasharray:80 184;animation:turn .9s linear infinite}
.load .mark{display:none}
@keyframes spin{from{stroke-dashoffset:264;transform:rotate(-90deg)}to{stroke-dashoffset:0;transform:rotate(270deg)}}
@keyframes turn{to{transform:rotate(270deg)}}
@keyframes draw{from{stroke-dashoffset:100;opacity:0}to{stroke-dashoffset:0;opacity:1}}
@keyframes pop{from{transform:scale(.85);opacity:0}}
@media(prefers-reduced-motion:reduce){.box,.box *{animation-duration:.01s!important;animation-delay:0s!important}.load .ring{animation:turn 2s linear infinite!important}}
.pick{cursor:pointer}.tag{margin-left:auto;font-size:12px;padding:4px 9px;border-radius:99px;background:#ff718522;color:var(--red)}.tag.up{background:#55d69a22;color:var(--green)}
#msg{inset:auto;top:74px;right:12px;padding:0;background:none}
.box{width:18rem;max-width:calc(100vw - 24px);display:grid;grid-template-columns:2rem 1fr;column-gap:10px;padding:12px;border:1px solid var(--line);border-radius:14px;text-align:left}
.box svg{width:2rem;height:2rem;grid-row:span 2}.box h3{margin:0;font-size:14px}.box p{margin:0;font-size:12px}
.box button{grid-column:2;width:auto;justify-self:end;padding:3px 10px;font-size:12px}.box.ok button,.box.info button{display:none}
.device-action{min-height:96px}
.mode{display:flex;align-items:center;justify-content:space-between;gap:12px;cursor:pointer}.mode h2{margin:0}
.tgl{appearance:none;width:48px;height:28px;flex:none;margin:0;padding:0;border-radius:99px;background:var(--line);position:relative;cursor:pointer}
.tgl::after{content:"";position:absolute;top:3px;left:3px;width:20px;height:20px;border-radius:50%;background:#fff;transition:left .18s}
.tgl:checked{background:var(--blue)}.tgl:checked::after{left:23px}
.locked{opacity:.45}.locked .mode,.tgl:disabled{cursor:not-allowed}
.pad{display:grid;grid-template-columns:repeat(3,1fr);gap:8px}.pad button{min-height:48px}
button:disabled{opacity:.4;cursor:not-allowed;transform:none}
@media(max-width:850px){.grid.two,.grid.three{grid-template-columns:1fr}}
</style></head><body>
<div class="app" id="app">
<aside class="sidebar">
<div class="brand"><div class="brand-mark">X</div><span class="brand-name">ESP32s3</span></div>
<div class="nav-label">Không gian làm việc</div>
<nav class="nav">
<button data-t="home"><span class="ico">⌂</span><span class="nav-text">Tổng quan</span></button>
<button data-t="ai"><span class="ico">▤</span><span class="nav-text">Trò chuyện với Xiaozhi</span></button>
</nav>
<div class="nav-label">Đa phương tiện</div>
<nav class="nav">
<button data-t="flash"><span class="ico">▤</span><span class="nav-text">Thư viện Flash</span></button>
<button data-t="fun"><span class="ico">▧</span><span class="nav-text">Thư viện SD</span></button>
</nav>
<div class="nav-label">Quản lý</div>
<nav class="nav">
<button data-t="wifi"><span class="ico">▣</span><span class="nav-text">Thiết bị</span></button>
<button data-t="cmd"><span class="ico">⌁</span><span class="nav-text">USB</span></button>
<button data-t="update"><span class="ico">⇧</span><span class="nav-text">Firmware &amp; OTA</span></button>
</nav>
</aside>
<div class="main">
<header class="topbar"><button class="hamb ghost" id="toggleSide" aria-label="Đóng hoặc mở thanh bên">☰</button><div class="page-title" id="ptitle">Tổng quan</div><div class="top-right"><div class="status" id="head">Đang đọc trạng thái</div><div id="dot"></div></div></header>
<main class="content" id="t-home">
<div class="hero"><h2>Xin chào! 👋<br>Chào mừng đến ESP32s3</h2><p>Trò chuyện, nghe nhạc và điều khiển thiết bị ngay trên trình duyệt.</p></div>
<div class="quick">
<div class="card" onclick="show('ai')"><div class="symbol">💬</div><strong>Trò chuyện AI</strong><span>Nhắn với Xiaozhi</span></div>
<div class="card" onclick="show('fun')"><div class="symbol">📂</div><strong>Thư viện SD</strong><span>Ảnh, video, tệp</span></div>
<div class="card" onclick="show('wifi')"><div class="symbol">📟</div><strong>Thiết bị</strong><span>WiFi, Telegram, đèn</span></div>
<div class="card" onclick="show('update')"><div class="symbol">📦</div><strong>Firmware &amp; OTA</strong><span>Nạp firmware</span></div>
</div>
</main>
<main class="content" id="t-wifi" hidden>
<div class="grid two">
<div>
<section class="card"><h2>Danh sách thiết bị</h2>
<div class="device-row pick" tabindex="0" role="button" data-p="p-xz"><div class="device-icon">📟</div><div class="device-info"><strong>Thiết bị Xiaozhi</strong><span class="small">Nhấn để xem mã và khóa</span></div></div>
<div class="device-row pick" tabindex="0" role="button" data-p="p-net"><div class="device-icon">📡</div><div class="device-info"><strong>Kết nối mạng</strong><span class="small">Xem thông tin, kết nối WiFi</span></div><span class="tag" id="ntag">Đang đọc</span></div>
<div class="device-row pick" tabindex="0" role="button" data-p="p-tg"><div class="device-icon">＋</div><div class="device-info"><strong>Thêm Telegram</strong><span class="small">Lưu token bot và Chat ID</span></div></div>
</section>
<div id="p-xz" hidden>
<section class="card"><h2>Mã thiết bị Xiaozhi</h2>
<p>Device-Id: <b id="xmac">...</b></p>
<p id="xcode">Bấm nút để lấy mã</p>
<button class="primary" id="bcode">Lấy mã kích hoạt</button>
</section>
<section class="card"><h2>Xiaozhi MCP</h2>
<p id="xzs">Đang đọc trạng thái</p>
<input id="xzu" type="password" placeholder="Dán MCP endpoint (wss://...)">
<button class="primary" id="bxz">Lưu và kết nối</button>
<p><small>Để trống rồi bấm Lưu để tắt.</small></p></section>
</div>
<div id="p-net" hidden>
<section class="card"><h2>Thông tin hệ thống</h2><div id="info"></div></section>
<section class="card"><h2>WiFi và IP</h2>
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
<button class="primary" id="bsave">Lưu và kết nối</button></section>
</div>
<div id="p-tg" hidden>
<section class="card"><h2>Telegram Bot</h2>
<input id="tgt" type="password" placeholder="Token (để trống nếu giữ token cũ)">
<input id="tgc" placeholder="Chat ID">
<button class="primary" id="btg">Lưu Telegram</button></section>
</div>
</div>
<div>
<section class="card"><h3>🎨 Đèn LED RGB</h3>
<div style="display:flex;align-items:center;gap:16px;margin:18px 0"><div id="ledPreview" style="width:76px;height:76px;border-radius:50%;background:#2563eb;box-shadow:0 0 28px #2563eb88;border:5px solid #ffffff18"></div>
<div><strong id="ledHex">#2563EB</strong><div class="small" id="ledMode">Màu tùy chỉnh</div></div></div>
<div class="field"><label>Chọn màu</label><input type="color" id="col" value="#2563eb" style="width:100%;height:48px;padding:5px"></div>
<div class="row">
<button class="swatch" data-color="#ff3b5c" style="background:#ff3b5c;width:34px;height:34px;padding:0" aria-label="Đỏ"></button>
<button class="swatch" data-color="#22c55e" style="background:#22c55e;width:34px;height:34px;padding:0" aria-label="Xanh lá"></button>
<button class="swatch" data-color="#3b82f6" style="background:#3b82f6;width:34px;height:34px;padding:0" aria-label="Xanh dương"></button>
<button class="swatch" data-color="#a855f7" style="background:#a855f7;width:34px;height:34px;padding:0" aria-label="Tím"></button>
<button class="swatch" data-color="#facc15" style="background:#facc15;width:34px;height:34px;padding:0" aria-label="Vàng"></button>
<button class="swatch" data-color="#ffffff" style="background:#ffffff;width:34px;height:34px;padding:0" aria-label="Trắng"></button>
</div>
<div class="field"><label>Độ sáng <span id="brightnessValue">30%</span></label><input type="range" id="ledBrightness" min="0" max="100" value="30"></div>
<div class="field"><label>Chân LED</label><select id="lp"><option>48</option><option>38</option></select></div>
<div class="row"><button class="primary" id="bled">Áp dụng màu</button><button id="boff">Tắt đèn</button><button id="bgame">Gaming / RGB</button><button id="bauto">Theo trạng thái</button></div></section>
</div>
</div>
<section class="card"><h3>🎛️ Nút điều khiển</h3>
<div class="grid three" style="margin-top:16px">
<button class="device-action" id="bres">↻<br><strong>Khởi động lại</strong><span class="small" style="display:block">Restart</span></button>
<button class="device-action" id="bwifi">⌁<br><strong>Kết nối Wi-Fi</strong><span class="small" style="display:block">Wi-Fi / BOOT</span></button>
<button class="device-action" id="bfac">⟲<br><strong>Đặt lại</strong><span class="small" style="display:block">Reset</span></button>
</div>
<div class="device-row" style="margin-top:15px"><div class="device-icon">●</div><div class="device-info"><strong>Trạng thái nút</strong><span class="small" id="buttonStatus">Chưa có thao tác</span></div></div></section>
<section class="card"><h2>Mật khẩu quản trị</h2>
<input id="np" type="password" placeholder="Mật khẩu mới, ít nhất 6 ký tự">
<button class="primary" id="bpw">Đổi mật khẩu</button></section>
</main>

<section class="card content" id="stage" hidden><h2 id="now"></h2><video id="player" controls playsinline></video></section>
<main class="content" id="t-flash" hidden>
<section class="card"><h2>Tải file lên Flash</h2>
<label class="drop">Chọn file<br><input id="ff" type="file"></label>
<progress id="fp_" max="100" value="0" hidden></progress>
<button class="primary" id="fb">Tải lên</button>
</section>
<section class="card"><h2>Thư viện Flash</h2>
<small id="fpath"></small><div id="ffiles"></div>
</section>
</main>

<main class="content" id="t-fun" hidden>
<section class="card"><h2>Tải file lên thẻ SD</h2>
<label class="drop">Chọn file<br><input id="sf" type="file"></label>
<progress id="sp" max="100" value="0" hidden></progress>
<button class="primary" id="sb">Tải lên</button>
</section>
<section class="card"><h2>Loa trên mạch</h2><div class="row"><button id="mstop">Dừng phát</button><span class="small">Âm lượng</span></div><input id="mvol" type="range" min="0" max="100" value="30"></section>
<section class="card"><h2>Thư viện thẻ SD</h2>
<small id="path"></small><div id="files"></div>
</section>
</main>

<main class="content" id="t-ai" hidden>
<div class="chat-shell">
<div class="chat-head"><div class="bot-avatar">✦</div><div><strong>Xiaozhi Assistant</strong><span class="small" id="ais">Chưa kết nối</span></div></div>
<div class="messages" id="ailog"></div>
<div class="composer"><div class="compose-wrap"><textarea id="aiq" rows="1" placeholder="Nhập tin nhắn cho Xiaozhi..."></textarea><button class="primary" id="aisend" aria-label="Gửi">➤</button></div></div>
</div>
</main>

<main class="content" id="t-cmd" hidden>
<p class="sub">Cắm cổng USB-OTG của mạch vào máy tính. Mỗi lần chỉ bật được một chế độ.</p>
<div class="grid two">
<div>
<section class="card"><label class="mode"><h2>💾 Ổ cứng lưu trữ</h2><input type="checkbox" class="tgl" data-m="1"></label>
<p class="small">Thẻ SD hiện ra trên máy tính như một ổ đĩa. Bấm Eject trên máy tính trước khi tắt.</p></section>
<section class="card"><label class="mode"><h2>🔐 USB Security</h2><input type="checkbox" class="tgl" data-m="3"></label>
<p class="small">Khóa bảo mật U2F. Mạch tự khởi động lại khi bật/tắt. Bấm nút BOOT để xác nhận đăng nhập.</p></section>
</div>
<div>
<section class="card"><label class="mode"><h2>⌨️ Bàn phím</h2><input type="checkbox" class="tgl" data-m="2"></label>
<p class="small">Nút Chrome và GitHub dùng cho Windows, hãy tắt gõ tiếng Việt trước khi bấm.</p>
<div class="pad"><span></span><button data-k="Up" disabled>Up</button><span></span><button data-k="Left" disabled>Left</button><button data-k="Enter" disabled>Enter</button><button data-k="Right" disabled>Right</button><button data-k="Audio -" disabled>Audio -</button><button data-k="Down" disabled>Down</button><button data-k="Audio +" disabled>Audio +</button><button data-k="Mute" disabled>Mute</button><button data-k="Light -" disabled>Light -</button><button data-k="Chrome" disabled>Chrome</button><button data-k="Light +" disabled>Light +</button><button data-k="GitHub" disabled>GitHub</button><button data-k="PhimHay" disabled>PhimHay</button></div></section>
</div>
</div>
</main>

<main class="content" id="t-update" hidden>
<div class="grid two">
<section class="card"><h2>Nạp firmware (OTA)</h2>
<input id="fw" type="file" accept=".bin">
<progress id="fp" max="100" value="0" hidden></progress>
<button class="primary" id="bota">Nạp firmware</button></section>
<section class="card"><h2>📋 Lịch sử nạp</h2>
<div id="hist" class="small">Chưa có hoạt động nào.</div>
</section>
</div>
</main>

</div></div>
<div id="msg" hidden><div class="box" id="mbox" role="alertdialog" aria-labelledby="mh" aria-describedby="mt">
<svg viewBox="0 0 96 96" aria-hidden="true"><circle class="ring" cx="48" cy="48" r="42"/><path class="mark" id="mk" pathLength="100"/></svg>
<h3 id="mh"></h3><p id="mt" aria-live="polite"></p><button class="primary" id="mx"></button></div></div>

<script>
const $=id=>document.getElementById(id);
let timer;
const KIND={ok:['Thành công','M28 50l14 14 27-30'],err:['Thất bại','M33 33l30 30M63 33L33 63'],info:['Thông báo','M48 27v26M48 68v1'],load:['Đang xử lý','']};
const hide=()=>{clearTimeout(timer);$('msg').hidden=true};
function say(t,k='info'){
  clearTimeout(timer);$('msg').hidden=true;
  $('mbox').className='box '+k;$('mh').textContent=KIND[k][0];$('mk').setAttribute('d',KIND[k][1]);
  $('mt').textContent=t;$('mx').textContent=k=='load'?'Ẩn':'Đóng';
  void $('mbox').offsetWidth;$('msg').hidden=false;
  if(k=='ok'||k=='info')timer=setTimeout(hide,2500);
}
const get=async u=>{const r=await fetch(u);if(!r.ok)throw 0;return r.json()};
async function post(u,d,quiet){
  if(!quiet)say('Vui lòng chờ','load');
  try{const r=await fetch(u,{method:'POST',body:new URLSearchParams(d)}),t=await r.text();
    if(!r.ok)say(t,'err');else if(!quiet)say(t,'ok')}
  catch(e){say('Mất kết nối với ESP, hãy thử lại','err')}
}
$('mx').onclick=hide;
$('msg').onclick=e=>{if(e.target==$('msg')&&!$('mbox').classList.contains('load'))hide()};
function el(tag,text,parent){const e=document.createElement(tag);e.textContent=text;parent.appendChild(e);return e}

$('toggleSide').onclick=()=>$('app').classList.toggle(innerWidth<=850?'mobile-open':'collapsed');
const tabs=document.querySelectorAll('nav button');
function show(t){
  if(!$('t-'+t))t='home';
  $('app').classList.remove('mobile-open');
  tabs.forEach(b=>{b.setAttribute('aria-selected',b.dataset.t==t);$('t-'+b.dataset.t).hidden=b.dataset.t!=t});
  $('ptitle').textContent=document.querySelector('nav [data-t='+t+'] .nav-text').textContent;
  history.replaceState(null,'','#'+t);
  stop();
  if(t=='flash')ls('/',1);
  if(t=='fun')ls('/');
  if(t=='cmd')usbState();
}
tabs.forEach(b=>b.onclick=()=>show(b.dataset.t));

async function info(){
  try{const d=await get('/api/info');$('info').textContent='';
    for(const k in d){const c=el('div','',$('info'));el('small',k,c);el('span',d[k],c)}
    const s=d['Trạng thái'];
    $('xmac').textContent=d.MAC;$('ntag').textContent=s;$('ntag').className='tag'+(s=='Đã kết nối'?' up':'');
    $('head').textContent=s+(d.IP!='-'?' tại '+d.IP:'');
    document.body.style.setProperty('--led',s=='Đã kết nối'?'#2ee59d':s=='Kết nối thất bại'?'#ff5470':'#ffb020');
  }catch(e){$('head').textContent='Mất kết nối với ESP';document.body.style.setProperty('--led','#ff5470')}
  setTimeout(info,3000);
}
async function scan(){
  say('Đang quét WiFi','load');
  try{const d=await get('/api/scan');
    if(d.scanning)return setTimeout(scan,1500);
    $('nets').length=0;$('nets').add(new Option('Chọn mạng',''));
    d.list.forEach(n=>$('nets').add(new Option(n.s+' ('+n.r+' dBm)',n.s)));
    say('Tìm thấy '+d.list.length+' mạng','ok');
  }catch(e){say('Quét thất bại, hãy thử lại','err')}
}
$('bscan').onclick=scan;
$('nets').onchange=()=>$('ssid').value=$('nets').value;
$('mode').onchange=()=>$('st').hidden=$('mode').value!='static';
$('bsave').onclick=()=>{const d={};['ssid','pass','mode','ip','gw','mask','dns'].forEach(i=>d[i]=$(i).value);post('/api/save',d)};
$('bpw').onclick=()=>post('/api/pass',{p:$('np').value});
$('btg').onclick=()=>post('/api/tg',{token:$('tgt').value,chat:$('tgc').value});

function stop(){const p=$('player');p.removeAttribute('src');p.load();$('stage').hidden=true}
async function ls(p,fl){
  const box=$(fl?'ffiles':'files'),m=fl?'&fs=flash':'';
  try{const r=await fetch('/api/ls?path='+encodeURIComponent(p)+m);
    if(!r.ok){box.textContent=await r.text();return}
    const d=await r.json();
    $(fl?'fpath':'path').textContent=p;box.textContent='';
    const row=text=>{const r=el('div','',box);r.className='file';el('span',text,r);return r};
    if(p!='/')el('button','Lên thư mục trên',row('')).onclick=()=>ls(p.slice(0,p.lastIndexOf('/'))||'/',fl);
    d.filter(f=>f.n!='_upload.tmp').forEach(f=>{
      const full=(p=='/'?'':p)+'/'+f.n,q=encodeURIComponent(full)+m;
      if(f.d){el('button','Mở',row(f.n+'/')).onclick=()=>ls(full,fl);return}
      const r=row(f.n);el('small',(f.s/1048576).toFixed(2)+' MB',r.firstChild);
      const open=()=>{$('stage').hidden=false;$('now').textContent=f.n;$('player').src='/api/video?path='+q;
        $('player').play().catch(()=>{});scrollTo({top:0,behavior:'smooth'})};
      if(/\.(mp4|webm)$/i.test(f.n))el('button','Xem video',r).onclick=open;
      if(/\.mp3$/i.test(f.n))el('button','Phát nhạc',r).onclick=fl?open:()=>post('/api/play',{path:full});
      el('a','Tải về',r).href='/api/dl?path='+q;
      el('button','Xóa',r).onclick=async()=>{if(!confirm('Xóa '+f.n+'?'))return;stop();await post('/api/rm'+(fl?'?fs=flash':''),{path:full});ls(p,fl)};
    });
    if(!box.children.length)el('p','Chưa có file nào.',box);
  }catch(e){box.textContent='Không đọc được bộ nhớ'}
}

function send(url,input,bar,done){
  const file=$(input).files[0];
  if(!file)return say('Chưa chọn file');
  const f=new FormData(),x=new XMLHttpRequest(),b=$(bar);f.append('f',file);
  x.open('POST',url);b.hidden=false;b.value=0;
  say('Đang tải lên 0%','load');
  x.upload.onprogress=e=>{b.value=e.loaded*100/e.total;$('mt').textContent='Đang tải lên '+Math.round(b.value)+'%'};
  x.onload=()=>{b.hidden=true;say(x.responseText,x.status<300?'ok':'err');done()};
  x.onerror=()=>{b.hidden=true;say('Mất kết nối, hãy thử lại','err')};
  x.send(f);
}
const note=(id,t)=>{const b=$(id);if(!b.dataset.n){b.textContent='';b.dataset.n=1}el('p',new Date().toLocaleTimeString('vi')+' · '+t,b)};
$('sb').onclick=()=>send('/api/up','sf','sp',()=>ls('/'));
$('fb').onclick=()=>send('/api/up?fs=flash','ff','fp_',()=>ls('/',1));
$('bota').onclick=()=>{const f=$('fw').files[0];send('/update','fw','fp',()=>note('hist','Đã gửi '+f.name))};
$('mstop').onclick=()=>post('/api/play',{path:''});
$('mvol').onchange=()=>post('/api/vol',{v:$('mvol').value},true);
document.querySelectorAll('.pick').forEach(r=>{r.onclick=()=>{const p=$(r.dataset.p);p.hidden=!p.hidden};r.onkeydown=e=>{if(e.key=='Enter')r.click()}});

const scaled=()=>$('col').value.slice(1).match(/../g).map(h=>Math.round(parseInt(h,16)*$('ledBrightness').value/100).toString(16).padStart(2,'0')).join('');
const led=(auto,color)=>post('/api/led',{pin:$('lp').value,auto:auto,color:color||scaled()});
function paint(){const c=$('col').value;$('ledPreview').style.background=c;$('ledPreview').style.boxShadow='0 0 28px '+c+'88';$('ledHex').textContent=c.toUpperCase();$('brightnessValue').textContent=$('ledBrightness').value+'%'}
$('col').oninput=$('ledBrightness').oninput=paint;
document.querySelectorAll('.swatch').forEach(b=>b.onclick=()=>{$('col').value=b.dataset.color;paint();$('ledMode').textContent='Màu tùy chỉnh';led(0)});
const pressed=t=>$('buttonStatus').textContent=t+' lúc '+new Date().toLocaleTimeString('vi');
$('bled').onclick=()=>{$('ledMode').textContent='Màu tùy chỉnh';led(0)};
$('bauto').onclick=()=>{$('ledMode').textContent='Theo trạng thái';led(1)};
$('boff').onclick=()=>{$('ledMode').textContent='Đang tắt';led(0,'000000')};
$('bgame').onclick=()=>{$('ledMode').textContent='Gaming / RGB';led(2)};
$('bres').onclick=()=>{if(confirm('Khởi động lại ESP32?')){pressed('Khởi động lại');post('/api/reset',{})}};
$('bwifi').onclick=()=>{pressed('Kết nối Wi-Fi');post('/api/wifi',{})};
$('bfac').onclick=()=>{if(confirm('Xóa cấu hình WiFi, IP và đưa mật khẩu quản trị về mặc định?')){pressed('Đặt lại');post('/api/factory',{})}};


const xz=async()=>{try{const r=await fetch('/api/mcp');if(r.ok)$('xzs').textContent='Trạng thái: '+await r.text()}catch(e){}};
$('bxz').onclick=async()=>{await post('/api/mcp',{url:$('xzu').value});$('xzu').value='';xz()};
setInterval(()=>{if(!$('p-xz').hidden){xz();aiState()}},2000);

function paintUsb(m){
  document.querySelectorAll('.tgl').forEach(c=>{const n=+c.dataset.m;c.checked=m==n;c.disabled=m!=0&&m!=n;c.closest('.card').classList.toggle('locked',c.disabled)});
  document.querySelectorAll('[data-k]').forEach(b=>b.disabled=m!=2);
}
async function usbState(){try{paintUsb((await get('/api/usb')).mode)}catch(e){}}
document.querySelectorAll('.tgl').forEach(c=>c.onchange=async()=>{
  await post('/api/usb',{m:c.checked?c.dataset.m:0},true);usbState()});
document.querySelectorAll('[data-k]').forEach(b=>b.onclick=()=>post('/api/key',{k:b.dataset.k},true));
setInterval(()=>{if(!$('t-cmd').hidden)usbState()},2000);

let last='';
async function aiState(){
  try{const d=await get('/api/ai');$('ais').textContent=$('xcode').textContent=d.st;
    const j=JSON.stringify(d.log);if(j==last)return;last=j;const box=$('ailog');box.textContent='';
    d.log.forEach(l=>{const me=/^(Bạn|Tôi)\s*:/i.test(l),m=el('div','',box);m.className='message'+(me?' user':'');
      el('div',me?'☺':'✦',m).className='msg-avatar';el('div',l.replace(/^[^:]{1,12}:\s*/,''),el('div','',m)).className='bubble'});
    box.scrollTop=box.scrollHeight}catch(e){}
}
$('bcode').onclick=async()=>{await post('/api/ai',{t:'xin chào'},true);aiState()};
$('aisend').onclick=async()=>{const t=$('aiq').value.trim();if(!t)return;$('aiq').value='';
  await post('/api/ai',{t:t},true);aiState()};
$('aiq').onkeydown=e=>{if(e.key=='Enter'&&!e.shiftKey){e.preventDefault();$('aisend').click()}};
setInterval(()=>{if(!$('t-ai').hidden)aiState()},1500);
show(location.hash.slice(1));
info();
</script></body></html>)HTML";
