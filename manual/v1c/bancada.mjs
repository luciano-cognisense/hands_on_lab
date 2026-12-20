const el=id=>document.getElementById(id);
const usb=!!navigator.serial&&isSecureContext;
const status=el('status-usb'), check=el('no-screen');
const actions='#brain-connect,#connect-device,#other-connect,#brain-transfer,#save-device,#verify-device,#other-transfer,#other-read';
function led(){return /^#bloco-[23](?:-|$)/.test(location.hash)}
function ready(){return usb && (!led()||check.checked)}
function refresh(){
 const energy=location.hash.startsWith('#bloco-1');
 el('guard').hidden=!usb||energy;
 el('led-check').hidden=!led();
 status.textContent=energy?'Energia · observação sem transferência USB.':
 !usb?'Prévia disponível sem USB. Para conectar, use um computador com Web Serial no Chrome ou Edge e abra o site por HTTPS ou localhost.':
 led()&&!check.checked?'Antes de usar USB, confirme que a tela está desconectada.':'Conecte somente um kit compatível. A prévia funciona sem USB.';
 document.querySelectorAll(actions).forEach(b=>{
  if(!ready()) b.setAttribute('aria-disabled','true');else b.removeAttribute('aria-disabled');
 });
}
document.addEventListener('click',e=>{
 if(!e.target.closest(actions)||ready())return;
 e.preventDefault();e.stopImmediatePropagation();refresh();el('info').scrollIntoView({block:'center'});
},true);
check.addEventListener('change',refresh);
try{
 if(!HTMLScriptElement.supports?.('importmap'))throw Error('Este navegador precisa de suporte a mapas de importação.');
 await import('../v1b/v1b.js');
 const observer=new MutationObserver(()=>{check.checked=false;refresh()});
 observer.observe(el('content'),{childList:true});
 refresh();
}catch(err){status.textContent='A bancada não foi carregada. Abra o site em HTTPS ou localhost com um navegador atualizado. '+err.message}
