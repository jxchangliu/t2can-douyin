(()=>{
const $id=id=>document.getElementById(id),busy=new Set(),lastRead=new Map();
let profile={},epoch=0,refreshing=false,toolsMessage='';
const notice=text=>{const el=$id('toolsStatus');if(el)el.textContent=text};
async function request(url,method='GET'){
 const controller=new AbortController();
 const timer=setTimeout(()=>controller.abort(),8000);
 try{
  const r=await fetch(url,{method,signal:controller.signal,cache:'no-store'});
  const data=await r.json().catch(()=>null);
  return {ok:r.ok&&!!data&&data.ok!==false&&!data.error,status:r.status,data};
 }catch(e){return {ok:false,status:0}}finally{clearTimeout(timer)}
}
async function jget(url){const res=await request(url);return res.ok?res.data:null}
const jpost=url=>request(url,'POST');
const modal=(id,on)=>$id(id)?.classList.toggle('show',on);
const legalNotice=document.querySelector('.legalNoticeCopy');
$id('disclaimerModal').querySelector('.warningText').append(legalNotice.cloneNode(true));
async function checkDisclaimer(){
 if(!universalBootReady||document.body.classList.contains('setup-active'))return;
 const s=await jget('/api/disclaimer/stats');
 if(s&&universalBootReady&&!document.body.classList.contains('setup-active'))modal('disclaimerModal',s.agreed===false);
}
// FEATURE_DEFINITIONS
const paramVals={};
const visibleToolsFeatures=()=>window.__t2AdvancedUnlocked===true?TOOLS_FEATURES:TOOLS_FEATURES.filter(f=>TOOLS_BASIC_FEATURE_IDS.includes(f.id));
function featureSupported(f,s,cap){
 if(s.supported===false)return false;
 if(['talc','tr79a'].includes(f.id)&&!cap.lab)return false;
 if(f.id==='tnag')return cap.nagSupported!==false;
 if(f.id==='tulc')return s.stalkConfirmSupported===true;
 if(['tblink','tblinkd','tblind','ttlssc','thwg'].includes(f.id))return cap.advancedEapSupported!==false;
 if(f.id==='tdoor')return cap.bodyControlsSupported!==false||Number(profile.profile)===1;
 if(f.id==='tapd')return cap.apDriveProfileSupported!==false&&s.apDriveProfileSupported!==false;
 if(f.id==='tpedal')return cap.pedalMapSupported!==false;
 if(f.id==='tpreheat')return cap.preheatSupported!==false;
 if(f.id==='tcountry')return s.countrySupported!==false;
 if(f.id==='tbanned')return cap.bannedSupported!==false;
 if(f.id==='thb')return [3,5].includes(Number(profile.profile))&&Number(profile.topology)===2&&Number(profile.turn)===1;
 if(f.id==='tdyn')return Number(profile.topology)===2&&![1,6].includes(Number(profile.profile));
 if(f.id==='tnagm')return cap.nagSupported!==false;
 return true;
}
function setState(id,text,on=false){const el=$id('state_'+id);if(el){el.textContent=text;el.className='toolState'+(on?' on':'')}}
function controlHtml(f){
 if(f.options)return '<select aria-label="'+f.name+'" class="toolSelect" id="sel_'+f.id+'" disabled>'+(f.noOff?'':'<option value="off">'+(f.offLabel||'关闭')+'</option>')+f.options.map(o=>'<option value="'+o[0]+'">'+o[1]+'</option>').join('')+'</select>';
 return '<label class="toggle"><input aria-label="'+f.name+'" id="'+f.id+'" type="checkbox" disabled/><span class="track"></span></label>';
}
function renderToolsGroups(){
 const holder=$id('toolsGroups');if(!holder)return;
 const liveTemperature='<div class="toolTemp"><span>当前电池温度</span><strong id="temp_tpreheat">等待车辆数据</strong></div>';
 const features=visibleToolsFeatures(),groups=['安全控制','常用功能','驾驶辅助','车辆控制','提示与识别','召唤设置','联动类','扩展功能'].filter(g=>features.some(f=>f.g===g));
 holder.innerHTML=groups.map(g=>'<div class="sectionhead tight"><div class="sectiontitle">'+g+'</div></div><section class="card">'+features.filter(f=>f.g===g).map(f=>'<div class="listrow expandable" id="row_'+f.id+'"><div class="toolInfo"><div class="listkey">'+f.name+'<span class="toolExpand">▾</span></div><div class="listdesc">'+f.desc+'</div><span class="toolState" id="state_'+f.id+'">读取中</span>'+(f.id==='tpreheat'?liveTemperature:'')+'</div><div class="toolControl">'+controlHtml(f)+'</div></div><div class="toolDetail" id="detail_'+f.id+'">'+f.detail+'</div>').join('')+'</section>').join('');
 features.forEach(f=>{
  const el=$id(f.options?'sel_'+f.id:f.id);if(el)el.onchange=()=>saveFeature(f,el);
  const row=$id('row_'+f.id);if(row)row.onclick=e=>{if(e.target.closest('.toggle,select'))return;const dt=$id('detail_'+f.id);if(dt)row.classList.toggle('open',dt.classList.toggle('show'))};
 });
}
function applyRowState(f,s,cap,noConfirm){
 const el=$id(f.options?'sel_'+f.id:f.id),row=$id('row_'+f.id);if(!el||busy.has(f.id))return;
 const valid=!!(s&&cap&&profile.setupMode===false&&Object.prototype.hasOwnProperty.call(s,f.key));
 const supported=valid&&featureSupported(f,s,cap);
 el.disabled=!supported;
 row?.classList.toggle('toolRowDim',!supported);
 if(f.id==='tpreheat')renderPackTemperature('temp_tpreheat',s);
 if(!valid){setState(f.id,'读取失败');return}
 const on=f.noOff?true:!!s[f.key];
 if(f.options){
  let raw=String(s[f.valueKey]??'');if(f.map&&f.map[raw]!==undefined)raw=f.map[raw];
  paramVals[f.id]=raw;
  if(el.value!==raw||!on)el.querySelector('[data-current]')?.remove();
  const found=f.options.find(o=>o[0]===raw||(raw!==''&&!isNaN(Number(o[0]))&&Number(o[0])===Number(raw)));
  if(on&&!found&&!el.querySelector('[data-current]')){
   const unit=f.id==='tpreheat'?'°C':f.id==='tblinkd'?' ms':'';
   const option=new Option(raw?'当前 '+raw+unit:'未读到数值',raw);
   option.dataset.current='';option.disabled=true;el.add(option);
  }
  el.value=on?(found?found[0]:raw):'off';
  const gates=f.id==='tcap'?[['1','stalkSupported'],['2','scrollSingleSupported'],['3','scrollDoubleSupported']]:f.id==='tnagm'?[['0','nagTorqueSupported'],['1','nagTsl9Supported']]:[];
  gates.forEach(([v,key])=>{const opt=[...el.options].find(o=>o.value===v);if(opt)opt.disabled=(f.id==='tnagm'?cap:s)[key]===false});
  if(f.id==='tdyn'){const opt=[...el.options].find(o=>o.value==='2');if(opt)opt.disabled=s.hardBrakeSupported!==true}
  if(f.id==='tvis'){
   el.querySelector('option[value="1"]').disabled=s.bodySupported!==true;
   if(!s.busSelectorVisible)el.querySelector('option[value="0"]').textContent=Number(profile.profile)===6?'PARTY · CAN A':'车辆 CAN';
  }
 }else el.checked=on;
 lastRead.set(f.id,f.options?el.value:el.checked);
 const paused=on&&f.id==='tblink'&&noConfirm;
 const stateText=on?(f.stateOn||'已开启'):(f.stateOff||'关闭');
 setState(f.id,!supported?(['talc','tr79a'].includes(f.id)&&!cap.lab?'LAB 不可用':'不支持'):paused?'已开启 · 暂停':f.noOff?'':stateText,supported&&on&&!paused&&!f.noOff);
 if(f.id==='tr79a'){paramVals.tr79a_delay=String(s.delaySeconds??2);paramVals.tr79a_manual=s.allowManualDriving?'1':'0'}
}
async function refreshTools(force=false){
 if(!force&&(refreshing||busy.size))return;
 const seq=++epoch;
 refreshing=true;
 try{
  const features=visibleToolsFeatures(),routes=[...new Set(['/api/features/status','/api/profile/status',...features.map(f=>f.get)])];
  const read=new Map(await Promise.all(routes.map(async route=>[route,await jget(route)])));
  if(seq!==epoch)return;
  const cap=read.get('/api/features/status'),ulc=read.get('/api/ulc/stats');
  profile=read.get('/api/profile/status')||{};
  if(cap&&typeof cap.s3xy==='boolean'&&cap.s3xy!==s3xyEnabled)window.__t2ApplyFeatures?.(cap);
  const noConfirm=ulc?.stalkConfirmSupported&&ulc?.stalkConfirmEnabled;
  features.forEach(f=>applyRowState(f,read.get(f.get),cap,noConfirm));
  notice(toolsMessage||(!cap||profile.setupMode!==false?'部分状态读取失败，请检查连接。':''));
  return read;
 }finally{if(seq===epoch)refreshing=false}
}
async function saveFeature(f,el){
 if(busy.has(f.id))return;
 const value=f.options?el.value:null,on=f.options?(f.noOff||value!=='off'):el.checked;
 const pv=f.options?(on?value:paramVals[f.id]||f.options[0][0]):paramVals[f.id];
 const confirmText=on?f.confirmEnable:f.confirmDisable;
 if(confirmText&&!confirm(confirmText)){
  if(lastRead.has(f.id)){if(f.options)el.value=lastRead.get(f.id);else el.checked=lastRead.get(f.id)}
  return;
 }
 busy.add(f.id);++epoch;el.disabled=true;
 if(lastRead.has(f.id)){if(f.options)el.value=lastRead.get(f.id);else el.checked=lastRead.get(f.id)}
 toolsMessage='正在保存…';notice(toolsMessage);
 const res=await jpost(f.setUrl(on,pv));
 toolsMessage=res.ok?'':res.status?'保存失败（HTTP '+res.status+'）':'保存结果待确认，请检查连接。';
 busy.delete(f.id);
 const read=await refreshTools(true);
 if(res.ok&&read&&!read.get(f.get)){toolsMessage='保存结果待确认，请检查连接。';notice(toolsMessage)}
}
function applyHomeTlssc(s){
 if(!s||typeof s.tlsscRestoreSupported!=='boolean')return;
 const r=$id('homeTlsscRestore'),e=$id('homeEapState'),n=$id('homeTlsscStatus');
 const supported=s.tlsscRestoreSupported===true,enabled=supported&&!!s.tlsscRestore;
 if(r){r.checked=enabled;r.disabled=!supported;setState('homeTlsscRestore',r.disabled?'不支持':r.checked?'已开启 · 免重启':'关闭',r.checked)}
 if(e){const supported=s.tlsscRestoreSupported===true,enabled=supported&&!!s.tlsscRestore;e.textContent=supported?(enabled?'开启':'关闭'):'不支持';e.className='v '+(enabled?'good':'')}
 if(n){let note=!supported?'当前车型不支持 EAP 恢复':!enabled?'':s.tlsscNoRebootSupported!==true?'EAP 已开启 · 当前车型仅使用原车跟随恢复':s.tlsscNoReboot!==true?'EAP 已开启，但免重启联动异常':s.tlsscNoRebootPending?'EAP 已开启 · 正在学习并保存真实 0x331':Number(s.tlsscReplayFirstOkMs)>0?'免重启已补发 '+(s.tlsscReplayFrames||0)+' 帧 · 首次 '+s.tlsscReplayFirstOkMs+' ms':'免重启缓存已就绪 · 等待 CAN B 首帧';n.textContent=note}
}
window.__t2HomeTlssc=applyHomeTlssc;
function applyHomeMasterTx(s){
 const warning=$id('homeMasterTxWarning'),restore=$id('homeMasterTxRestore'),text=$id('homeMasterTxWarningText');
 if(!warning)return;
 const off=!!s&&s.masterTxEnabled===false;
 warning.classList.toggle('tuUiHidden',!off);
 if(restore)restore.disabled=false;
 if(text)text.textContent='AP免打扰、红绿灯启停、自动转向灯等功能当前不会发送车辆请求。';
}
async function refreshHomeTlssc(){const s=await jget('/api/features/status');applyHomeTlssc(s);applyHomeMasterTx(s)}
if($id('homeMasterTxRestore'))$id('homeMasterTxRestore').onclick=async()=>{
 const btn=$id('homeMasterTxRestore'),text=$id('homeMasterTxWarningText');btn.disabled=true;if(text)text.textContent='正在恢复车辆增强功能…';
 const res=await jpost('/api/features/master-tx?enabled=1');
 if(!res.ok){btn.disabled=false;if(text)text.textContent='恢复失败，请检查连接后重试。';return}
 await refreshHomeTlssc();
};
if($id('homeTlsscRestore'))$id('homeTlsscRestore').onchange=e=>{
 const target=$id('tlsscRestoreToggle'),want=e.target.checked;e.target.checked=false;
 if(target&&!target.disabled){target.checked=want;target.dispatchEvent(new Event('change',{bubbles:true}))}
};
if($id('extensionFactoryResetBtn'))$id('extensionFactoryResetBtn').onclick=()=>modal('factoryWarningModal',true);
if($id('disclaimerAgreeBtn'))$id('disclaimerAgreeBtn').onclick=async()=>{const res=await jpost('/api/disclaimer/agree');if(res.ok)modal('disclaimerModal',false);else{const el=$id('disclaimerSaveStatus');if(el)el.textContent='保存失败，请检查连接后重试'}};
renderToolsGroups();
window.__t2RefreshToolsAccess=()=>{toolsMessage='';++epoch;renderToolsGroups();if(currentPage==='tools')refreshTools(true)};
const orig=window.showPage;
window.showPage=function(name){orig(name);if(name==='tools'){toolsMessage='';refreshTools()}if(name==='home'){refreshHomeTlssc();checkDisclaimer()}};
const qp=new URLSearchParams(location.search),page=qp.get('p');
if(['home','tools','tutorial','devices','settings'].includes(page))setTimeout(()=>showPage(page),350);
const detail=qp.get('open');if(detail)setTimeout(()=>{const dt=$id('detail_'+detail);if(dt){dt.classList.add('show');$id('row_'+detail)?.classList.add('open')}},700);
setInterval(()=>{if(document.hidden)return;if(currentPage==='tools')refreshTools();if(currentPage==='home')refreshHomeTlssc()},3000);
refreshHomeTlssc();checkDisclaimer();
})();
