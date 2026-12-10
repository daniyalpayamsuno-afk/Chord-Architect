import { createHash } from 'node:crypto';
import { createRequire } from 'node:module';
import { existsSync, mkdirSync, readFileSync, writeFileSync } from 'node:fs';
import { homedir } from 'node:os';
import { dirname, join } from 'node:path';
import { fileURLToPath } from 'node:url';

const root = fileURLToPath(new URL('../', import.meta.url));
const require=createRequire(import.meta.url);
const bundledSharp=join(homedir(),'.cache/codex-runtimes/codex-primary-runtime/dependencies/node/node_modules/sharp');
const sharp=require(process.env.CHORD_ARTWORK_SHARP??(existsSync(bundledSharp)?bundledSharp:'sharp'));
const manifestFile=join(root,'Specifications/asset-manifest.json');
const manifest=JSON.parse(readFileSync(manifestFile,'utf8'));

async function render(source, dest, width, height, alpha=false) {
    const data=readFileSync(join(root,source),'utf8').replace(
        /(<svg xmlns="http:\/\/www.w3.org\/2000\/svg" width=")[^"]+(" height=")[^"]+/,
        (_,left,middle)=>`${left}${width}${middle}${height}`);
    const output=join(root,dest);
    mkdirSync(dirname(output),{recursive:true});
    const file=await sharp(Buffer.from(data),{density:72}).ensureAlpha().png().toBuffer();
    if(file.toString('hex',0,8)!=='89504e470d0a1a0a'||file.readUInt32BE(16)!==width||file.readUInt32BE(20)!==height) {
        throw Error(`Unexpected raster size for ${dest}`);
    }
    if(alpha && file[25]!==6)throw Error(`Expected PNG with RGBA encoding: ${dest}`);
    writeFileSync(output,file);
    console.log(`${dest} · ${width} × ${height}`);
    return file;
}

const rasterIds=['bg-panel-clean','material-carbon','overlay-ribbon','display-recess','overlay-optical-glass',
    'control-mood-cap','control-mood-socket','control-mood-pointer','control-mood-shadow',
    'control-compact-cap','control-compact-socket','control-compact-pointer','control-compact-shadow',
    'control-tension-track','control-tension-cap','button-generate-idle','button-generate-pressed'];
for(const scale of [3,5]) {
    await render('QA/assembled-preview.svg',`References/Approved/chord-architect-reference-assembled@${scale}x.png`,768*scale,480*scale);
    for (const id of rasterIds) {
        const item=manifest.assets.find(entry=>entry.id===id);
        const filename=item.filename.replace('.svg',`@${scale}x.png`);
        const pixelSize=item.logicalSize.map(value=>value*scale);
        const file=await render(item.filename,filename,...pixelSize,item.alpha);
        manifest.assets.push({...item,id:`${item.id}@${scale}x`,filename,format:'png',actualPixelSize:pixelSize,scaleFactor:scale,sha256:createHash('sha256').update(file).digest('hex'),
            provenance:'Raster output of independently drawn SVG, rendered directly at the stated output size.'});
    }
}
await render('QA/assembled-preview.svg','QA/assembled-preview.png',960,600);
await render('QA/assembled-preview.svg','QA/minimum-size-preview.png',640,400);
await render('QA/reference-comparison.svg','QA/reference-comparison.png',1552,514);
for(const id of ['minimum','maximum']) {
    const stem=`References/Extremes/chord-architect-${id}`;
    await render(stem+'.svg',stem+'@3x.png',2304,1440);
}
writeFileSync(manifestFile,JSON.stringify(manifest,null,2)+'\n');
