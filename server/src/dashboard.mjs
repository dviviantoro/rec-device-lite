export const DASHBOARD_HTML = `<!doctype html>
<html lang="en"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>REC test server</title>
<style>
  :root{--bg:#0f1419;--card:#18202a;--line:#2a3542;--fg:#e6edf3;--mute:#8b98a5;--ok:#3fb950;--warn:#d29922;--acc:#58a6ff}
  *{box-sizing:border-box}body{margin:0;background:var(--bg);color:var(--fg);font:15px/1.4 system-ui,sans-serif}
  header{padding:14px 18px;border-bottom:1px solid var(--line);display:flex;gap:12px;align-items:baseline;flex-wrap:wrap}
  h1{font-size:18px;margin:0}header span{color:var(--mute);font-size:13px}header a{color:var(--acc);font-size:13px;margin-left:auto}
  main{padding:16px;display:grid;gap:14px;grid-template-columns:repeat(auto-fill,minmax(320px,1fr))}
  .card{background:var(--card);border:1px solid var(--line);border-radius:10px;padding:14px}
  .top{display:flex;justify-content:space-between;align-items:center;margin-bottom:10px}
  .name{font-weight:600;font-size:16px}.pill{font-size:12px;padding:2px 8px;border-radius:99px;border:1px solid var(--line);color:var(--mute)}
  .pill.on{color:var(--ok);border-color:var(--ok)}.pill.stale{color:var(--warn);border-color:var(--warn)}
  .grid{display:grid;grid-template-columns:repeat(3,1fr);gap:8px;margin-bottom:10px}
  .m b{display:block;font-size:20px;font-variant-numeric:tabular-nums}.m small{color:var(--mute);font-size:12px}
  svg{width:100%;height:70px;display:block;background:#121920;border-radius:6px}
  .foot{margin-top:8px;color:var(--mute);font-size:12px;display:flex;justify-content:space-between}
  .empty{padding:40px;text-align:center;color:var(--mute);grid-column:1/-1}
  code{background:#121920;padding:2px 6px;border-radius:4px}
</style></head><body>
<header><h1>REC test server</h1><span id="sub">waiting for data…</span><a href="/app/">Open the pairing web app</a></header>
<main id="main"><div class="empty">No device has reported yet.<br>Pair a device, or run <code>npm run sample</code> in <code>server/</code>.</div></main>
<script>
const $=(s)=>document.querySelector(s);
const esc=(t)=>String(t).replace(/[&<>"']/g,(c)=>'&#'+c.charCodeAt(0)+';');
const fmt=(x,d=1)=>Number.isFinite(x)?x.toFixed(d):'–';
function ago(ms){const s=Math.max(0,Math.round((Date.now()-ms)/1000));return s<60?s+' s ago':s<3600?Math.round(s/60)+' min ago':Math.round(s/3600)+' h ago';}
function spark(rs){
  if(rs.length<2)return '<svg></svg>';
  const ps=rs.map(r=>r.p),lo=Math.min(...ps,0),hi=Math.max(...ps,1),W=300,H=70;
  const pts=ps.map((p,i)=>((i/(ps.length-1))*W).toFixed(1)+','+(H-4-((p-lo)/(hi-lo))*(H-8)).toFixed(1)).join(' ');
  return '<svg viewBox="0 0 '+W+' '+H+'" preserveAspectRatio="none"><polyline fill="none" stroke="#58a6ff" stroke-width="1.5" points="'+pts+'"/></svg>';
}
async function tick(){
  try{
    const {devices}=await (await fetch('/api/devices')).json();
    if(!devices.length){return;}
    const cards=await Promise.all(devices.map(async d=>{
      const {readings}=await (await fetch('/api/readings?id='+encodeURIComponent(d.id)+'&limit=120')).json();
      const l=d.latest,age=(Date.now()-d.lastSeen)/1000,on=age<30;
      return '<div class="card"><div class="top"><span class="name"></span><span class="pill '+(on?'on':'stale')+'">'+(on?'online':'quiet')+'</span></div>'+
      (l?'<div class="grid"><div class="m"><b>'+fmt(l.v)+'</b><small>V</small></div><div class="m"><b>'+fmt(l.i,2)+'</b><small>A</small></div><div class="m"><b>'+fmt(l.p,0)+'</b><small>W</small></div>'+
      '<div class="m"><b>'+fmt(l.e_wh/1000,2)+'</b><small>kWh</small></div><div class="m"><b>'+fmt(l.f)+'</b><small>Hz</small></div><div class="m"><b>'+fmt(l.pf,2)+'</b><small>PF</small></div></div>'+spark(readings):'<div class="empty">hello received, no readings yet</div>')+
      '<div class="foot"><span>fw '+esc(d.fw||'?')+' · '+(d.rssi?d.rssi+' dBm':'')+' · '+d.count+' stored</span><span>'+ago(d.lastSeen)+'</span></div></div>';
    }));
    $('#main').innerHTML=cards.join('');
    document.querySelectorAll('.name').forEach((el,i)=>{el.textContent=devices[i].id;});   // textContent: ids are device supplied
    $('#sub').textContent=devices.length+' device'+(devices.length>1?'s':'');
  }catch(e){$('#sub').textContent='server not reachable';}
}
tick();setInterval(tick,3000);
</script></body></html>`;
