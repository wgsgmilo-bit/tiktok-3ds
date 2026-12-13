// Page the phone opens. Served by the 3DS, so the phone stays on the same
// origin and can POST pictures back without any app.
#pragma once

// the page the phone opens; kept small on purpose
static const char cast_page[] =
    "<!doctype html><html><head><meta charset=utf-8>"
    "<meta name=viewport content='width=device-width,initial-scale=1'>"
    "<title>Cast to 3DS</title><style>"
    "body{margin:0;padding:18px;background:#000;color:#eee;font:16px/1.5 sans-serif;text-align:center}"
    "h1{font-size:22px;margin:0 0 4px}p{color:#999;font-size:14px}"
    "video{width:100%;max-width:380px;border-radius:10px;background:#111;margin:10px 0}"
    "label{display:block;padding:14px;border:1px solid #333;border-radius:10px;margin:12px 0;color:#fff}"
    "input{display:none}button{padding:14px 22px;border:0;border-radius:12px;background:#fe2c55;"
    "color:#fff;font-size:17px;font-weight:700;margin:6px 4px}"
    "#st{color:#25f4ee;font-size:14px;margin-top:10px}</style></head><body>"
    "<h1>Cast to 3DS</h1><p>Pick one video. This phone sends pictures to the console.</p>"
    "<label>1. Pick a video<input type=file id=f accept='video/*'></label>"
    "<video id=v playsinline muted loop></video>"
    "<div><button id=go>2. Play on the 3DS</button><button id=stop>Stop</button></div>"
    "<div id=st>ready</div>"
    "<script>"
    "var v=document.getElementById('v'),f=document.getElementById('f'),st=document.getElementById('st');"
    "var cv=document.createElement('canvas'),cx=cv.getContext('2d'),on=false,busy=false,n=0;"
    "cv.width=400;cv.height=240;"
    "f.onchange=function(){var u=URL.createObjectURL(f.files[0]);v.src=u;v.load();st.textContent='video loaded, press play';};
"
    "function shot(){if(!on||busy||v.readyState<2)return;busy=true;"
    "var s=Math.min(400/v.videoWidth,240/v.videoHeight),w=v.videoWidth*s,h=v.videoHeight*s;"
    "cx.fillStyle='#000';cx.fillRect(0,0,400,240);cx.drawImage(v,(400-w)/2,(240-h)/2,w,h);"
    "cv.toBlob(function(b){fetch('/f',{method:'POST',body:b}).then(function(){busy=false;n++;st.textContent=n+' pictures sent';},function(){busy=false;});},'image/jpeg',0.55);}"
    "document.getElementById('go').onclick=function(){on=true;v.play();st.textContent='sending pictures';};"
    "document.getElementById('stop').onclick=function(){on=false;v.pause();st.textContent='stopped';};"
    "setInterval(shot,83);"
    "</script></body></html>";
