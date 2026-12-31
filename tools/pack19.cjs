const fs=require("fs"),z=require("zlib"),crypto=require("crypto"),assert=require("assert");
const original=fs.readFileSync("../inputs/boot-original.img");
const dt=original.subarray(10572828,10572828+252517);
assert.equal(dt.readUInt32BE(0),0xd00dfeed);assert.equal(dt.readUInt32BE(4),dt.length);
const probe=fs.readFileSync("pe.bin"),efi=fs.readFileSync("volume.bin");
assert(probe.includes(efi));assert.equal(probe.readUInt32LE(56),0x644d5241);
assert(probe.length<0x600000);assert(probe.includes(fs.readFileSync('core.bin')));assert(probe.includes(fs.readFileSync('hob.bin')));
const kernel=Buffer.concat([z.gzipSync(probe),dt]);
const rd=Buffer.alloc(2048); const hdr=Buffer.alloc(2048);original.copy(hdr,0,0,40);
hdr.writeUInt32LE(kernel.length,8);hdr.writeUInt32LE(rd.length,16);hdr.writeUInt32LE(0,24);
const h=crypto.createHash("sha1");
for(let [i,b] of [[8,kernel],[16,rd],[24,Buffer.alloc(0)]])h.update(b).update(hdr.subarray(i,i+4));
h.digest().copy(hdr,576);
const img=Buffer.concat([hdr,kernel,Buffer.alloc((-kernel.length)&2047),rd]);
fs.writeFileSync("diego-winpe-v19.img",img);
console.log(img.length,crypto.createHash("sha256").update(img).digest("hex"));








