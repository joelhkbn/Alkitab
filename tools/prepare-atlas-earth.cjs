// Produce offline regional physical geometry from Natural Earth v5.1.2's
// ne_10m_*.geojson files. Usage: node tools/prepare-atlas-earth.cjs DIR [output]
// DIR may have short names land.json, lakes.json, rivers_lake_centerlines.json.
const fs = require('fs');
const path = require('path');
const input = process.argv[2];
if (!input) throw Error('Usage: node tools/prepare-atlas-earth.cjs DIR [output]');
const output = process.argv[3] || path.join(__dirname, '..', 'src', 'atlas_earth.inl');
const bounds = [10, 16, 60, 53]; // west, south, east, north
const [west,south,east,north] = bounds;
const edges = [[0,west,1],[0,east,-1],[1,south,1],[1,north,-1]];
const same = (p,q) => Math.abs(p[0]-q[0])+Math.abs(p[1]-q[1]) < 1e-9;
function validPoint(p) {
    if (!Array.isArray(p) || !Number.isFinite(p[0]) || !Number.isFinite(p[1])) {
        throw Error('Invalid coordinate in Natural Earth input');
    }
    return p.slice(0,2);
}
function read(n) {
    const candidates = ['ne_10m_'+n+'.geojson', n+'.json'];
    const file = candidates.map(f=>path.join(input,f)).find(f=>fs.existsSync(f));
    if (!file) throw Error('Missing layer: '+n);
    const gj = JSON.parse(fs.readFileSync(file,'utf8').replace(/^\uFEFF/,''));
    if (gj.type !== 'FeatureCollection' || !Array.isArray(gj.features)) throw Error('Expected FeatureCollection: '+n);
    return gj.features;
}
function clipRing(ring) {
    let r = ring.map(validPoint);
    if (r.length > 1 && same(r[0],r[r.length-1])) r.pop();
    for (const [i,k,s] of edges) {
        if (!r.length) break;
        const prior = r;
        r = [];
        const inside = p => s*(p[i]-k) >= 0;
        const cross = (p,q) => {
            const t = (k-p[i])/(q[i]-p[i]);
            const n = [p[0]+t*(q[0]-p[0]),p[1]+t*(q[1]-p[1])];
            n[i] = k;
            return n;
        };
        let p=prior[prior.length-1];
        for (const q of prior) {
            if (inside(p) !== inside(q)) r.push(cross(p,q));
            if (inside(q)) r.push(q);
            p=q;
        }
    }
    return r;
}
function clipEdge(p,q) {
    const delta=[q[0]-p[0],q[1]-p[1]];
    let begin=0,end=1;
    for (const [i,k,s] of edges) {
        const m=s*delta[i], c=s*(p[i]-k);
        if (m === 0) { if(c<0) return null; continue; }
        const t=-c/m;
        if (m>0) begin=Math.max(begin,t);
        else end=Math.min(end,t);
    }
    if (begin>=end) return null;
    return [begin,end].map(t=>[p[0]+t*delta[0],p[1]+t*delta[1]]);
}
function clipLine(coords) {
    const line=coords.map(validPoint);
    const result=[];
    let chain=[];
    function flush() { if (chain.length>1) result.push(chain); chain=[]; }
    for (let j=1; j<line.length; j++) {
        const clipped=clipEdge(line[j-1],line[j]);
        if (!clipped) { flush(); continue; }
        const [p,q]=clipped;
        if (chain.length && same(chain[chain.length-1],p)) chain.push(q);
        else { flush(); chain=[p,q]; }
    }
    flush();
    return result;
}

