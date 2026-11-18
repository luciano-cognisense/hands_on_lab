import test from 'node:test';
import assert from 'node:assert/strict';
import {Device, validateBlink} from '../device.mjs';
test('rejeita parâmetros inválidos', () => {
  for (const onMs of [0, 99, 5001, NaN, 100.5, '500']) assert.throws(() => validateBlink({color:'#ffffff',onMs,offMs:500}));
});
test('não aceita confirmação sem persistência', async () => {
  const d = new Device(); d.ready = true; d.request = async () => ({persisted:false});
  await assert.rejects(d.saveBlink({color:'#ffffff',onMs:500,offMs:500}), /persistência/);
});
test('não aceita leitura divergente', async () => {
  const d = new Device(); d.ready = true;
  d.request = async cmd => cmd === 'blink.set' ? {persisted:true} : {color:'#000000',onMs:500,offMs:500};
  await assert.rejects(d.saveBlink({color:'#ffffff',onMs:500,offMs:500}), /diverge/);
});
test('aceita somente confirmação e leitura correspondentes', async () => {
  const d = new Device(); d.ready = true;
  const params = {color:'#ffffff',onMs:500,offMs:500};
  d.request = async cmd => cmd === 'blink.set' ? {persisted:true} : params;
  assert.deepEqual(await d.saveBlink(params), params);
});
test('reconectar sem reiniciar não comprova persistência', async () => {
  const d=new Device(); d.ready=true; d.info={bootId:'same',deviceId:'unit'}; d.saved={bootId:'same',deviceId:'unit',params:{color:'#ffffff',onMs:500,offMs:500}};
  await assert.rejects(d.verifyAfterRestart(), /reinício/);
});
test('novo boot exige parâmetros correspondentes', async () => {
  const d=new Device(); d.ready=true; d.info={bootId:'new',deviceId:'unit'}; const params={color:'#ffffff',onMs:500,offMs:500}; d.saved={bootId:'old',deviceId:'unit',params};
  d.request=async()=>({...params,onMs:100}); await assert.rejects(d.verifyAfterRestart(), /correspondem/);
  d.request=async()=>params; assert.deepEqual(await d.verifyAfterRestart(),params);
});
test('ignora respostas de outra versão ou identificador', async () => {
  const d=new Device(); d.writer={write:async()=>{}};
  const pending=d.request('hello');
  d.accept('{"protocol":2,"id":1,"ok":true,"result":{}}');
  d.accept('{"protocol":1,"id":2,"ok":true,"result":{}}');
  assert.equal(d.pending.size,1);
  d.accept('{"protocol":1,"id":1,"ok":true,"result":{"version":"0.1.0"}}');
  assert.deepEqual(await pending,{version:'0.1.0'});
});
test('erro explícito do firmware não vira sucesso', async () => {
  const d=new Device(); d.writer={write:async()=>{}};
  const pending=d.request('blink.set');
  d.accept('{"protocol":1,"id":1,"ok":false,"error":"Persistence failed"}');
  await assert.rejects(pending,/Persistence failed/);
});

