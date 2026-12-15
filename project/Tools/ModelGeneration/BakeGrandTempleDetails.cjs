// Rebuild the Stage 01 Grand Temple render meshes from the unmodified collision OBJ.
// Run with Node 22.2+: node project/Tools/ModelGeneration/BakeGrandTempleDetails.cjs
// Pass --check to verify all generated files without writing.
'use strict';
const fs = require('node:fs');
const path = require('node:path');
const zlib = require('node:zlib');
const assert = require('node:assert/strict');
const dir = path.resolve(__dirname, '../../resources/Models/Environment/Ocean/RuinsFieldAlpha');
const source = fs.readFileSync(path.join(dir, 'RuinsFieldGrandTemple.obj'), 'utf8');
const v = [null], vt = [null], vn = [null], faces = [];
const parents = [0];
function root(i) {
    while (i !== parents[i]) i = parents[i] = parents[parents[i]];
    return i;
}
let group, material;
for (const line of source.split(/\r?\n/)) {
    if (line.startsWith('v ')) { parents.push(v.length); v.push(line.slice(2)); }
    if (line.startsWith('vt ')) vt.push(line.slice(3));
    if (line.startsWith('vn ')) vn.push(line.slice(3));
    if (line.startsWith('o ')) group = line.slice(2);
    if (line.startsWith('usemtl ')) material = line.slice(7);
    if (!line.startsWith('f ')) continue;
    const corners = line.slice(2).trim().split(/\s+/).map(t => t.split('/').map(Number));
    assert.equal(corners.length, 3);
    for (const [index] of corners) parents[root(index)] = root(corners[0][0]);
    faces.push({group, material, corners});
}

// Select complete boxes by their authored room, material and height; never by albedo.
const components = new Map();
for (const face of faces) {
    const key = root(face.corners[0][0]);
    if (!components.has(key)) components.set(key, []);
    components.get(key).push(face);
}
const parts = {Body: [], Columns: [], Inlays: []};
const selected = [];
const point = i => v[i].split(/\s+/).map(Number);
const sub = (p, q) => p.map((x, i) => x - q[i]);
const dot = (a, b) => a.reduce((s, x, i) => s + x * b[i], 0);
const unit = p => p.map(x => x / Math.hypot(...p));
const cross = ([x,y,z], [u,w,t]) => [y*t-z*w, z*u-x*t, x*w-y*u];
const fmt = p => p.map(x => x.toFixed(7)).join(' ');

// A narrow 45-degree chamfer on the upper rim and upright corners. The new
// solid stays inside the original box. Contact surfaces retain their height.
function bevel(points, group, material) {
    const y0 = Math.min(...points.map(p => p[1]));
    const y1 = Math.max(...points.map(p => p[1]));
    const mid = [0,1,2].map(i => points.reduce((s,p) => s+p[i], 0)/points.length);
    const corners = points.filter(p => p[1] === y0);
    assert.equal(corners.length, 4);
    assert(corners.every(p => points.some(q => q[0]===p[0] && q[2]===p[2] && q[1]===y1)));
    const angle = p => Math.atan2(p[2]-mid[2], p[0]-mid[0]);
    corners.sort((a,b) => angle(a)-angle(b));
    const width = 0.32;
    const low = [], rim = [], top = [];
    const add = p => v.push(fmt(p)) - 1;
    for (const [i, p] of corners.entries()) {
        const a = unit(sub(corners[(i+3)%4], p));
        const b = unit(sub(corners[(i+1)%4], p));
        assert(Math.abs(dot(a,b)) < 0.0002);
        for (const d of [a,b]) {
            const x = p[0]+width*d[0], z = p[2]+width*d[2];
            low.push(add([x,y0,z]));
            rim.push(add([x,y1-width,z]));
        }
        top.push(add([p[0]+width*(a[0]+b[0]), y1, p[2]+width*(a[2]+b[2])]));
    }
    const edges = new Map();
    function surface(indices) {
        const [a,b,c] = indices.map(point);
        let normal = unit(cross(sub(b,a), sub(c,a)));
        if (dot(normal, sub(a,mid)) < 0) {
            indices.reverse();
            normal = normal.map(x => -x);
        }
        assert(normal.every(Number.isFinite));
        const n = vn.push(fmt(normal))-1;
        for (let j=1; j<indices.length-1; ++j) {
            const tri = [indices[0], indices[j], indices[j+1]];
            const [p,q,r] = tri.map(point);
            assert(dot(cross(sub(q,p), sub(r,p)), normal) > 0.0001);
            for (let k=0; k<3; ++k) {
                const key = [tri[k],tri[(k+1)%3]].sort((x,y)=>x-y).join(':');
                edges.set(key, (edges.get(key)||0)+1);
            }
            // Sandstone is a solid swatch. Keep valid planar UVs for future maps.
            const axis = normal.map(Math.abs).indexOf(Math.max(...normal.map(Math.abs)));
            const refs = tri.map(i => [i, vt.push(fmt(point(i).filter((_,j)=>j!==axis).map(x=>x/96)))-1, n]);
            parts.Body.push({group, material, corners: refs});
        }
    }
    surface(low.slice());
    surface(top.slice());
    for (let i=0; i<8; ++i) {
        const j = (i+1)%8;
        surface([low[i],low[j],rim[j],rim[i]]);
        const a = top[i>>1], b = top[j>>1];
        surface(a === b ? [rim[i],rim[j],a] : [rim[i],rim[j],b,a]);
    }
    assert([...edges.values()].every(n=>n===2), 'open pedestal');
}
for (const block of components.values()) {
    const {group,material} = block[0];
    const ids = [...new Set(block.flatMap(f => f.corners.map(t=>t[0])))];
    const points = ids.map(point);
    const lo = Math.min(...points.map(p=>p[1])), hi = Math.max(...points.map(p=>p[1]));
    const set = (y0,y1) => lo===y0 && hi===y1;
    const entrance = group==='GrandTemple_EntranceRelief';
    const hall = group==='GrandTemple_EntranceAndHall';
    const inner = group==='InnerSanctuaryHall';
    const isBox = ids.length===8 && block.length===12 && block.every(f=>f.material===material);
    const extent = axis => Math.max(...points.map(p=>p[axis]))-Math.min(...points.map(p=>p[axis]));
    const column = material==='Ruins_PanelCorridor_Masonry' &&
        ((entrance && set(16,60)) || (hall && set(10,103)) || (inner && set(12,186)));
    const inlay = material==='Ruins_Turquoise_Inlay' &&
        ((entrance && set(24,53)) || (hall && set(22,58)) || (inner && set(21,65)));
    const plinth = material==='Ruins_Sandstone_2' &&
        ((entrance && (set(4,11)||set(11,16))) ||
         (hall && set(4,10) && Math.max(extent(0),extent(2)) < 34) ||
         (inner && set(4,12)));
    if (!isBox || !(column || inlay || plinth)) { parts.Body.push(...block); continue; }
    if (column) parts.Columns.push(...block);
    if (inlay) parts.Inlays.push(...block);
    if (plinth) bevel(points, group, material);
    selected.push(column ? 'column' : inlay ? 'inlay' : 'plinth');
}
for (const [kind,n] of Object.entries({column:20,inlay:18,plinth:22}))
    assert.equal(selected.filter(k=>k===kind).length,n,kind+' selection changed; recheck source');
