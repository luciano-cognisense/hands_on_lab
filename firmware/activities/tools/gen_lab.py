"""Gera core/lab_art.c e lab_art.h: telas do Laboratorio pre-desenhadas (vale para console e web).
Uso: python3 tools/gen_lab.py   (precisa de Pillow e das fontes Liberation)."""
import pathlib
from PIL import Image,ImageDraw,ImageFont
ROOT=pathlib.Path(__file__).resolve().parent.parent
ART=ROOT/'tools'/'art'
PAPER=(245,243,236); INK=(34,48,60); OR=(188,93,34); AM=(245,158,11); RULE=(222,220,214)
WHITE=(255,255,255); GRAY=(150,152,156); GREEN=(52,128,86); BLUE=(58,110,200)
def F(s,b=True): return ImageFont.truetype('/usr/share/fonts/truetype/liberation/LiberationSans-%s.ttf'%('Bold' if b else 'Regular'),s)
def canvas(w=320,h=240,c=PAPER):
    im=Image.new('RGB',(w,h),c); return im,ImageDraw.Draw(im)
def R(d,x,y,w,h,fill=None,outline=None,r=0):
    d.rounded_rectangle([x,y,x+w-1,y+h-1],radius=r,fill=fill,outline=outline)
def txt(d,x,y,t,f,c=INK,a='la'): d.text((x,y),t,font=f,fill=c,anchor=a)
def load(n): return Image.open(ART/n).convert('RGB')
# cores base dos blocos (manual/v1b/v1b.js). INK_C: versao escurecida para texto em fundo claro.
BC=[(108,77,217),(40,120,212),(48,164,108),(242,184,36),(239,123,50),(217,79,138)]
INK_C=[tuple(int(v*f) for v in c) for c,f in zip(BC,(1,.9,.72,.6,.72,.85))]
ON_C=[WHITE,WHITE,WHITE,INK,INK,WHITE]
def recolor(im,c):   # troca os detalhes laranja da moldura pela cor do bloco
    px=[]
    for r,g,b in im.getdata():
        if r>g+40 and r>b+40:
            a=min(1.0,(r-b)/150)
            px.append(tuple(int(PAPER[k]*(1-a)+c[k]*a) for k in range(3)))
        else: px.append((r,g,b))
    im.putdata(px); return im
def key(n):
    im=Image.open(ART/n).convert('RGBA')
    px=list(im.getdata())
    im.putdata([(r,g,b,0 if r>240 and b>240 and g<30 else a) for r,g,b,a in px]); return im
def button(im,d,kind,x,y=218):
    if kind=='x':
        big=Image.new('RGBA',(72,72),(0,0,0,0)); e=ImageDraw.Draw(big); e.ellipse([0,0,71,71],fill=BLUE)
        e.text((36,36),'X',font=F(46),fill=WHITE,anchor='mm'); g=big.resize((18,18),Image.LANCZOS)
    else: g=key('button_%s.png'%kind).resize((18,18),Image.LANCZOS)
    im.paste(g,(x,y),g)
# icones em traco, no estilo da arte do splash (grade 100x70)
def icon(kind,w,h):
    AM=BC[[b[0] for b in BLOCKS].index(kind)]
    k=8; im=Image.new('RGB',(100*k,70*k),WHITE); d=ImageDraw.Draw(im); W=int(3*k)
    P=lambda *v:[x*k for x in v]
    rr=lambda b,r=4,fill=None,c=INK: d.rounded_rectangle(P(*b),radius=r*k,outline=c,width=W,fill=fill)
    ln=lambda pts,c=INK: d.line([(x*k,y*k) for x,y in pts],fill=c,width=W,joint='curve')
    node=lambda x,y,c=AM: d.ellipse(P(x-4,y-4,x+4,y+4),outline=c,width=W,fill=WHITE)
    if kind=='energia':
        rr((24,20,72,52),6); d.rectangle(P(72,30,78,42),fill=INK)
        d.polygon([(x*k,y*k) for x,y in [(51,24),(39,39),(47,39),(43,49),(58,32),(49,32),(55,24)]],fill=AM)
        ln([(24,36),(10,36),(6,44)]); node(6,48); ln([(78,36),(90,36),(94,28)]); node(94,24)
    elif kind=='cerebro':
        rr((30,15,70,55),5); rr((41,26,59,44),2,fill=AM,c=AM)
        for i in (38,50,62): ln([(i,15),(i,7)]); ln([(i,55),(i,63)])
        for j in (23,35,47): ln([(30,j),(20,j)]); ln([(70,j),(80,j)])
        node(16,35); node(84,35)
    elif kind=='controles':
        rr((10,14,90,58),20)
        d.rectangle(P(25,32,45,40),fill=INK); d.rectangle(P(31,26,39,46),fill=INK)
        for x,y,f in ((68,26,0),(59,36,0),(77,36,1),(68,46,0)):
            d.ellipse(P(x-5,y-5,x+5,y+5),outline=AM if f else INK,width=W,fill=AM if f else WHITE)
    elif kind=='display':
        rr((14,8,86,54),5); rr((22,16,78,46),2)
        ln([(28,40),(40,28),(50,37),(58,31),(72,40)],AM); d.ellipse(P(62,20,70,28),fill=AM)
        ln([(50,54),(50,62)]); ln([(34,63),(66,63)])
    elif kind=='som':
        d.rectangle(P(20,27,32,45),fill=INK); d.polygon([(x*k,y*k) for x,y in [(32,27),(52,10),(52,62),(32,45)]],fill=INK)
        for r in (12,24,36): d.arc(P(52-r,36-r,52+r,36+r),-42,42,fill=AM,width=W)
    else:
        ln([(30,8),(62,8),(74,20),(74,62),(30,62),(30,8)])
        for i in (38,47,56): ln([(i,15),(i,25)],AM)
        rr((38,40,66,54),2)
    return im.resize((w,h),Image.LANCZOS)

