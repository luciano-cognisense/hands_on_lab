// Read-only backup of the complete V1B launcher slot (ota_0).
export async function readLauncherBackup(loader,manifest,restoreManifest,onProgress=()=>{}){
 if(loader.chip?.CHIP_NAME!=='ESP32-S3')throw new Error('Dispositivo não é ESP32-S3.');
 if(manifest.requiredLayout!=='v1b-with-gbsp' || restoreManifest.requiredLayout!=='v1b-with-gbsp')throw new Error('Layout incompatível.');
 const table=new Uint8Array(await loader.readFlash(0x8000,0xc00));
 const hash=[...new Uint8Array(await crypto.subtle.digest('SHA-256',table))].map(x=>x.toString(16).padStart(2,'0')).join('');
 if(hash!==manifest.partitionTableSha256)throw new Error('Tabela de partições diferente da V1B com GBSP.');
 const offset=0x10000,size=0x130000,data=new Uint8Array(size);
 for(let i=0;i<size;i+=0x10000){const length=Math.min(0x10000,size-i);const chunk=new Uint8Array(await loader.readFlash(offset+i,length));if(chunk.length!==length)throw new Error('Backup incompleto.');data.set(chunk,i);onProgress(i+length,size);}
 return data;
}
export async function readBootBackup(loader,manifest){
 if(loader.chip?.CHIP_NAME!=='ESP32-S3')throw new Error('Dispositivo não é ESP32-S3.');
 const table=new Uint8Array(await loader.readFlash(0x8000,0xc00));
 const ota=new Uint8Array(await loader.readFlash(0xd000,0x2000));
 if(table.length!==0xc00 || ota.length!==0x2000)throw new Error('Leitura do estado de boot incompleta.');
 const hash=async bytes=>[...new Uint8Array(await crypto.subtle.digest('SHA-256',bytes))].map(x=>x.toString(16).padStart(2,'0')).join('');
 const tableHash=await hash(table);
 if(tableHash!==manifest.partitionTableSha256)throw new Error('Tabela de partições diferente da V1B com GBSP.');
 return {table,ota,tableHash,otaHash:await hash(ota)};
}