test('outro console não comprova persistência', async () => {
 const d=new Device(); d.ready=true; d.info={bootId:'new',deviceId:'other'}; d.saved={bootId:'old',deviceId:'original',params:{color:'#ffffff',onMs:500,offMs:500}};
 await assert.rejects(d.verifyAfterRestart(),/mesmo console/);
});
test('nova tentativa de salvamento invalida confirmação anterior',async()=>{
 const d=new Device();d.ready=true;d.info={bootId:'boot',deviceId:'unit'};
 d.saved={bootId:'old',deviceId:'unit',params:{color:'#ffffff',onMs:500,offMs:500}};
 d.request=async()=>{throw new Error('USB falhou')};
 await assert.rejects(d.saveBlink({color:'#ffffff',onMs:500,offMs:500}),/USB falhou/);
 assert.equal(d.saved,null);
});
test('verificação concluída não pode ser reutilizada em outra reconexão',async()=>{
 const d=new Device();d.ready=true;d.info={bootId:'new',deviceId:'unit'};
 const params={color:'#ffffff',onMs:500,offMs:500};d.saved={bootId:'old',deviceId:'unit',params};d.request=async()=>params;
 await d.verifyAfterRestart();assert.equal(d.saved,null);
 await assert.rejects(d.verifyAfterRestart(),/Salve o Blink/);
});
test('handshake USB aceita apenas firmware V1B com identidade completa',async()=>{
  const encoder=new TextEncoder();
  const lines=[];
  let controllerRef;
  const port={
    readable:new ReadableStream({start(controller){controllerRef=controller;}}),
    writable:new WritableStream({write(data){lines.push(new TextDecoder().decode(data));const request=JSON.parse(lines.at(-1));if(request.command==='hello')controllerRef.enqueue(encoder.encode(JSON.stringify({protocol:1,id:request.id,ok:true,result:{protocol:1,firmware:'hol-activities',board:'v1b',version:'0.1.0',capabilities:['blink'],deviceId:'aabbccddeeff',bootId:'0'.repeat(32)}})+'\n'));}}),
    open:async()=>{},close:async()=>{}
  };
  const d=new Device();const info=await d.connect({requestPort:async()=>port});
  assert.equal(info.deviceId,'aabbccddeeff');assert.equal(d.ready,true);
  await d.close();assert.equal(d.ready,false);
});
test('handshake recusa firmware de jogos mesmo na mesma porta USB',async()=>{
 const encoder=new TextEncoder();let controllerRef;
 const port={readable:new ReadableStream({start(c){controllerRef=c;}}),writable:new WritableStream({write(data){const req=JSON.parse(new TextDecoder().decode(data));controllerRef.enqueue(encoder.encode(JSON.stringify({protocol:1,id:req.id,ok:true,result:{protocol:1,firmware:'game-launcher',board:'v1b',version:'1.0',capabilities:['blink'],deviceId:'aabbccddeeff',bootId:'0'.repeat(32)}})+'\n'));}}),open:async()=>{},close:async()=>{}};
 const d=new Device();await assert.rejects(d.connect({requestPort:async()=>port}),/compatível/);
 assert.equal(d.ready,false);
});
test('cancelamento do seletor USB mostra instrução clara e permite tentar novamente',async()=>{
 const d=new Device();
 await assert.rejects(d.connect({requestPort:async()=>{throw new DOMException('No port selected by the user.','NotFoundError');}}),/escolha “USB Single Serial”/);
 assert.equal(d.port,undefined);
});
test('leitura de Blink valida resposta do dispositivo',async()=>{
 const d=new Device();d.ready=true;d.request=async()=>({color:'#AABBCC',onMs:700,offMs:300});
 assert.deepEqual(await d.readBlink(),{color:'#aabbcc',onMs:700,offMs:300});
 d.request=async()=>({color:'#aabbcc',onMs:0,offMs:300});
 await assert.rejects(d.readBlink(),/tempos inteiros/);
});
test('seleção de atividade exige persistência e leitura correspondente',async()=>{
 const d=new Device();d.ready=true;d.info={capabilities:['controls']};
 d.request=async command=>command==='activity.set'?{persisted:true}:{mode:3};
 assert.deepEqual(await d.setActivity(3),{mode:3});
 d.request=async command=>command==='activity.set'?{persisted:true}:{mode:2};
 await assert.rejects(d.setActivity(3),/diverge/);
 d.request=async command=>command==='activity.set'?{persisted:true}:{mode:17};
 assert.equal((await d.setActivity(17)).mode,17);
});
test('mapa de 13 cores exige confirmação real',async()=>{
 const d=new Device();d.ready=true;d.info={capabilities:['controls']};const colors=Array(13).fill('#abcdef');
 d.request=async command=>command==='controls.set'?{persisted:true}:{colors};
 assert.deepEqual(await d.setColors(colors),colors);
 d.request=async command=>command==='controls.set'?{persisted:false}:{colors};
 await assert.rejects(d.setColors(colors),/memória/);
});
test('mensagem do display exige persistência e leitura igual',async()=>{
 const d=new Device();d.ready=true;d.info={capabilities:['display']};
 d.request=async command=>command==='display.set'?{persisted:true}:{message:'OLA'};
 assert.equal(await d.setDisplayMessage('OLA'),'OLA');
 await assert.rejects(d.setDisplayMessage('ação'),/caracteres simples/);
 d.request=async command=>command==='display.set'?{persisted:true}:{message:'OUTRA'};
 await assert.rejects(d.setDisplayMessage('OLA'),/diverge/);
});
test('notas do som exigem dez frequências e confirmação',async()=>{
 const d=new Device();d.ready=true;d.info={capabilities:['sound']};const notes=Array(10).fill(440);
 d.request=async command=>command==='sound.set'?{persisted:true}:{notes};
 assert.deepEqual(await d.setNotes(notes),notes);
 await assert.rejects(d.setNotes([440]),/dez frequências/);
 d.request=async command=>command==='sound.set'?{persisted:false}:{notes};
 await assert.rejects(d.setNotes(notes),/memória/);
});
test('mensagem do site em armazenamento exige confirmação e leitura igual',async()=>{
 const d=new Device();d.ready=true;d.info={capabilities:['storage']};
 const data={siteMessage:'OLA',consoleMessage:'ABC',sdChecked:false,sdPresent:false,sdText:''};
 d.request=async command=>command==='storage.site.set'?{persisted:true}:data;
 assert.equal((await d.saveSiteMessage('OLA')).siteMessage,'OLA');
 d.request=async command=>command==='storage.site.set'?{persisted:true}:{...data,siteMessage:'OUTRA'};
 await assert.rejects(d.saveSiteMessage('OLA'),/diverge/);
});
