import test from 'node:test';
import assert from 'node:assert/strict';
import {guideFor} from '../activity-guides.mjs';
test('Energia e Cérebro têm roteiro completo',()=>{
 for(const id of ['1.1','1.2','1.3','1.4','2.1','2.2','2.3']){
  const guide=guideFor(id);assert.ok(guide,id);
  for(const field of ['objective','materials','prediction','evidence','explanation','troubleshooting'])assert.ok(guide[field]?.length>20,`${id}: ${field}`);
 }
});
test('troca de conversores permanece bloqueada',()=>{
 const text=Object.values(guideFor('1.2')).join(' ');
 assert.match(text,/bloqueada/);assert.match(text,/Não inverta/);
});
