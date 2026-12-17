// Protocolo experimental HOL/1: uma mensagem JSON por linha.
export function validateBlink(value) {
  if (!value || !/^#[0-9a-f]{6}$/i.test(value.color) ||
      !['onMs', 'offMs'].every(k => Number.isInteger(value[k]) && value[k] >= 100 && value[k] <= 5000)) {
    throw new Error('Escolha uma cor e tempos inteiros entre 100 e 5.000 ms.');
  }
  return {color: value.color.toLowerCase(), onMs: value.onMs, offMs: value.offMs};
}
export class Device {
  constructor() { this.pending = new Map(); this.sequence = 0; this.ready = false; this.onDisconnect = null; }
  async connect(serial = globalThis.navigator?.serial) {
    if (!serial) throw new Error('Este navegador não oferece comunicação USB serial.');
    if (this.port) throw new Error('Já existe uma conexão aberta.');
    try {
      this.port = await serial.requestPort();
    } catch (error) {
      if (error?.name === 'NotFoundError') {
        throw new Error('Nenhuma porta foi selecionada. Clique em Conectar novamente e escolha “USB Single Serial” na janela do navegador.');
      }
      throw error;
    }
    try {
      await this.port.open({baudRate: 115200});
      this.writer = this.port.writable.getWriter();
      this.reader = this.port.readable.getReader();
      this.readTask = this.readLoop();
      const info = await this.request('hello');
      if (!info || info.protocol !== 1 || info.firmware !== 'hol-activities' || info.board !== 'v1b' ||
          typeof info.version !== 'string' || !Array.isArray(info.capabilities) || !info.capabilities.includes('blink') || !/^[0-9a-f]{12}$/.test(info.deviceId) || !/^[0-9a-f]{32}$/.test(info.bootId)) {
        throw new Error('Firmware de atividades V1B compatível não identificado.');
      }
      this.info = info;
      this.ready = true;
      return info;
    } catch (error) { await this.close(); throw error; }
  }
  async request(command, params) {
    if (!this.writer) throw new Error('Conecte o console primeiro.');
    const id = ++this.sequence;
    return new Promise((resolve, reject) => {
      const timer = setTimeout(() => { this.pending.delete(id); reject(new Error('O console não respondeu pela porta selecionada. Confira se ela é “USB Single Serial” e se o firmware didático com UART0 está instalado.')); }, 5000);
      this.pending.set(id, {resolve, reject, timer});
      this.writer.write(new TextEncoder().encode(JSON.stringify({protocol: 1, id, command, params}) + '\n'))
        .catch(error => { clearTimeout(timer); this.pending.delete(id); reject(error); });
    });
  }
  accept(line) {
    let message;
    try { message = JSON.parse(line); } catch { return; }
    if (message.protocol !== 1) return;
    const pending = this.pending.get(message.id);
    if (!pending) return;
    this.pending.delete(message.id); clearTimeout(pending.timer);
    if (message.ok === true) pending.resolve(message.result);
    else pending.reject(new Error(typeof message.error === 'string' ? message.error : 'Comando recusado pelo console.'));
  }
  async readLoop() {
    const decoder = new TextDecoder(); let buffer = '';
    try {
      while (true) {
        const {value, done} = await this.reader.read();
        if (done) break;
        buffer += decoder.decode(value, {stream: true});
        let index;
        while ((index = buffer.indexOf('\n')) >= 0) {
          if (index > 8192) throw new Error('Resposta USB excedeu o limite.');
          this.accept(buffer.slice(0, index)); buffer = buffer.slice(index + 1);
        }
        if (buffer.length > 8192) throw new Error('Resposta USB excedeu o limite.');
      }
    } catch { /* Todas as operações pendentes são rejeitadas abaixo. */ }
    finally {
      this.ready = false;
      this.onDisconnect?.();
      for (const p of this.pending.values()) { clearTimeout(p.timer); p.reject(new Error('Conexão com o console interrompida.')); }
      this.pending.clear();
    }
  }
  async readBlink() {
    if (!this.ready) throw new Error('Identifique um firmware compatível primeiro.');
    const actual = await this.request('blink.get');
    return validateBlink(actual);
  }
  async saveBlink(value) {
    if (!this.ready) throw new Error('Identifique um firmware compatível primeiro.');
    const params = validateBlink(value);
    this.saved = null;
    const saved = await this.request('blink.set', params);
    if (saved?.persisted !== true) throw new Error('O console não confirmou a persistência.');
    const actual = await this.readBlink();
    if (Object.keys(params).some(k => actual[k] !== params[k])) throw new Error('A leitura do console diverge das escolhas enviadas.');
    this.saved = {params, bootId: this.info?.bootId, deviceId: this.info?.deviceId};
    return actual;
  }
  async verifyAfterRestart() {
    if (!this.ready || !this.saved) throw new Error('Salve o Blink e reconecte após reiniciar.');
    if (!this.saved.deviceId || this.saved.deviceId !== this.info?.deviceId) throw new Error('Este não é o mesmo console usado no salvamento.');
    if (!this.saved.bootId || !this.info?.bootId || this.saved.bootId === this.info.bootId) {
      throw new Error('Ainda não foi identificado um novo reinício do console.');
    }
    const actual = await this.request('blink.get');
    if (!actual || Object.keys(this.saved.params).some(k => actual[k] !== this.saved.params[k])) {
      throw new Error('Os parâmetros após reiniciar não correspondem aos salvos.');
    }
    this.saved = null;
    return actual;
  }
  async setActivity(mode) {
    if (!this.ready || !this.info?.capabilities?.includes('controls')) throw new Error('Firmware de Controles V1B não identificado.');
    if (!Number.isInteger(mode) || mode < 0 || mode > 21) throw new Error('Atividade inválida.');
    const saved=await this.request('activity.set',{mode});
    if(saved?.persisted!==true) throw new Error('Atividade não confirmada na memória.');
    const actual=await this.request('activity.get');
    if(actual?.mode!==mode) throw new Error('Atividade lida diverge da escolha.');
    return actual;
  }
  async readDisplayMessage(){
    if (!this.ready || !this.info?.capabilities?.includes('display')) throw new Error('Firmware de Display V1B não identificado.');
    const value=await this.request('display.get');
    if(typeof value?.message!=='string'||value.message.length>64)throw new Error('Mensagem inválida no console.');
    return value.message;
  }
  async setDisplayMessage(message){
    if(typeof message!=='string'||message.length>64||/[^ -~]/.test(message))throw new Error('Use até 64 caracteres simples.');
    const saved=await this.request('display.set',{message});
    if(saved?.persisted!==true)throw new Error('Mensagem não confirmada na memória.');
    const actual=await this.readDisplayMessage();
    if(actual!==message)throw new Error('Mensagem lida diverge da escolha.');
    return actual;
  }
  async readNotes(){
    if (!this.ready || !this.info?.capabilities?.includes('sound')) throw new Error('Firmware de Som V1B não identificado.');
    const value=await this.request('sound.get');
    if(!Array.isArray(value?.notes)||value.notes.length!==10||value.notes.some(v=>!Number.isInteger(v)||v<100||v>2000))throw new Error('Mapa de notas inválido.');
    return value.notes;
  }
  async setNotes(notes){
    if(!Array.isArray(notes)||notes.length!==10||notes.some(v=>!Number.isInteger(v)||v<100||v>2000))throw new Error('Use dez frequências de 100 a 2.000 Hz.');
    const saved=await this.request('sound.set',{notes});
    if(saved?.persisted!==true)throw new Error('Notas não confirmadas na memória.');
    const actual=await this.readNotes();
    if(actual.some((v,i)=>v!==notes[i]))throw new Error('Notas lidas divergem das escolhas.');
    return actual;
  }
  async getColors(){
    if (!this.ready || !this.info?.capabilities?.includes('controls')) throw new Error('Firmware de Controles V1B não identificado.');
    const actual=await this.request('controls.get');
    if(!Array.isArray(actual?.colors) || actual.colors.length!==13 || actual.colors.some(c=>!/^#[0-9a-f]{6}$/i.test(c))) throw new Error('Mapa de cores inválido.');
    return actual.colors.map(c=>c.toLowerCase());
  }
  async setColors(colors){
    if(!Array.isArray(colors)||colors.length!==13||colors.some(c=>!/^#[0-9a-f]{6}$/i.test(c)))throw new Error('Defina as 13 cores.');
    const normalized=colors.map(c=>c.toLowerCase());
    const saved=await this.request('controls.set',{colors:normalized});
    if(saved?.persisted!==true)throw new Error('Cores não confirmadas na memória.');
    const actual=await this.getColors();
    if(actual.some((c,i)=>c!==normalized[i]))throw new Error('Cores lidas divergem das escolhas.');
    return actual;
  }
  async readStorage(){
    if (!this.ready || !this.info?.capabilities?.includes('storage')) throw new Error('Firmware de Armazenamento V1B não identificado.');
    const data=await this.request('storage.get');
    if(!data||typeof data.siteMessage!=='string'||typeof data.consoleMessage!=='string'||typeof data.sdChecked!=='boolean'||typeof data.sdPresent!=='boolean'||typeof data.sdText!=='string'||[data.siteMessage,data.consoleMessage,data.sdText].some(v=>v.length>64))throw new Error('Resposta de armazenamento inválida.');
    return data;
  }
  async saveSiteMessage(message){
    if(typeof message!=='string'||message.length>64||/[^ -~]/.test(message))throw new Error('Use até 64 caracteres simples.');
    if (!this.ready || !this.info?.capabilities?.includes('storage')) throw new Error('Firmware de Armazenamento V1B não identificado.');
    const saved=await this.request('storage.site.set',{message});
    if(saved?.persisted!==true)throw new Error('Mensagem não confirmada na memória.');
    const actual=await this.readStorage();
    if(actual.siteMessage!==message)throw new Error('Mensagem lida diverge da escolha.');
    return actual;
  }
  async close() {
    this.ready = false;
    if (this.reader) { await this.reader.cancel().catch(() => {}); await this.readTask; this.reader.releaseLock(); }
    if (this.writer) this.writer.releaseLock();
    if (this.port) await this.port.close().catch(() => {});
    this.port = this.reader = this.writer = null;
  }
}
