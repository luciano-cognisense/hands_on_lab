// Mirrors the firmware's per-channel 1/8 cap, without claiming display calibration.
export function physicalPreviewColor(hex){
 if(!/^#[0-9a-f]{6}$/i.test(hex)) throw new Error('Cor RGB inválida.');
 const channels=[1,3,5].map(i=>Math.floor(parseInt(hex.slice(i,i+2),16)/8));
 return `rgb(${channels.join(', ')})`;
}
export function blinkTiming(onMs,offMs){
 if(![onMs,offMs].every(n=>Number.isInteger(n)&&n>=100&&n<=5000)) throw new Error('Use tempos inteiros de 100 a 5.000 ms.');
 return {onMs,offMs,cycleMs:onMs+offMs,onFraction:onMs/(onMs+offMs)};
}
