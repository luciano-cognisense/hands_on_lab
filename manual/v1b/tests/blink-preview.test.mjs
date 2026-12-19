import test from 'node:test';
import assert from 'node:assert/strict';
import {physicalPreviewColor,blinkTiming} from '../blink-preview.mjs';
test('prévia aplica limite de brilho do firmware',()=>{
 assert.equal(physicalPreviewColor('#ffffff'),'rgb(31, 31, 31)');
 assert.equal(physicalPreviewColor('#ff0000'),'rgb(31, 0, 0)');
});
test('prévia calcula ciclo e rejeita tempos inválidos',()=>{
 assert.deepEqual(blinkTiming(700,500),{onMs:700,offMs:500,cycleMs:1200,onFraction:7/12});
 for(const value of [0,99,5001,200.5,NaN])assert.throws(()=>blinkTiming(value,500));
});
