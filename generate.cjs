// node generate.cjs path/to/cvnss4_0_converter.pro.v5_0.audit_safe.js [vectors.tsv]
const fs = require("fs"), path = require("path"), crypto = require("crypto");
const file = path.resolve(process.argv[2]), src = fs.readFileSync(file, "utf8");
const hash = crypto.createHash("sha256").update(src).digest("hex");
if (hash !== "8137cdf0949444f5e7cec215befc9391d768701c9dafc5f93adcf3d0e58ba708")
  throw Error("Expected the SDK-pinned 5.0.0-audit-safe file");
const api = require(file);
if (!api.selfTest().ok) throw Error("Converter self-test failed");
function rows(name) {
  return JSON.parse(src.split("const " + name + " = Object.freeze(")[1].split(");")[0]);
}
const codes = [...new Set([...rows("BASE_ROWS").map(r=>r[2]),
  ...rows("PATCH_54").map(r=>r[1]), ...rows("PATCH_56").map(r=>r[1])])];
const initials = [...new Set(["", ...rows("INITIAL_PAIRS").map(r=>r[1])])];
function id(w) { return [...w].reduce((n,c)=>27*n+c.charCodeAt(0)-96,0); }
codes.sort((a,b)=>id(a)-id(b));
const table = codes.map(code=>{
  // 'b' leaves the chosen rime intact, including initial i before zero-onset i/y cleanup.
  const value = api.fromCvss("b"+code).cqn.slice(1);
  if(!/^[aeiouy][a-z]{0,3}$/.test(code) || value.length<1 || value.length>4 ||
     value.normalize("NFC")!==value) throw Error(code);
  return '    {'+id(code)+', u"'+value+'"}, // '+code;
});
fs.writeFileSync(path.join(__dirname,"rimes.inc"),"// CVSS 5.0.0-audit-safe, SHA-256 "+hash+"\n"+table.join("\n")+"\n");
console.log({codes:codes.length,initials:initials.length,tests:api.selfTest()});
if(process.argv[3]) {
  const out=fs.createWriteStream(process.argv[3]);
  for(const initial of initials) for(const code of codes) {
    const w=initial+code;
    for(const k of new Set([w, w[0].toUpperCase()+w.slice(1), w.toUpperCase()]))
      out.write(k+"\t"+api.fromCvss(k).cqn+"\n");
  }
  out.end();
}
