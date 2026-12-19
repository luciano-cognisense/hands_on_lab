import test from 'node:test';
import assert from 'node:assert/strict';
import {collectFinalDiagnostics,formatFinalDiagnostics} from '../final-diagnostic.mjs';
function fake(){return {ready:true,info:{firmware:'hol-activities',board:'v1b',version:'0.4.0',deviceId:'aabbccddeeff',bootId:'0'.repeat(32),capabilities:['blink','controls','display','sound','storage']},request:async command=>{assert.equal(command,'activity.get');return {mode:17,activeMode:16};},readBlink:async()=>({color:'#abcdef',onMs:500,offMs:600}),getColors:async()=>Array(13).fill('#ffffff'),readDisplayMessage:async()=> 'OLA',readNotes:async()=>Array(10).fill(440),readStorage:async()=>({siteMessage:'SITE',consoleMessage:'CONSOLE',sdChecked:false,sdPresent:false,sdText:''})};}
test('diagnóstico lê parâmetros e não afirma validação física',async()=>{
 const device=fake();const report=await collectFinalDiagnostics(device);
 assert.equal(report.activeMode,16);assert.equal(report.selectedMode,17);
 assert.match(formatFinalDiagnostics(report),/SD: não verificado neste modo/);
 assert.match(formatFinalDiagnostics(report),/pendente de observação na PCB/);
});
test('diagnóstico rejeita firmware sem bloco armazenamento',async()=>{
 const device=fake();device.info.capabilities.pop();
 await assert.rejects(collectFinalDiagnostics(device),/Firmware sem recursos: storage/);
});