BLOCKS=[('energia','ENERGIA','ENERGIA',['Acionar a chave','Comparar brilhos','Carregar a bateria','Rota da energia','Ver na tela'],['Bancada: X.','Na tela:','último item.']),
 ('cerebro','CÉREBRO','CÉREBRO',['Instalar o ESP32','Reiniciar e reconhecer','Blink personalizado','Ver na tela'],['Bancada: X.','Na tela:','último item.']),
 ('controles','CONTROLES','CONTROLES',['Sortear uma cor','Botões e cores','Combinações','Ver na tela'],['Bancada: X.','Na tela:','último item.']),
 ('display','DISPLAY','DISPLAY',['Verificar a imagem','Mudar cores','Exibir textos','Desenhar pixels','Carregar imagem'],['Para voltar,','segure','SELECT+START']),
 ('som','SOM','SOM',['Teste de som','Sons por botão','Piano','Genius'],['Para voltar,','segure','SELECT+START']),
 ('arquivos','ARMAZENAMENTO','ARQUIVOS',['Conteúdo interno','Cartão SD','Comparar origens','Do site ao console','Do console ao site'],['Para voltar,','segure','SELECT+START'])]
RUNS=[True]*6
def light(c,t=.35): return tuple(int(v+(255-v)*t) for v in c)
def card(i):
    # carrossel de blocos: fundo escuro de bancada, para nao parecer o carrossel de consoles
    DK=tuple(int(14+v*.16) for v in BC[i]); MUT=(150,160,172)
    im,d=canvas(c=DK)
    txt(d,16,11,'HANDS ON LAB',F(11),(240,238,230)); txt(d,304,11,'ATIVIDADES',F(11),light(BC[i]),'ra'); R(d,16,30,288,3,fill=BC[i])
    for side,x in ((i-1,-14),(i+1,277)):
        R(d,x,82,57,60,fill=WHITE,r=6); s=icon(BLOCKS[side%6][0],70,49)
        im.paste(s.crop((35,0,70,49)) if x<100 else s.crop((0,0,35,49)),(6 if x<100 else 279,91))
    k,name,_,acts,_=BLOCKS[i]
    R(d,70,39,180,149,fill=BC[i],r=10); R(d,75,45,170,137,fill=WHITE,r=6)
    txt(d,86,53,'BLOCO %d'%(i+1),F(9),GRAY)
    im.paste(icon(k,116,81),(102,65))
    txt(d,160,155,name,F(15 if len(name)<12 else 13),a='mm')
    for x,sg in ((58,-1),(262,1)):
        d.line([(x-3*sg,110),(x+3*sg,117),(x-3*sg,124)],fill=light(BC[i]),width=3,joint='curve')
    R(d,16,211,288,1,fill=(70,80,92))
    button(im,d,'a',16); txt(d,36,222,'ATIVIDADES',F(10),(240,238,230))
    txt(d,304,222,'<  >  ESCOLHER',F(10),MUT,'ra')
    return im
def listbg(i):
    im,d=canvas(); k,_,short,acts,hint=BLOCKS[i]
    txt(d,16,11,'HANDS ON LAB',F(11)); txt(d,304,11,short,F(11),INK_C[i],'ra'); R(d,16,30,288,3,fill=BC[i])
    txt(d,16,42,'ATIVIDADES',F(11))
    R(d,205,72,99,118,fill=WHITE,outline=RULE); R(d,205,72,99,4,fill=BC[i]); im.paste(icon(k,84,59),(213,80))
    for n,t in enumerate(hint): txt(d,254,152+n*13,t,F(10,False),a='mm')
    R(d,16,211,288,1,fill=RULE)
    if RUNS[i]:
        button(im,d,'a',16); txt(d,36,222,'ABRIR',F(10)); button(im,d,'x',112); txt(d,132,222,'FEITA',F(10))
    else:
        button(im,d,'x',16); txt(d,36,222,'MARCAR FEITA',F(10))
    button(im,d,'b',216); txt(d,236,222,'BLOCOS',F(10))
    return im
