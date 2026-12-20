(()=>{
 const slugs=['energia','processador','controles','display','som','armazenamento','finalizacao'];
 const i=slugs.findIndex(s=>location.pathname.includes('/'+s+'/'));
 function remember(hash){try{localStorage.setItem('hol-v1c-leitura',JSON.stringify({i,hash}))}catch{}}
 const current=()=>remember(location.hash||'#top');
 current();window.addEventListener('hashchange',current);
 if(i===0)new MutationObserver(current).observe(document.getElementById('content'),{childList:true});
 document.querySelectorAll('.lab-link').forEach(link=>{
   link.addEventListener('click',()=>remember('#'+new URL(link.href).searchParams.get('de').split('-')[1]));
 });
})();
// Preserve a ficha somente ao sair para o diagnóstico, até o próximo retorno na aba.
(()=>{
 const form=document.querySelector('#ficha');
 if(!form)return;
 const items=[...form.querySelectorAll('[id^="item-"]')];
 const key='hol-v1c-ficha-retorno';
 try{
  const raw=sessionStorage.getItem(key);
  if(raw){
   const entry=JSON.parse(raw);
   for(const item of items)if(typeof entry[item.id]==='string')item.value=entry[item.id];
   items[0].dispatchEvent(new Event('input'));sessionStorage.removeItem(key)
  }
 }catch{}
 document.querySelector('.lab-link').addEventListener('click',e=>{
  try{sessionStorage.setItem(key,JSON.stringify(Object.fromEntries(items.map(item=>[item.id,item.value]))))}
  catch{if(!confirm('A ficha não poderá ser recuperada ao voltar. Já guardou seus dados e deseja sair?'))e.preventDefault()}
 });
})();
