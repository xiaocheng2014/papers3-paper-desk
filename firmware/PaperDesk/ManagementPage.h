#pragma once

#include <Arduino.h>

namespace paperdesk {

inline constexpr char kManagementPage[] PROGMEM = R"HTML(
<!doctype html><html lang="zh-CN"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>PaperDesk</title><style>
:root{color-scheme:light;--ink:#181817;--paper:#eeeae0;--card:#fffdf8;--line:#c9c2b4;--muted:#68645d;--ok:#196b36;--bad:#9e2c28}
*{box-sizing:border-box}body{margin:0;background:var(--paper);color:var(--ink);font-family:system-ui,-apple-system,"PingFang SC",sans-serif}
main{max-width:760px;margin:auto;padding:26px 16px 60px}h1{font:700 44px Georgia,serif;margin:0}.sub{color:var(--muted);margin:3px 0 22px}
.card{background:var(--card);border:1px solid var(--line);border-radius:16px;padding:20px;margin:14px 0;box-shadow:0 7px 22px #0000000a}.status{padding:12px;border-left:4px solid #555;background:#f6f5f1;white-space:pre-wrap}.ok{border-color:var(--ok)}.bad{border-color:var(--bad)}.disabled{opacity:.55}
label{display:block;font-weight:650;margin:13px 0 6px}input,select,textarea,button{font:inherit;border:1px solid #aaa;border-radius:9px;padding:11px;background:white}input,select,textarea{width:100%}textarea{min-height:132px;resize:vertical}button{cursor:pointer;font-weight:650}.primary{width:100%;margin-top:16px;background:#222;color:white;border-color:#222}.secondary{width:100%;margin-top:12px}
.modes{display:grid;grid-template-columns:repeat(3,1fr);gap:9px}.mode{padding:13px}.mode.active{background:#222;color:#fff}.grid{display:grid;grid-template-columns:1fr 1fr;gap:14px}.wide{grid-column:1/-1}.todo-add{display:flex;gap:8px}.todo-add input{flex:1}.todo-list{list-style:none;padding:0;margin:12px 0}.todo-list li{display:grid;grid-template-columns:1fr auto;gap:8px;align-items:center;padding:10px 0;border-bottom:1px solid #ddd}.done{text-decoration:line-through;color:#888}.todo-actions{display:flex;gap:4px}.todo-actions button{padding:7px 9px}.template-box{margin-top:22px;padding-top:18px;border-top:1px solid var(--line)}.template-list{display:grid;gap:9px;margin:10px 0}.template-item{display:grid;grid-template-columns:auto 1fr auto;gap:10px;align-items:start;padding:12px;border:1px solid var(--line);border-radius:10px;background:#fff}.template-pick{width:auto;margin-top:4px}.template-title{font-weight:700}.template-lines{margin:5px 0 0;padding-left:20px;color:var(--muted)}.template-edit{display:flex;gap:5px}.template-edit button{padding:6px 8px}.template-form{margin-top:16px;padding:14px;border-radius:11px;background:#f4f1e9}.form-actions{display:flex;gap:8px}.form-actions button{flex:1;margin-top:12px}.hint,small{color:var(--muted)}.photo-status{margin-top:8px}.photo-preview{display:none;width:120px;height:120px;margin-top:10px;border:1px solid var(--line)}
@media(max-width:560px){h1{font-size:37px}.grid{grid-template-columns:1fr}.modes{grid-template-columns:1fr}.todo-list li{grid-template-columns:1fr}.template-item{grid-template-columns:auto 1fr}.template-edit{grid-column:2}}
</style></head><body><main><h1>PaperDesk</h1><p class="sub">水墨屏桌面信息终端</p><div id="status" class="status">正在读取设备状态…</div>
<section id="provision" class="card" hidden><h2>添加 Wi-Fi</h2><label>网络</label><select id="ssid"><option>正在扫描…</option></select><label>密码</label><input id="password" type="password" maxlength="63" placeholder="开放网络可留空"><button id="connect" class="primary">添加并连接</button><small>仅支持 2.4 GHz；成功后加入已保存网络，不会覆盖其他 Wi-Fi。</small></section>
<section id="login" class="card" hidden><h2>管理登录</h2><label>管理密码</label><input id="admin-password" type="password" autocomplete="current-password"><button id="login-button" class="primary">登录</button><small>密码只保留在当前浏览器会话。</small></section>
<div id="dashboard" hidden><section class="card"><h2>竖屏默认内容</h2><p class="hint">设备主菜单可进入天气时钟、工牌或 Todo，网页也可预先配置内容。</p><div class="modes"><button class="mode" data-mode="badge">工牌</button><button class="mode" data-mode="todo">Todo</button></div></section>
<section class="card"><h2>横屏天气时钟</h2><label>天气城市</label><input id="weather-city" maxlength="64" placeholder="例如：合肥 或 Hefei"><button id="save-weather" class="primary">保存并刷新天气</button><div class="form-actions"><button id="auto-weather" type="button">按网络自动定位</button><button id="phone-weather" type="button">使用手机精确定位</button></div><small id="weather-status">首次配网后会按公网 IP 自动定位；也可授权手机定位进行校准。</small></section>
<section class="card"><h2>工牌</h2><div class="grid"><div><label>姓名</label><input id="badge-name" maxlength="48"></div><div><label>职务</label><input id="badge-role" maxlength="64"></div><div><label>公司</label><input id="badge-company" maxlength="64"></div><div><label>编号</label><input id="badge-number" maxlength="32"></div><div class="wide"><label>联系方式</label><input id="badge-contact" maxlength="96"></div><div><label>排版</label><select id="badge-layout"><optgroup label="带照片"><option value="0">A · 经典居中</option><option value="1">B · 非对称编辑</option></optgroup><optgroup label="无需照片"><option value="2">C · 正式证件</option><option value="3">D · 现代左栏</option><option value="4">E · 大字极简</option><option value="5">F · 信息表格</option></optgroup></select></div><div id="photo-field"><label>照片（仅 A、B 样式使用）</label><input id="badge-photo" type="file" accept="image/*"><canvas id="photo-preview" class="photo-preview" width="240" height="240"></canvas><div id="photo-status" class="photo-status hint">页面会自动裁剪并转换为 16 级灰度。</div></div></div><button id="save-badge" class="primary">保存工牌</button></section>
<section class="card"><h2>Todo</h2><div class="todo-add"><input id="todo-text" maxlength="96" placeholder="添加单条待办"><button id="add-todo">添加</button></div><ul id="todo-list" class="todo-list"></ul><small>屏幕上点待办左侧方框后，会弹出二次确认。</small><div class="template-box"><h3>Todo 模板</h3><p class="hint">模板库与模板条目数不设固定上限。勾选一个或多个模板，可把其中的全部条目一次导入当前 Todo。</p><div id="template-list" class="template-list"></div><button id="import-templates" class="primary">导入已勾选模板</button><div class="template-form"><input id="template-id" type="hidden" value="0"><label>模板名称</label><input id="template-name" maxlength="48" placeholder="例如：每日晨间检查"><label>模板条目</label><textarea id="template-items" placeholder="每行一条&#10;查看今日安排&#10;处理重要邮件&#10;整理桌面"></textarea><div class="form-actions"><button id="save-template">保存模板</button><button id="cancel-template" type="button">取消编辑</button></div></div></div></section>
<section class="card"><h2>解锁密码</h2>
  <form id="unlock-pin-form">
    <div class="grid">
      <div><label for="unlock-pin-enabled">右滑解锁时</label><select id="unlock-pin-enabled"><option value="0">直接解锁</option><option value="1">要求密码</option></select></div>
      <div><label for="unlock-pin-value">4 位数字密码</label><input id="unlock-pin-value" type="password" inputmode="numeric" maxlength="4" pattern="[0-9]{4}" autocomplete="new-password"></div>
    </div>
    <p id="unlock-pin-hint" class="hint">忘记密码时，可通过已开启的 Web 管理修改或关闭。</p>
    <button id="unlock-pin-save" class="primary" disabled>保存解锁设置</button>
    <p id="unlock-pin-status" class="hint" role="status"></p>
  </form>
</section>
<section class="card"><h2>自选股票</h2>
  <form id="stock-form">
    <div class="grid">
      <div><label for="stock-top">左侧股票</label><input id="stock-top" maxlength="8" autocomplete="off" placeholder="例如 600519"></div>
      <div><label for="stock-bottom">右侧股票</label><input id="stock-bottom" maxlength="8" autocomplete="off" placeholder="例如 000001"></div>
    </div>
    <p class="hint">支持沪深 A 股。留空并保存可移除对应股票。</p>
    <button id="stock-save" class="primary" disabled>保存自选</button>
    <p id="stock-status" class="hint" role="status"></p>
  </form>
</section>
<section class="card"><button id="reset" class="secondary">清除全部 Wi-Fi 并重新配网</button></section></div></main>
<script>
const $=s=>document.querySelector(s),statusBox=$('#status'),provision=$('#provision'),login=$('#login'),dashboard=$('#dashboard');let appLoaded=false,templatesLoaded=false,templateCache=[],lastTodoRevision=-1,adminKey=sessionStorage.getItem('paperdesk-key')||'',savedPhoto=false;
async function apiFetch(url,opt={}){const headers={...(opt.headers||{})};if(adminKey)headers['X-PaperDesk-Key']=adminKey;const r=await fetch(url,{...opt,headers});if(r.status===401&&url!=='/api/login'){adminKey='';sessionStorage.removeItem('paperdesk-key');login.hidden=false;dashboard.hidden=true;throw new Error('管理密码已失效，请重新登录。')}return r}
async function post(url,data={}){const r=await apiFetch(url,{method:'POST',headers:{'Content-Type':'application/x-www-form-urlencoded'},body:new URLSearchParams(data)});if(!r.ok)throw new Error(await r.text());return r}
let stockSelectionLoaded=false,stockSelectionLoading=false;
let unlockPinLoaded=false;
function fillUnlockPinSettings(settings){
  $('#unlock-pin-enabled').value=settings.unlockPinEnabled?'1':'0';
  $('#unlock-pin-value').placeholder=settings.unlockPinConfigured?'留空保留已设密码':'首次开启时填写';
  $('#unlock-pin-save').disabled=false;
  unlockPinLoaded=true;
}
$('#unlock-pin-form').onsubmit=async e=>{
  e.preventDefault();
  const button=$('#unlock-pin-save'),input=$('#unlock-pin-value'),status=$('#unlock-pin-status');
  if(button.disabled)return;
  button.disabled=true;
  status.textContent='正在保存…';
  try{
    const r=await post('/api/device/unlock-pin',{enabled:$('#unlock-pin-enabled').value,pin:input.value});
    input.value='';
    const saved=await r.json();
    fillUnlockPinSettings(saved);
    status.textContent=saved.unlockPinEnabled?'已开启，右滑后需要输入密码。':'已关闭，右滑即可解锁。';
  }catch(e){status.textContent=e.message}
  finally{button.disabled=false}
};
function fillStocks(selection){$('#stock-top').value=selection.top;$('#stock-bottom').value=selection.bottom}
async function loadStocks(){
  if(stockSelectionLoaded||stockSelectionLoading||dashboard.hidden)return;
  stockSelectionLoading=true;
  try{
    const r=await apiFetch('/api/stocks',{cache:'no-store'});
    if(!r.ok)throw new Error(await r.text());
    fillStocks(await r.json());
    stockSelectionLoaded=true;
    $('#stock-save').disabled=false;
    $('#stock-status').textContent='';
  }catch(e){$('#stock-status').textContent=e.message}
  finally{stockSelectionLoading=false}
}
$('#stock-form').onsubmit=async e=>{
  e.preventDefault();
  const button=$('#stock-save'),status=$('#stock-status');
  if(button.disabled)return;
  button.disabled=true;
  status.textContent='正在保存…';
  try{
    const r=await post('/api/stocks',{top:$('#stock-top').value,bottom:$('#stock-bottom').value});
    fillStocks(await r.json());
    status.textContent='已保存。打开设备的「自选股票」页面查看分时走势。';
  }catch(e){status.textContent=e.message}
  finally{button.disabled=false}
};
async function loadNetworks(){try{const d=await(await fetch('/api/networks')).json(),s=$('#ssid');s.textContent='';d.networks.forEach(n=>{const o=document.createElement('option');o.value=n.ssid;o.textContent=`${n.ssid} (${n.rssi} dBm)${n.open?' · 开放':''}`;s.appendChild(o)});if(!d.networks.length)s.add(new Option('未发现网络，请刷新页面',''))}catch(e){statusBox.textContent='扫描失败：'+e.message}}
function renderTodos(items){const list=$('#todo-list');list.textContent='';items.forEach((item,i)=>{const li=document.createElement('li'),text=document.createElement('span'),actions=document.createElement('div');text.textContent=(item.completed?'✓ ':'○ ')+item.text;text.className=item.completed?'done':'';actions.className='todo-actions';[['↑','up'],['↓','down'],[item.completed?'恢复':'完成','toggle'],['删除','delete']].forEach(([label,act])=>{const b=document.createElement('button');b.textContent=label;b.dataset.id=item.id;b.dataset.act=act;b.disabled=(act==='up'&&i===0)||(act==='down'&&i===items.length-1);actions.appendChild(b)});li.append(text,actions);list.appendChild(li)})}
async function reloadTodos(){const all=[];let offset=0;do{const r=await apiFetch('/api/todos?offset='+offset,{cache:'no-store'});if(!r.ok)throw new Error(await r.text());const d=await r.json();all.push(...d.todos);if(d.nextOffset===null)break;offset=d.nextOffset}while(true);renderTodos(all)}
function renderTemplates(items){const list=$('#template-list'),selected=new Set([...list.querySelectorAll('.template-pick:checked')].map(x=>x.value));list.textContent='';if(!items.length){const p=document.createElement('p');p.className='hint';p.textContent='还没有模板，请在下方创建。';list.appendChild(p);return}items.forEach(t=>{const box=document.createElement('div'),pick=document.createElement('input'),body=document.createElement('div'),title=document.createElement('div'),lines=document.createElement('ol'),actions=document.createElement('div');box.className='template-item';pick.type='checkbox';pick.className='template-pick';pick.value=t.id;pick.checked=selected.has(String(t.id));title.className='template-title';title.textContent=t.name;lines.className='template-lines';t.items.forEach(v=>{const li=document.createElement('li');li.textContent=v;lines.appendChild(li)});body.append(title,lines);actions.className='template-edit';[['编辑','edit'],['删除','delete']].forEach(([label,act])=>{const b=document.createElement('button');b.textContent=label;b.dataset.id=t.id;b.dataset.act=act;actions.appendChild(b)});box.append(pick,body,actions);list.appendChild(box)})}
async function reloadTemplates(){const all=[];let offset=0;do{const r=await apiFetch('/api/todo-templates?offset='+offset,{cache:'no-store'});if(!r.ok)throw new Error(await r.text());const d=await r.json();all.push(...d.templates);if(d.nextOffset===null)break;offset=d.nextOffset}while(true);templateCache=all;templatesLoaded=true;renderTemplates(all)}
function syncPhotoUi(){const usesPhoto=Number($('#badge-layout').value)<2,field=$('#photo-field'),input=$('#badge-photo');field.classList.toggle('disabled',!usesPhoto);input.disabled=!usesPhoto;if(!usesPhoto){$('#photo-preview').style.display='none';$('#photo-status').textContent='当前为纯文字样式，无需上传照片。'}else{$('#photo-status').textContent=savedPhoto?'已保存照片，可重新选择替换。':'尚未上传照片；请选择照片后再使用此样式。'}}
async function loadApp(fill=false){const r=await apiFetch('/api/app',{cache:'no-store'});if(!r.ok)return;const d=await r.json();if(fill||!unlockPinLoaded)fillUnlockPinSettings(d.settings);document.querySelectorAll('.mode').forEach(b=>b.classList.toggle('active',b.dataset.mode===d.mode));if(fill||d.todoRevision!==lastTodoRevision){await reloadTodos();lastTodoRevision=d.todoRevision}if(fill||!templatesLoaded)await reloadTemplates();savedPhoto=d.badge.hasPhoto;if(fill||!appLoaded){$('#badge-name').value=d.badge.name;$('#badge-role').value=d.badge.role;$('#badge-company').value=d.badge.company||'';$('#badge-number').value=d.badge.number||'';$('#badge-contact').value=d.badge.contact;$('#badge-layout').value=d.badge.layout;$('#weather-city').value=d.weather?.city||'';appLoaded=true}const w=d.weather||{},source={ip:'网络定位',phone:'手机定位',manual:'手动设置'}[w.locationSource]||'';$('#weather-status').textContent=w.valid?`天气已更新：${w.resolvedCity||w.city}${source?' · '+source:''}`:(w.error||'天气来自 Open-Meteo，无需 API Key。首次配网会自动定位。');syncPhotoUi()}
async function update(){try{const d=await(await fetch('/api/status',{cache:'no-store'})).json();statusBox.className='status '+(d.connected?'ok':(d.error?'bad':''));statusBox.textContent=d.connected?`已连接 ${d.ssid}\n管理地址：http://${d.ip}/${d.apSsid?'\n配网热点：'+d.apSsid:''}`:`状态：${d.state}${d.apSsid?'\n热点：'+d.apSsid:''}${d.error?'\n'+d.error:''}`;provision.hidden=!d.apSsid;login.hidden=!d.connected||!!adminKey;dashboard.hidden=!d.connected||!adminKey;if(d.apSsid&&!window.scanned){window.scanned=true;loadNetworks()}if(d.connected&&adminKey){loadStocks();loadApp(false).catch(()=>{})}}catch(e){statusBox.textContent='等待设备连接…'}}
$('#connect').onclick=async()=>{statusBox.textContent='正在连接，请稍候…';try{await post('/api/connect',{ssid:$('#ssid').value,password:$('#password').value})}catch(e){statusBox.className='status bad';statusBox.textContent=e.message}};
$('#login-button').onclick=async()=>{const password=$('#admin-password').value;try{const r=await fetch('/api/login',{method:'POST',headers:{'Content-Type':'application/x-www-form-urlencoded'},body:new URLSearchParams({password})});if(!r.ok)throw new Error(await r.text());adminKey=password;sessionStorage.setItem('paperdesk-key',password);login.hidden=true;dashboard.hidden=false;await loadApp(true)}catch(e){alert(e.message)}};
document.querySelectorAll('.mode').forEach(b=>b.onclick=async()=>{await post('/api/mode',{mode:b.dataset.mode});await loadApp()});
$('#save-weather').onclick=async()=>{try{$('#weather-status').textContent='正在查询城市并获取天气…';await post('/api/weather',{city:$('#weather-city').value.trim()});await loadApp()}catch(e){alert(e.message)}};
async function locateWeatherByNetwork(prefix=''){try{$('#weather-status').textContent=(prefix?prefix+'；':'')+'正在按公网 IP 定位…';const r=await post('/api/weather/auto-location'),d=await r.json();$('#weather-city').value=d.city||'';$('#weather-status').textContent=`已定位到 ${d.city||'当前位置'}，正在更新天气…`}catch(e){$('#weather-status').textContent='网络自动定位失败：'+e.message}}
$('#auto-weather').onclick=()=>locateWeatherByNetwork();
$('#phone-weather').onclick=()=>{const status=$('#weather-status');if(!navigator.geolocation){locateWeatherByNetwork('当前浏览器不支持定位，已改用网络定位');return}status.textContent='请在浏览器提示中允许位置权限…';navigator.geolocation.getCurrentPosition(async p=>{try{status.textContent='已取得坐标，正在识别城市…';const r=await post('/api/weather/location',{latitude:p.coords.latitude.toFixed(6),longitude:p.coords.longitude.toFixed(6)}),d=await r.json();$('#weather-city').value=d.city||'当前位置';status.textContent=`手机定位成功：${d.city||'当前位置'}，正在更新天气…`}catch(e){status.textContent='手机定位保存失败：'+e.message}},()=>locateWeatherByNetwork(window.isSecureContext?'手机定位被拒绝，已改用网络定位':'局域网 HTTP 无法调用手机定位，已改用网络定位'),{enableHighAccuracy:true,timeout:12000,maximumAge:300000})};
$('#badge-layout').onchange=syncPhotoUi;
$('#save-badge').onclick=async()=>{try{await post('/api/badge',{name:$('#badge-name').value,role:$('#badge-role').value,company:$('#badge-company').value,number:$('#badge-number').value,contact:$('#badge-contact').value,layout:$('#badge-layout').value});statusBox.textContent='工牌已保存并刷新屏幕。';await loadApp()}catch(e){alert(e.message)}};
$('#add-todo').onclick=async()=>{const t=$('#todo-text');if(!t.value.trim())return;try{await post('/api/todos/add',{text:t.value.trim()});t.value='';await loadApp()}catch(e){alert(e.message)}};
$('#todo-list').onclick=async e=>{const b=e.target.closest('button');if(!b)return;const id=b.dataset.id,act=b.dataset.act;try{if(act==='delete')await post('/api/todos/delete',{id});else if(act==='toggle')await post('/api/todos/toggle',{id});else await post('/api/todos/move',{id,direction:act==='up'?-1:1});await loadApp()}catch(err){alert(err.message)}};
function clearTemplateForm(){$('#template-id').value='0';$('#template-name').value='';$('#template-items').value=''}
$('#save-template').onclick=async()=>{const name=$('#template-name').value.trim(),items=$('#template-items').value;if(!name||!items.trim()){alert('请填写模板名称和至少一条待办。');return}try{await post('/api/todo-templates/save',{id:$('#template-id').value,name,items});clearTemplateForm();await reloadTemplates()}catch(e){alert(e.message)}};
$('#cancel-template').onclick=clearTemplateForm;
$('#template-list').onclick=async e=>{const b=e.target.closest('button');if(!b)return;const id=Number(b.dataset.id),act=b.dataset.act;try{if(act==='delete'){if(!confirm('确定删除这个模板？'))return;await post('/api/todo-templates/delete',{id});clearTemplateForm();await reloadTemplates();return}const t=templateCache.find(x=>x.id===id);if(t){$('#template-id').value=t.id;$('#template-name').value=t.name;$('#template-items').value=t.items.join('\n');$('#template-name').scrollIntoView({behavior:'smooth',block:'center'})}}catch(err){alert(err.message)}};
$('#import-templates').onclick=async()=>{const ids=[...document.querySelectorAll('.template-pick:checked')].map(x=>x.value);if(!ids.length){alert('请先勾选至少一个模板。');return}try{const r=await post('/api/todos/import',{ids:ids.join(',')}),d=await r.json();alert(`已导入 ${d.imported} 条待办。`);await loadApp()}catch(e){alert(e.message)}};
async function decodePhoto(file){if(window.createImageBitmap){try{return await createImageBitmap(file)}catch(e){}}return await new Promise((resolve,reject)=>{const url=URL.createObjectURL(file),img=new Image;img.onload=()=>{URL.revokeObjectURL(url);resolve(img)};img.onerror=()=>{URL.revokeObjectURL(url);reject(new Error('当前浏览器无法解码该格式，请改用 JPG/PNG 或先截图'))};img.src=url})}
$('#badge-photo').onchange=async e=>{const file=e.target.files[0];if(!file)return;const msg=$('#photo-status'),c=$('#photo-preview'),n=240;msg.textContent='正在自动裁剪并转换为 16 级灰度…';try{if(file.size>20*1024*1024)throw new Error('图片超过 20 MB');const bmp=await decodePhoto(file),sw=bmp.width||bmp.naturalWidth,sh=bmp.height||bmp.naturalHeight;if(!sw||!sh)throw new Error('无法读取图片尺寸');const x=c.getContext('2d',{willReadFrequently:true}),scale=Math.max(n/sw,n/sh),w=sw*scale,h=sh*scale;x.clearRect(0,0,n,n);x.drawImage(bmp,(n-w)/2,(n-h)/2,w,h);if(bmp.close)bmp.close();const image=x.getImageData(0,0,n,n),gray=new Float32Array(n*n),out=new Uint8Array(n*n);for(let i=0;i<gray.length;i++){const p=i*4;gray[i]=image.data[p]*.299+image.data[p+1]*.587+image.data[p+2]*.114}for(let y=0;y<n;y++)for(let xx=0;xx<n;xx++){const i=y*n+xx,old=gray[i],v=Math.max(0,Math.min(255,Math.round(old/17)*17)),err=old-v,p=i*4;out[i]=v;image.data[p]=image.data[p+1]=image.data[p+2]=v;image.data[p+3]=255;if(xx+1<n)gray[i+1]+=err*7/16;if(y+1<n){if(xx)gray[i+n-1]+=err*3/16;gray[i+n]+=err*5/16;if(xx+1<n)gray[i+n+1]+=err/16}}x.putImageData(image,0,0);c.style.display='block';msg.textContent='转换完成，正在上传 240×240 灰度图…';const form=new FormData;form.append('photo',new Blob([out],{type:'application/octet-stream'}),'badge.gray');const r=await apiFetch('/api/badge/photo',{method:'POST',body:form});if(!r.ok)throw new Error(await r.text());msg.textContent='转换并上传成功，以上是水墨屏照片预览。';await loadApp()}catch(err){msg.textContent='照片处理失败：'+(err&&err.message?err.message:String(err))}};
$('#reset').onclick=async()=>{if(confirm('确定清除全部已保存 Wi-Fi 并重启配网？')){await post('/api/reset-wifi');statusBox.textContent='设备正在重启…'}};
update();setInterval(update,3000);
</script></body></html>
)HTML";

}  // namespace paperdesk
