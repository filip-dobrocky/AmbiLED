#pragma once

const char UI[] = R"HTML(<!doctype html>
<html><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>AmbiLED</title>
<style>
body{font:16px system-ui,sans-serif;background:#111;color:#eee;max-width:420px;margin:auto;padding:16px}
h1{font-size:1.4em;margin:.2em 0}fieldset{border:1px solid #333;border-radius:8px;margin:12px 0;padding:10px 14px}
legend{color:#aaa}label{display:flex;justify-content:space-between;align-items:center;margin:8px 0;gap:12px}
input[type=range]{flex:1}button{font-size:1.1em;width:100%;padding:12px;border-radius:8px;border:0}
#st{color:#999;font-size:.9em;line-height:1.5}
</style></head><body>
<h1>AmbiLED</h1>
<button id="power"></button>
<fieldset><legend>Light</legend>
<label>Brightness <input type="range" id="bri" min="1" max="255"></label>
<label>Auto colour (time of day) <input type="checkbox" id="auto"></label>
<label>Morning colour <input type="color" id="morning"></label>
<label>Evening colour <input type="color" id="evening"></label>
<label>Colour <input type="color" id="color"></label>
<label>Animation <select id="anim"><option>none</option><option>pulse</option><option>blobs</option></select></label>
</fieldset>
<fieldset><legend>Wake-up light</legend>
<label>Enabled <input type="checkbox" id="alarm"></label>
<label>At sunrise <input type="checkbox" id="alarmAuto"></label>
<label>Time <input type="time" id="alarmTime"></label>
<label>Ramp (min) <input type="number" id="ramp" min="1" max="120" style="width:5em"></label>
<label>Stay on afterwards <input type="checkbox" id="stayOn"></label>
<label>Then turn off <input type="checkbox" id="offAfter"></label>
<label>&hellip; after (min) <input type="number" id="offAfterMin" min="1" max="600" style="width:5em"></label>
</fieldset>
<fieldset><legend>Evening</legend>
<label>Turn off at night <input type="checkbox" id="nightOff"></label>
<label>Time <input type="time" id="nightOffTime"></label>
<label>Turn off before wake-up <input type="checkbox" id="offBefore"></label>
<label>&hellip; hours before <input type="number" id="offBeforeH" min="1" max="16" style="width:5em"></label>
</fieldset>
<div id="st"></div>
<script>
const $=id=>document.getElementById(id);let S={};
function show(s){S=s;
 $('power').textContent=s.on?'Turn off':'Turn on';$('power').style.background=s.on?'#fc8':'#444';
 for(const k of['bri','anim','alarmTime','ramp','offAfterMin','nightOffTime','offBeforeH'])if(document.activeElement!==$(k))$(k).value=s[k];
 for(const k of['color','morning','evening'])if(document.activeElement!==$(k))$(k).value='#'+s[k];
 for(const k of['auto','alarm','alarmAuto','stayOn','offAfter','nightOff','offBefore'])$(k).checked=!!s[k];
 $('color').disabled=!!s.auto;$('morning').disabled=$('evening').disabled=!s.auto;$('alarmTime').disabled=!!s.alarmAuto;$('offAfter').disabled=!s.stayOn;$('offAfterMin').disabled=!(s.stayOn&&s.offAfter);$('nightOffTime').disabled=!s.nightOff;$('offBefore').disabled=!s.alarm;$('offBeforeH').disabled=!(s.alarm&&s.offBefore);
 $('st').innerHTML=(s.synced?'Time '+s.time:'Time not synced')+(s.auto?' &middot; '+s.mix+'% morning':'')+'<br>Sunrise '+s.sunrise+
  ' &middot; sunset '+s.sunset+'<br>'+(s.alarmActive?'<b>Wake-up running</b>':s.alarm?'Next wake-up '+s.nextAlarm+(s.offBefore?', lights off at '+s.offBeforeTime:''):'Wake-up off');}
const set=q=>fetch('/set?'+q,{method:'POST'}).then(r=>r.json()).then(show);
const val=e=>e.type=='checkbox'?+e.checked:encodeURIComponent(e.value);
for(const k of['bri','auto','color','morning','evening','anim','alarm','alarmAuto','alarmTime','ramp','stayOn','offAfter','offAfterMin','nightOff','nightOffTime','offBefore','offBeforeH'])
 $(k).addEventListener('change',e=>set(k+'='+val(e.target)));
let pt=0;for(const k of['color','morning','evening'])$(k).addEventListener('input',e=>{const n=Date.now();
 if(n-pt>80){pt=n;fetch('/set?preview='+e.target.value.slice(1),{method:'POST'})}});
$('power').onclick=()=>set('on='+(S.on?0:1));
const poll=()=>fetch('/state').then(r=>r.json()).then(show).catch(()=>$('st').textContent='Offline');
poll();setInterval(poll,5000);
</script></body></html>)HTML";
