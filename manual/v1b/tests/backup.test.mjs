import test from 'node:test';
import assert from 'node:assert/strict';
import {webcrypto} from 'node:crypto';
import {readLauncherBackup} from '../backup.mjs';
globalThis.crypto=webcrypto;
test('backup lê todo slot ota_0 em blocos sem escrever',async()=>{
 const table=new Uint8Array(0xc00);const hash=[...new Uint8Array(await crypto.subtle.digest('SHA-256',table))].map(x=>x.toString(16).padStart(2,'0')).join('');
 const calls=[];const loader={chip:{CHIP_NAME:'ESP32-S3'},readFlash:async(offset,size)=>{calls.push([offset,size]);return new Uint8Array(size)}};
 const data=await readLauncherBackup(loader,{requiredLayout:'v1b-with-gbsp',partitionTableSha256:hash},{requiredLayout:'v1b-with-gbsp'});
 assert.equal(data.length,0x130000);assert.equal(calls[0][0],0x8000);assert.equal(calls.at(-1)[0]+calls.at(-1)[1],0x140000);
 assert.equal(calls.length,20);
});
test('layout divergente impede leitura do slot',async()=>{
 const calls=[];const loader={chip:{CHIP_NAME:'ESP32-S3'},readFlash:async(offset,size)=>{calls.push(offset);return new Uint8Array(size)}};
 await assert.rejects(readLauncherBackup(loader,{requiredLayout:'v1b-with-gbsp',partitionTableSha256:'0'.repeat(64)},{requiredLayout:'v1b-with-gbsp'}),/Tabela de partições/);
 assert.deepEqual(calls,[0x8000]);
});
