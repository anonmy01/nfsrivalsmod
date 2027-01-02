// node tests/test_lan_nativa.cjs
const fs=require('node:fs'), path=require('node:path'), assert=require('node:assert/strict');
const html=fs.readFileSync(path.join(__dirname,'../docs/LAN_NATIVA.html'),'utf8');
const script=html.split('<script>')[1].split('</script>')[0];
new Function(script);
const {etapas,resumo}=new Function(script.split('const root=')[0]+';return {etapas,resumo}')();
const n=etapas.reduce((sum,group)=>sum+group.length-1,0);
assert.equal(etapas.length,7);
assert.equal(etapas[0].length,4);
assert.equal(n,17);
assert.match(resumo(['sim','sim','']),/^N1/);
assert.match(resumo(['sim','sim','sim']),/^N2/);
assert.match(resumo([]),/^N1/);
assert.match(resumo(Array(n).fill('sim')),/Rodada completa/);
let i=0;
for(const [title,...items] of etapas){
 for(const item of items){
  const round=Array(n).fill('sim');
  round[i]='';
  assert.ok(resumo(round).startsWith(title+' — falta'));
  round[i]='nao';
  assert.ok(resumo(round).startsWith(title+' — bloqueado'));
  if(i){round[0]='nao';assert.match(resumo(round),/^N1/)}
  i++;
 }
}
console.log('OK',etapas.length,'etapas,',n,'observações, bloqueios e pendências');
