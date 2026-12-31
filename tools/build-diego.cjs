// Local lk2nd hardware description for Huawei diego. No Nokia/Xiaomi firmware.
const fs=require('fs'), crypto=require('crypto'), assert=require('assert');
const src=fs.readFileSync('../inputs/lk2nd-msm8952.img'), out=Buffer.from(src);
const hash=(b)=>crypto.createHash('sha256').update(b).digest('hex');
assert.equal(hash(src),'938d35fa5b2a6702af56b5082d19be2e3196bfec1a17bbc598b75614a9f63b05');
const start=311412,len=672,old=src.subarray(start,start+len);
assert.equal(old.readUInt32BE(0),0xd00dfeed);
assert.equal(old.readUInt32BE(4),len);
assert(old.includes('msm8940-huawei-trt-tl10'));
function cells(...nums){let b=Buffer.alloc(nums.length*4);nums.forEach((n,i)=>b.writeUInt32BE(n,i*4));return b}
const str=s=>Buffer.from(s+'\0');
const pad=b=>Buffer.concat([b,Buffer.alloc((-b.length)&3)]);
const dt=Buffer.alloc(len),names=[],blocks=[];
function node(s){blocks.push(cells(1),pad(str(s)))}
function end(){blocks.push(cells(2))}
function prop(name,value){
  let i=names.indexOf(name);if(i<0)i=names.push(name)-1;
  const offset=names.slice(0,i).reduce((n,x)=>n+x.length+1,0);
  blocks.push(cells(3,value.length,offset),pad(value));
}
const id='msm8940-huawei-diego';
node('');prop('#address-cells',cells(2));prop('#size-cells',cells(2));
prop('model',str(id));prop('qcom,msm-id',cells(313,0));
prop('qcom,board-id',cells(...Array.from({length:7},(_,i)=>[0x1f9a+i,0]).flat()));
node('chosen');end();
node('memory@80000000');prop('device_type',str('memory'));prop('reg',cells(0,0x80000000,0,0));end();
node('lk2nd');prop('model',str('Huawei Enjoy 6S (diego)'));prop('compatible',str('huawei,diego'));prop('lk2nd,dtb-files',str(id));end();
node('lk2nd-hw');end();end();blocks.push(cells(9));
const tree=Buffer.concat(blocks),strings=Buffer.concat(names.map(str));
assert(56+tree.length+strings.length<=len);
cells(0xd00dfeed,len,56,56+tree.length,40,17,16,0,strings.length,tree.length).copy(dt);
tree.copy(dt,56);strings.copy(dt,56+tree.length);dt.copy(out,start);
function bootID(b){
 const h=crypto.createHash('sha1');let p=2048;
 for(const i of [8,16,24]){let n=b.readUInt32LE(i);h.update(b.subarray(p,p+n));h.update(b.subarray(i,i+4));p+=Math.ceil(n/2048)*2048}
 return h.digest()
}
assert(bootID(src).equals(src.subarray(576,596)));
bootID(out).copy(out,576);
assert(src.subarray(2048,start).equals(out.subarray(2048,start)));
assert(src.subarray(start+len).equals(out.subarray(start+len)));
assert(out.length<512*1024);
fs.writeFileSync('diego-lk2nd.dtb',dt);
fs.writeFileSync('lk2nd-diego-test.img',out);
console.log(hash(out));
