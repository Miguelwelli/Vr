// Teste opcional em Chromium com Playwright. Só toca os arquivos do projeto.
const { chromium } = require('playwright');
const assert = require('node:assert/strict');
const path = require('node:path');
const { pathToFileURL } = require('node:url');

(async function test() {
 const browser = await chromium.launch({
    executablePath: process.env.CHROMIUM || undefined,
    args: ['--allow-file-access-from-files','--autoplay-policy=no-user-gesture-required']
 });
 try {
  const page = await browser.newPage({viewport:{width:1280,height:720}});
  const errors=[];
  page.on('pageerror',e=>errors.push(String(e)));
  await page.route(/^https?:/,route=>route.abort());
  await page.addInitScript(()=>{
    window.errors=[]; window.states=[];
    window.LumeMusic={
      ready(){}, cancel(){}, error(e){errors.push(e)},
      state(name,artist,list,playing,t){states.push({name,playing,t})},
      lookup(id,source){
        const track={id:'test',title:'Teste <A>',duration:175,user:{name:'Autor'},is_streamable:true};
        const json=source==='home'?{data:[]}:source==='audius'?{data:[track]}:
           {results:[{trackId:42,trackName:'Faixa de teste',artistName:'Artista',previewUrl:'https://example.invalid/test.m4a'}]};
        setTimeout(()=>window.LumeData(id,JSON.stringify(json),''),30);
      }
    };
  });
  await page.goto(pathToFileURL(path.resolve(__dirname,'../../app/src/main/assets/lume-musica/index.html')).href);
  const cmd = key=>page.evaluate(k=>LumeCmd(k),key);
  await cmd('OK');
  await page.waitForFunction(()=>audio.currentTime>.65&&demoLevels.length>0,null,{timeout:9000});
  const t0 = await page.evaluate(()=>{
    LumeVisible(false);
    window.changes=0;
    new MutationObserver(list=>changes+=list.length).observe(document.getElementById('progress'),{attributes:true});
    return audio.currentTime;
  });
  await page.waitForTimeout(1500);
  const data=await page.evaluate(()=>[audio.currentTime,changes,raf,states[states.length-1].name]);
  assert.ok(data[0]>t0+.5,'O áudio deve avançar no menu');
  assert.deepEqual(data.slice(1),[0,0,'Horizonte']);
  await cmd('toggle');
  assert.equal(await page.evaluate(()=>audio.paused),true);
  await cmd('next');
  await page.waitForFunction(()=>states[states.length-1].name==='Teu Sinal');
  await cmd('prev');
  await page.waitForFunction(()=>states[states.length-1].name==='Horizonte');
  await page.evaluate(()=>LumeVisible(true));
  await cmd('open');
  assert.equal(await page.evaluate(()=>document.activeElement.id),'play');
  await cmd('pause');
  await page.evaluate(()=>go('search',true));
  await page.fill('#query','teste');
  await page.waitForSelector('#results .badge.preview',{timeout:6000});
  assert.deepEqual(await page.locator('#results .badge').allTextContents(),['Completa','Prévia 30s']);
  assert.deepEqual(await page.evaluate(()=>window.errors),[]);
  assert.deepEqual(errors,[]);
  console.log('OK • faixa local, visualizador, Voltar, foco, quatro comandos e selos com dados de teste.');
 } finally {await browser.close()}
})().catch(e=>{console.error(e);process.exitCode=1});
