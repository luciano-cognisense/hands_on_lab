// Base: manual/v1b/final-diagnostic.mjs, 157e6715. Limite conforme controls.h.
// Read-only software report. Physical observations remain separate.
export async function collectFinalDiagnostics(device){
  if(!device?.ready || !device.info)throw new Error('Conecte o firmware didático primeiro.');
  const required=['blink','controls','display','sound','storage'];
  const missing=required.filter(name=>!device.info.capabilities?.includes(name));
  if(missing.length)throw new Error(`Firmware sem recursos: ${missing.join(', ')}.`);
  const activity=await device.request('activity.get');
  if(!Number.isInteger(activity?.mode)||activity.mode<0||activity.mode>21||!Number.isInteger(activity.activeMode)||activity.activeMode<0||activity.activeMode>21)throw new Error('Estado da atividade inválido.');
  const blink=await device.readBlink();
  const colors=await device.getColors();
  const displayMessage=await device.readDisplayMessage();
  const notes=await device.readNotes();
  const storage=await device.readStorage();
  return {
    firmware:device.info.firmware,board:device.info.board,version:device.info.version,
    deviceId:device.info.deviceId,bootId:device.info.bootId,
    selectedMode:activity.mode,activeMode:activity.activeMode,
    blink,buttonColors:colors.length,displayMessage,
    notes:notes.length,siteMessage:storage.siteMessage,consoleMessage:storage.consoleMessage,
    sdStatus:storage.sdChecked?(storage.sdPresent?'presente':'ausente'):'não verificado neste modo',
    physicalValidation:'pendente'
  };
}
export function formatFinalDiagnostics(report){
  return [
    `Firmware: ${report.firmware} ${report.version} · placa ${report.board}`,
    `Dispositivo: ${report.deviceId} · boot ${report.bootId}`,
    `Atividade em execução: ${report.activeMode} · selecionada para reinício: ${report.selectedMode}`,
    `Blink: ${report.blink.color}, ${report.blink.onMs} ms aceso, ${report.blink.offMs} ms apagado`,
    `Cores de controles lidas: ${report.buttonColors}`,
    `Mensagem do display: ${report.displayMessage||'(vazia)'}`,
    `Notas lidas: ${report.notes}`,
    `Site → console: ${report.siteMessage||'(vazia)'}`,
    `Console → site: ${report.consoleMessage||'(vazia)'}`,
    `SD: ${report.sdStatus}`,
    'Funcionamento físico de LED, botões, display, áudio, SD e alimentação: pendente de observação na PCB.'
  ].join('\n');
}
