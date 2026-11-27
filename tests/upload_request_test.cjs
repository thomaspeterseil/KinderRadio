const fs=require('fs'),vm=require('vm'),assert=require('assert');
const html=fs.readFileSync(__dirname+'/../web/classic.html','utf8');
for(const script of html.matchAll(/<script[^>]*>([\s\S]*?)<\/script>/g))new vm.Script(script[1]);
const source=html.slice(html.indexOf('async function uploadFiles('),html.indexOf("for(const id of ['#fileInput'"));
const elements={},requests=[];
const file={name:'Hörspiel.mp3',size:7};
class XHR{
 constructor(){this.upload={};this.headers={};}
 open(method,url){this.method=method;this.url=url;}
 setRequestHeader(k,v){this.headers[k]=v;}
 send(body){requests.push(this);this.body=body;this.status=200;this.responseText='{"message":"Datei gespeichert"}';this.upload.onprogress({lengthComputable:true,loaded:7,total:7});this.onload();}
}
const ctx={XMLHttpRequest:XHR,token:'token',path:'/Bücher',$:s=>elements[s]||=( {} ),notice:()=>{},files:async()=>{},encodeURIComponent};
vm.createContext(ctx);vm.runInContext(source,ctx);
(async()=>{
 await ctx.uploadFiles([file]);assert.equal(requests.length,1);
 assert.equal(requests[0].body,file);assert.equal(requests[0].headers['Content-Type'],'application/octet-stream');
 const url=new URL(requests[0].url,'http://radio.test');assert.equal(url.pathname,'/api/upload-raw');assert.equal(url.searchParams.get('path'),'/Bücher/Hörspiel.mp3');assert.equal(url.searchParams.get('size'),'7');
 assert.equal(elements['#progress'].hidden,true);assert.equal(elements['#fileInput'].value,'');
 console.log('All page scripts parse; upload sends the original File, raw content type, UTF-8 path and length; progress is cleared. XHR simulated.');
})().catch(e=>{console.error(e);process.exit(1)});