assert.equal(parts.Body.length + parts.Columns.length + parts.Inlays.length, faces.length+22*24);


// Keep the original UVs and normals, and batch opaque triangles by material.
function mesh(name, triangles) {
    const streams = [new Map(),new Map(),new Map()];
    const batches = new Map();
    for (const {material,corners} of triangles) {
        const refs = corners.map(t => t.map((idx, i) => {
            const value = [v,vt,vn][i][idx];
            assert(value && !/NaN|Infinity/.test(value));
            if (!streams[i].has(value)) streams[i].set(value, streams[i].size+1);
            return streams[i].get(value);
        }).join('/'));
        if (!batches.has(material)) batches.set(material, []);
        batches.get(material).push('f '+refs.join(' '));
    }
    const lines = ['# Generated by BakeGrandTempleDetails.cjs', 'mtllib RuinsFieldAlpha.mtl', 'o GrandTemple_'+name];
    for (const [i,stream] of streams.entries()) {
        for (const entry of stream.keys()) lines.push(['v ','vt ','vn '][i]+entry);
    }
    for (const [key,items] of batches) lines.push('usemtl '+key, ...items);
    return Buffer.from(lines.join('\n')+'\n');
}

// Numeric tangent-space data, not an sRGB image. Match Ruins_Masonry's
// staggered 8 x 16 layout. Recess only the mortar; leave the brick faces flat.
function mortarNormals() {
    const size = 512;
    const bytes = Buffer.alloc((size*3+1)*size);
    let i = 0;
    const wrapped = (x,w) => x-w*Math.round(x/w);
    const slope = d => Math.abs(d)<2.75 ? -0.7*Math.sin(Math.PI*d/2.75) : 0;
    for (let y=0.5; y<size; ++y) {
        ++i; // PNG row filter 0
        const offset = Math.floor(y/32)%2 ? 0 : 32;
        const dy = wrapped(y,32);
        for (let x=0.5; x<size; ++x) {
            const nx = slope(wrapped(x-offset,64))*Math.min(1,Math.abs(dy)/2.75);
            const ny = slope(dy);
            const k = 127.5/Math.hypot(nx,ny,1);
            bytes[i++] = Math.round(127.5+nx*k);
            bytes[i++] = Math.round(127.5+ny*k);
            bytes[i++] = Math.round(127.5+k);
        }
    }
    function chunk(tag,data) {
        const out = Buffer.alloc(data.length+12);
        out.writeUInt32BE(data.length,0);
        out.write(tag,4);
        data.copy(out,8);
        out.writeUInt32BE(zlib.crc32(out.subarray(4,-4)),out.length-4);
        return out;
    }
    const header = Buffer.alloc(13);
    header.writeUInt32BE(size,0);
    header.writeUInt32BE(size,4);
    header[8]=8; header[9]=2;
    return Buffer.concat([Buffer.from('89504e470d0a1a0a','hex'),chunk('IHDR',header),
        chunk('IDAT',zlib.deflateSync(bytes)),chunk('IEND',Buffer.alloc(0))]);
}
const check = process.argv.includes('--check');
function emit(name,data) {
    const file = path.join(dir,'GrandTemple_'+name);
    if (check) {
        const saved = name.endsWith('.obj') ?
            Buffer.from(fs.readFileSync(file,'utf8').replace(/\r\n/g,'\n')) : fs.readFileSync(file);
        assert(saved.equals(data), name+' is stale');
    } else {
        fs.writeFileSync(file,data);
    }
}
for (const [name,tris] of Object.entries(parts)) emit(name+'.obj',mesh(name,tris));
emit('Columns_Normal.png',mortarNormals());
console.log((check ? 'Verified' : 'Baked')+': 20 columns, 18 inlays, 22 beveled pedestal tiers, 7388 triangles.');