// Preserve the extra resolution where local story maps zoom in tightly. Outside
// that window, simplify much more aggressively for quick Win32 paint/resize.
function simplify(coords,type) {
    if(coords.length<=4) return coords;
    const local = ([x,y])=>x>=30 && x<=37.5 && y>=27 && y<=36;
    const ring=type!==2;
    let pivot=coords.length - 1;
    if(ring){
        const p=coords[0];
        let far=0;
        for(let i=1;i<coords.length;i++){
            const d=(coords[i][0]-p[0])**2+(coords[i][1]-p[1])**2;
            if(d>far){far=d; pivot=i;}
        }
    }
    const chain=ring?[...coords,coords[0]]:coords;
    const keep=new Uint8Array(chain.length);
    keep[0]=keep[pivot]=keep[chain.length-1]=1;
    const stack=[[0,pivot]];
    if(ring) stack.push([pivot,chain.length-1]);
    while(stack.length){
        const [a,b]=stack.pop();
        const [x,y]=chain[a];
        const dx=chain[b][0]-x,dy=chain[b][1]-y;
        const len=dx*dx+dy*dy;
        let idx=-1, worst=1.0;
        for(let i=a+1;i<b;i++) {
            const [xx,yy]=chain[i], vx=xx-x, vy=yy-y;
            const t=len>0?Math.min(1,Math.max(0,(vx*dx+vy*dy)/len)):0;
            const dist=(vx-t*dx)**2+(vy-t*dy)**2;
            const max=local(chain[i]) ? (type===0?0.0015:0.0005) : (type===0?0.012:0.006);
            const score=dist/(max*max);
            if(score>worst){worst=score;idx=i;}
        }
        if(idx>=0){keep[idx]=1;stack.push([a,idx],[idx,b]);}
    }
    const result=coords.filter((p,i)=>keep[i]);
    if(ring && result.length<3) return coords;
    return result;
}

const points=[], shapes=[], waterNames=new Set();
function add(coords,type) {
    const cleaned = [];
    for(const p of simplify(coords,type)) {
        const fixed = p.map(v=>Number(v.toFixed(4)));
        if (!cleaned.length || !same(cleaned[cleaned.length-1],fixed)) cleaned.push(fixed);
    }
    if (type!==2 && cleaned.length>1 && same(cleaned[0],cleaned.at(-1))) cleaned.pop();
    if (cleaned.length < (type===2?2:3)) return false;
    shapes.push([points.length,cleaned.length,type]);
    for(const p of cleaned) points.push(p);
    return true;
}
for(const [type,layer] of ['land','lakes','rivers_lake_centerlines'].entries()) {
    for (const f of read(layer)) {
        const g=f.geometry;
        if (!g) continue;
        const props=f.properties||{};
        const name=props.name_en||props.name||props.NAME||'';
        const cls=props.featurecla||props.FEATURECLA||'';
        // Exclude manmade reservoirs, canals, and river-extension lines rendered
        // over lakes. Full widths do not represent ancient water levels.
        if (type>0 && /reservoir|canal|csatorna|soroksari duna|artificial|lake.centerline|hindiyah channel|\btharthar\b|\bmilh\b/i.test([cls,name].join(' '))) continue;
        if (type===2) {
            if (!['LineString','MultiLineString'].includes(g.type)) throw Error('Unexpected river geometry: '+g.type);
            for (const l of g.type==='LineString'?[g.coordinates]:g.coordinates) {
                for (const line of clipLine(l)) if(add(line,type) && name) waterNames.add(name);
            }
        } else {
            if (!['Polygon','MultiPolygon'].includes(g.type)) throw Error('Unexpected polygon geometry: '+g.type);
            for (const p of g.type==='Polygon'?[g.coordinates]:g.coordinates) {
                if (p.length && add(clipRing(p[0]),type) && name && type) waterNames.add(name);
            }
        }
    }
}
if (points.length<100 || shapes.length<10) throw Error('Insufficient regional data');
const f = n=>Number(n).toFixed(4);
let out = '// Generated by tools/prepare-atlas-earth.cjs; do not hand edit.\n';
out += '// Made with Natural Earth, public domain physical data v5.1.2; see docs/ATLAS-BASE.md.\n';
out += '// Geo coordinates are longitude/latitude in degrees.\nconstexpr GeoPt points[] = {\n';
for(let i=0;i<points.length;i+=6) out += '    '+points.slice(i,i+6).map(p=>'{'+p.map(f).join(', ')+'}').join(', ')+',\n';
out += '};\nconstexpr Feature shapes[] = {\n';
for(let i=0;i<shapes.length;i+=8) out += '    '+shapes.slice(i,i+8).map(p=>'{'+p.join(', ')+'}').join(', ')+',\n';
out += '};\n';
fs.writeFileSync(output,out);
console.log(shapes.length+' shapes; '+points.length+' points ('+shapes.filter(s=>s[2]===0).length+' land; '+shapes.filter(s=>s[2]===1).length+' lakes; '+shapes.filter(s=>s[2]===2).length+' rivers).');
console.log('Named waterways: '+[...waterNames].sort().join(', '));
