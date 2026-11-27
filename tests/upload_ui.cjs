const {chromium}=require('playwright');
const fs=require('fs'),path=require('path'),assert=require('assert');
(async()=>{
 const browser=await chromium.launch({headless:true,executablePath:'/Applications/Google Chrome.app/Contents/MacOS/Google Chrome'});
 const page=await browser.newPage();const errors=[],uploads=[];
 page.on('pageerror',e=>errors.push(e.message));
 const state={version:'2.1.8',token:'test',message:'Bereit',playing:false,connecting:false,title:'Radio',volume:60,batteryEnabled:false,batteryScale:2,catalog:{stations:[],podcasts:[],playlists:[],rfid:[]}};
 await page.route('http://radio.test/**',async route=>{
  const req=route.request(),url=new URL(req.url());
  if(url.pathname==='/')return route.fulfill({contentType:'text/html',body:fs.readFileSync(path.join(__dirname,'../web/classic.html'),'utf8')});
  let data={};
  if(url.pathname==='/api/state')data=state;
  else if(url.pathname==='/api/files')data={files:[],freeBytes:10000000};
  else if(url.pathname==='/api/upload-raw'){
   uploads.push({path:url.searchParams.get('path'),type:req.headers()['content-type'],bytes:req.postDataBuffer()});data={message:'Datei gespeichert'};
  }
  return route.fulfill({contentType:'application/json',body:JSON.stringify(data)});
 });
 await page.goto('http://radio.test/');
 await page.locator('#version').getByText(/2.1.8/).waitFor();
 await page.locator('[data-tab="files"]').click();
 const contents=Buffer.from([0,1,2,3,255,10,13]);
 await page.locator('#fileInput').setInputFiles({name:'Hörspiel.mp3',mimeType:'audio/mpeg',buffer:contents});
 await page.waitForFunction(()=>document.querySelector('#fileInput').value==='');
 assert.equal(uploads.length,1);assert.equal(uploads[0].path,'/Hörspiel.mp3');
 assert.equal(uploads[0].type,'application/octet-stream');assert.deepEqual(uploads[0].bytes,contents);
 await page.evaluate(d=>showPlayback({...d,connecting:true,playing:true}),state);
 await page.locator('#downloadInfo').getByText('Verbinde mit dem Sender …').waitFor();
 assert.deepEqual(errors,[]);await browser.close();
 console.log('Browser: raw MP3 upload preserves bytes, Unicode filename, content type and connection feedback; no JS errors.');
})().catch(e=>{console.error(e);process.exit(1)});
