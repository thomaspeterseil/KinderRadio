const {chromium}=require('playwright');
const fs=require('fs'),path=require('path'),assert=require('assert');
(async()=>{
const browser=await chromium.launch({headless:true,executablePath:"/Applications/Google Chrome.app/Contents/MacOS/Google Chrome"});const page=await browser.newPage({viewport:{width:1100,height:950}});const errors=[];page.on('pageerror',e=>errors.push(e.message));
const state={version:'test7',token:'test',volume:60,title:'Bereit',batteryEnabled:false,batteryScale:2,catalog:{stations:[{id:'s1',name:'Radio Eins',url:'https://example.org/radio'}],playlists:[{id:'l1',name:'Geschichten',items:['/Buch']}],podcasts:[{id:'p1',name:'Ganz schön mutig',url:'https://example.org/feed'}],rfid:[]}};
let reader={enabled:false,ready:false,learning:false,uid:'',message:'RFID deaktiviert'},ops=[];
await page.route('http://radio.test/**',async route=>{
 const req=route.request(),url=new URL(req.url());let d;
 if(url.pathname==='/')return route.fulfill({contentType:'text/html',body:fs.readFileSync(path.join(__dirname,'../web/classic.html'),'utf8')});
 if(url.pathname==='/api/state')d=state;
 else if(url.pathname==='/api/rfid')d=reader;
 else {const b=req.postDataJSON();ops.push(b);d={message:'Gespeichert'};
 if(b.op==='rfidEnabled'){reader.enabled=b.enabled;reader.ready=b.enabled;reader.message='Kartenleser bereit';}
 if(b.op==='rfidLearn'){reader.learning=true;reader.uid='';setTimeout(()=>{reader.learning=false;reader.uid='04AABBCC';reader.message='Karte erkannt';},250);}
 if(b.op==='rfidSave'){const c={id:b.uid,name:b.name,kind:b.kind,target:b.target,resume:b.resume};state.catalog.rfid=state.catalog.rfid.filter(x=>x.id!==b.uid).concat(c);}
 if(b.op==='rfidDelete')state.catalog.rfid=state.catalog.rfid.filter(x=>x.id!==b.uid);
 }
 return route.fulfill({contentType:'application/json',body:JSON.stringify(d)});
});
await page.goto('http://radio.test/');await page.getByRole('button',{name:'RFID-Karten',exact:true}).click();
await page.getByLabel('RC522-Kartenleser aktivieren').check();await page.waitForFunction(()=>document.querySelector('#rfidStatus').textContent==='Kartenleser bereit');
await page.getByRole('button',{name:'Karte einlesen',exact:true}).click();await page.locator('#cardEditor').waitFor({state:'visible'});
assert.equal(ops.filter(o=>['station','playlist','episode'].includes(o.op)).length,0);
await page.getByLabel('Name',{exact:true}).last().fill('Mutmachkarte');await page.locator('#cardKind').selectOption('podcasts');await page.locator('#cardTarget').selectOption('p1');await page.locator('#cardForm').getByRole('button',{name:'Speichern',exact:true}).click();
await page.locator('#rfidList').getByText('Mutmachkarte',{exact:true}).waitFor();assert.equal(state.catalog.rfid[0].target,'p1');
await page.locator('#rfidList').getByRole('button',{name:'Bearbeiten'}).click();await page.locator('#cardKind').selectOption('playlists');await page.locator('#cardTarget').selectOption('l1');await page.locator('#cardForm').getByRole('button',{name:'Speichern',exact:true}).click();await page.locator('#cardEditor').waitFor({state:'hidden'});assert.equal(state.catalog.rfid[0].kind,'playlists');
await page.screenshot({path:path.join(__dirname,'../rfid-preview.png'),fullPage:true});
page.on('dialog',d=>d.accept());await page.locator('#rfidList').getByRole('button',{name:'Löschen'}).click();await page.getByText('Noch keine Karten zugewiesen.').waitFor();assert.equal(state.catalog.rfid.length,0);
assert.deepEqual(errors,[]);await browser.close();console.log('Browser with mock API: enable, learn without playback, assign podcast, change to playlist, delete; no JS errors.');
})().catch(e=>{console.error(e);process.exit(1)});
