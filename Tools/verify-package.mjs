import assert from 'node:assert/strict';
import { createHash } from 'node:crypto';
import { readFileSync, readdirSync, writeFileSync } from 'node:fs';
import { extname, join } from 'node:path';
import { fileURLToPath } from 'node:url';

const root=fileURLToPath(new URL('../',import.meta.url));
const read=path=>readFileSync(join(root,path));
const json=path=>JSON.parse(read(path));
const sha256=data=>createHash('sha256').update(data).digest('hex');
function png(data,expected,alpha) {
    assert.equal(data.toString('hex',0,8),'89504e470d0a1a0a');
    assert.deepEqual([data.readUInt32BE(16),data.readUInt32BE(20)],expected);
    if(alpha)assert.equal(data[25],6);
}
const specs=readdirSync(join(root,'Specifications')).filter(path=>extname(path)==='.json');
for(const name of specs)json('Specifications/'+name);
const manifest=json('Specifications/asset-manifest.json');
const paths=new Set();
for(const asset of manifest.assets) {
    assert(!paths.has(asset.filename),`Duplicate asset: ${asset.filename}`);
    paths.add(asset.filename);
    const data=read(asset.filename);
    assert.equal(sha256(data),asset.sha256,asset.filename);
    if(asset.format==='png') {
        assert.deepEqual(asset.logicalSize.map(size=>size*asset.scaleFactor),asset.actualPixelSize);
        png(data,asset.actualPixelSize,asset.alpha);
    } else {
        assert(data.toString().startsWith('<svg '));
    }
}
const layout=json('Specifications/layout.json');
for(const component of layout.components) {
    if(component.assetFilename)assert(paths.has(component.assetFilename),component.id);
    for(const state of Object.values(component.stateAssets))assert(paths.has(state),component.id);
    const [x,y,width,height]=component.rectangle;
    assert(x>=0&&y>=0&&width>0&&height>0&&x+width<=768&&y+height<=480,component.id);
}
const ids=json('Specifications/parameter-map.json').parameters.map(p=>p.id);
assert.deepEqual(ids,['mood','tension','direction','key_root','scale_mode','progression_len','complexity','voicing']);
for(const id of ids)assert(layout.components.some(c=>c.id===id),id);
const fixture=json('Specifications/example-session.json');
assert.equal(fixture.totalBeats,16);
assert.deepEqual(fixture.slots.map(({symbol})=>symbol),['Am9','Fmaj7','Em7','Am7']);
assert.deepEqual(fixture.slots.map(({locked})=>locked),[true,false,false,false]);
assert.deepEqual(fixture.editing.selectedSlotIds,['slot-02']);
assert.deepEqual(fixture.slots.map(slot=>slot.notes.map(n=>n.number)),[
    [45,52,55,59,60],[41,52,57,60],[40,52,55,59,62],[45,52,55,60]
]);
assert.equal(fixture.transport.state,'stopped');
assert.equal(fixture.slots.reduce((sum,slot)=>sum+slot.durationBeats,0),fixture.totalBeats);
const sizes={
    'References/Approved/chord-architect-reference-assembled@3x.png':[2304,1440],
    'References/Approved/chord-architect-reference-assembled@5x.png':[3840,2400],
    'References/Extremes/chord-architect-minimum@3x.png':[2304,1440],
    'References/Extremes/chord-architect-maximum@3x.png':[2304,1440],
    'QA/assembled-preview.png':[960,600],'QA/minimum-size-preview.png':[640,400],
    'QA/reference-comparison.png':[1552,514]
};
for(const [path,size] of Object.entries(sizes))png(read(path),size,false);
const result={status:'passed',assetFiles:paths.size,svgAssets:manifest.assets.filter(a=>a.format==='svg').length,
    pngAssets:manifest.assets.filter(a=>a.format==='png').length,checkedRasterReferences:Object.keys(sizes).length,
    parsedJsonFiles:specs.length,layoutComponents:layout.components.length,stableParameterIds:ids,
    sourceReference:{dimensions:[1585,992],sha256:sha256(read('References/Review/chord-architect-ribbon-harmony-refined.png'))},
    visualStateReferences:readdirSync(join(root,'References/Interaction-States')).filter(path=>path.endsWith('.svg')).length,
    tested:['manifest SHA-256','asset dimensions','asset references and layout bounds','PNG RGBA encoding where required','shared MIDI example fixture','assembled raster dimensions']};
writeFileSync(join(root,'QA/file-verification.json'),JSON.stringify(result,null,2)+'\n');
console.log(JSON.stringify(result,null,2));
