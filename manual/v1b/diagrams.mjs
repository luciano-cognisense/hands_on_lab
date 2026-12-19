// Schematic teaching aids; not PCB placement or wiring instructions.
export function diagramFor(id){
 if(id==='1.4')return `<figure class="teaching-diagram" aria-label="Diagrama conceitual do caminho da energia"><div class="diagram-flow"><span>Bateria</span><b aria-hidden="true">→</b><span>Chave</span><b aria-hidden="true">→</b><span>Conversores</span><b aria-hidden="true">→</b><span>Linhas 3,3 V e 5 V</span></div><figcaption>Esquema conceitual. Posição e orientação reais dos módulos devem ser conferidas nas fotos da PCB V1B.</figcaption></figure>`;
 if(id==='2.3')return `<figure class="teaching-diagram" aria-label="Compartilhamento do GPIO48"><div class="diagram-flow"><span>ESP32-S3 · GPIO48</span><b aria-hidden="true">→</b><span>LED RGB · blocos sem display</span><span class="diagram-or">ou</span><span>Clock SPI · com display</span></div><figcaption>Na V1B as duas funções compartilham o pino. Faça o Blink com o display desconectado. Com display, o LED pode acender como ruído.</figcaption></figure>`;
 return '';
}