def row(i,j,sel):
    im,d=canvas(186,21)
    if sel: R(d,0,0,185,21,fill=WHITE,outline=RULE); R(d,0,0,4,21,fill=BC[i])
    txt(d,11,5,'%d.%d  %s'%(i+1,j+1,BLOCKS[i][3][j]),F(11,False))
    return im
def tag(t,c,sel):
    im,d=canvas(52,13,WHITE if sel else PAPER); txt(d,51,1,t,F(9),c,'ra'); return im
def badge(t,c,fg):
    im,d=canvas(48,14,WHITE); R(d,0,0,48,14,fill=c,r=7); txt(d,24,7,t,F(8 if len(t)<8 else 7),fg,'mm'); return im
def count(n,m):
    im,d=canvas(60,14); txt(d,59,2,'%d DE %d'%(n,m),F(10,False),a='ra'); return im
sprites=[('splash',load('splash.png'))]
sprites+=[('card%d'%i,card(i)) for i in range(6)]
sprites+=[('list%d'%i,listbg(i)) for i in range(6)]
rows=[(i,j) for i in range(6) for j in range(len(BLOCKS[i][3]))]
sprites+=[('row%d_%d'%(n,s),row(i,j,s)) for n,(i,j) in enumerate(rows) for s in (0,1)]
sprites+=[('done%d'%s,tag('FEITA',GREEN,s)) for s in (0,1)]+[('next%d_%d'%(b,s),tag('PRÓXIMA',INK_C[b],s)) for b in range(6) for s in (0,1)]
sprites+=[('badge_next%d'%b,badge('PRÓXIMO',BC[b],ON_C[b])) for b in range(6)]+[('badge_done',badge('COMPLETO',GREEN,WHITE))]
sprites+=[('count%d_%d'%(n,m),count(n,m)) for m in (3,4,5) for n in range(m+1)]
# paleta unica: cores fixas (desenhadas pelo codigo) + 248 tiradas das artes
fixed=[PAPER,WHITE,AM,RULE,OR]+BC
W=320; H=sum(s.height for _,s in sprites)
sheet=Image.new('RGB',(W,H),PAPER); y=0
for _,s in sprites: sheet.paste(s,(0,y)); y+=s.height
q=sheet.quantize(244,method=Image.MEDIANCUT,dither=Image.NONE).getpalette()[:244*3]
pal=list(fixed)+[tuple(q[i:i+3]) for i in range(0,len(q),3)]
pimg=Image.new('P',(1,1)); flat=[v for c in pal for v in c]; pimg.putpalette(flat+flat[:3]*(256-len(pal)))
def rle(data):
    out=[];i=0
    while i<len(data):
        j=i
        while j<len(data) and data[j]==data[i] and j-i<255: j+=1
        out+=[j-i,data[i] if data[i]<len(pal) else 0]; i=j
    return out
c=['// Gerado por tools/gen_lab.py. Nao editar.','#include "lab_art.h"',
   'const uint32_t lab_palette[LAB_COLORS]={%s};'%','.join('0x%02x%02x%02x'%p for p in pal)]
table=[];total=0
for name,s in sprites:
    data=rle(list(s.quantize(palette=pimg,dither=Image.NONE).getdata())); total+=len(data)
    c.append('static const uint8_t d_%s[]={%s};'%(name,','.join(map(str,data))))
    table.append('{%d,%d,d_%s}'%(s.width,s.height,name))
def idx(n): return [k for k,_ in sprites].index(n)
c.append('const lab_sprite_t lab_sprites[]={%s};'%','.join(table))
(ROOT/'core'/'lab_art.c').write_text('\n'.join(c)+'\n')
h=['// Gerado por tools/gen_lab.py. Nao editar.','#pragma once','#include <stdint.h>','#define LAB_COLORS %d'%len(pal),
 'typedef struct { uint16_t w,h; const uint8_t *rle; } lab_sprite_t;','extern const uint32_t lab_palette[LAB_COLORS];','extern const lab_sprite_t lab_sprites[];',
 'enum { LAB_PAPER, LAB_WHITE, LAB_AMBER, LAB_RULE, LAB_ORANGE, LAB_BLOCK };']
for n,first in [('SPLASH','splash'),('CARD','card0'),('LIST','list0'),('ROW','row0_0'),('DONE','done0'),('NEXT','next0_0'),('BADGE_NEXT','badge_next0'),('BADGE_DONE','badge_done'),('COUNT3','count0_3'),('COUNT4','count0_4'),('COUNT5','count0_5')]:
    h.append('#define LAB_SPR_%s %d'%(n,idx(first)))
(ROOT/'core'/'lab_art.h').write_text('\n'.join(h)+'\n')
print(len(sprites),'sprites,',total,'bytes,',len(pal),'cores')
