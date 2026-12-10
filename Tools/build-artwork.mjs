import { createHash } from 'node:crypto';
import { mkdirSync, readFileSync, writeFileSync } from 'node:fs';
import { dirname, join } from 'node:path';
import { fileURLToPath } from 'node:url';

const root = fileURLToPath(new URL('../', import.meta.url));
const prefix = 'chord-architect-';
const assets = new Map();
const components = [];
const lime = '#c9ff00';
const ivory = '#fff5dd';
const svg = (width, height, contents) =>
    `<svg xmlns="http://www.w3.org/2000/svg" width="${width}" height="${height}" viewBox="0 0 ${width} ${height}">${contents}</svg>`;
function save(path, contents) {
    const target = join(root, path);
    mkdirSync(dirname(target), { recursive: true });
    writeFileSync(target, contents);
    return target;
}
const json = (file, data) => save(file, JSON.stringify(data, null, 2) + '\n');
const stop = (position, color, opacity = 1) =>
    `<stop offset="${position}%" stop-color="${color}" stop-opacity="${opacity}"/>`;
function linear(id, colors, direction = 'vertical') {
    const end = direction === 'horizontal' ? 'x2="100%" y2="0%"' : 'x2="0%" y2="100%"';
    return `<linearGradient id="${id}" x1="0%" y1="0%" ${end}>${colors.map(c => stop(...c)).join('')}</linearGradient>`;
}
const radial = (id, x, y, colors) =>
    `<radialGradient id="${id}" cx="${x}%" cy="${y}%" r="70%">${colors.map(c => stop(...c)).join('')}</radialGradient>`;
const rect = (x, y, w, h, r, fill, stroke = 'none', sw = 1) =>
    `<rect x="${x}" y="${y}" width="${w}" height="${h}" rx="${r}" fill="${fill}" stroke="${stroke}" stroke-width="${sw}"/>`;
const path = (d, fill, stroke = 'none', sw = 1) =>
    `<path d="${d}" fill="${fill}" stroke="${stroke}" stroke-width="${sw}" stroke-linejoin="round" stroke-linecap="round"/>`;
const circle = (x, y, r, fill, stroke = 'none', sw = 1) =>
    `<circle cx="${x}" cy="${y}" r="${r}" fill="${fill}" stroke="${stroke}" stroke-width="${sw}"/>`;
const esc = value => String(value).replace(/[&<>"]/g, c => ({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;'}[c]));
const type = (x, y, content, size, opts = {}) =>
    `<text x="${x}" y="${y}" fill="${opts.color ?? ivory}" font-family="Arial, Helvetica, sans-serif" font-size="${size}" font-weight="${opts.weight ?? 700}" font-style="${opts.upright ? 'normal' : 'italic'}" text-anchor="${opts.anchor ?? 'start'}" letter-spacing="${opts.tracking ?? 0}"${opts.width ? ` textLength="${opts.width}" lengthAdjust="spacingAndGlyphs"` : ''}>${esc(content)}</text>`;
const label = (x, y, content, centered = false) =>
    type(x, y, content, 12, { upright: true, tracking: 1.05, anchor: centered ? 'middle' : 'start' });
function asset(id, folder, w, h, content, material, pivot = null) {
    const filename = `Assets/${folder}/${prefix}${id}.svg`;
    const data = svg(w, h, content);
    save(filename, data);
    assets.set(id, { filename, content, data, w, h, material, pivot });
}
function use(id, x = 0, y = 0, width, height) {
    const item = assets.get(id);
    return `<image x="${x}" y="${y}" width="${width ?? item.w}" height="${height ?? item.h}" preserveAspectRatio="none" href="data:image/svg+xml;base64,${Buffer.from(item.data).toString('base64')}"/>`;
}

const shell = 'M13 .8H754Q767 .8 767 14V465Q767 479 754 479H14Q.8 479 .8 465V15Q.8 .8 13 .8Z';
const upper = 'M2 91C37 52 83 63 164 68C239 73 428 79 477 52C510 33 519 12 576 5C625 0 699 1 761 1C663 6 627 13 575 20C535 27 532 49 486 62C415 83 249 71 163 73C85 75 40 77 25 144C17 178 9 204 2 214Z';
const frame = 'M244 72H734Q765 72 765 100V253Q765 283 733 283H194Q170 282 170 258V137Q170 87 244 72Z';
const lower = 'M244 281H754Q765 281 765 304V358Q765 391 736 394H221C188 395 180 400 153 400H26C9 401 4 414 2 423V306Q3 275 21 270C66 260 107 279 150 280Q176 279 187 268Q205 278 244 281Z';
const dock = 'M26 404H737Q762 404 762 425V457Q762 476 744 476H23Q7 476 7 459V432Q7 416 26 404Z';

asset('material-carbon', 'Materials', 768, 480,
    '<defs>' + linear('carbon', [[0,'#262724'],[22,'#171816'],[60,'#2d2e2a'],[100,'#101110']]) +
    '<filter id="grain"><feTurbulence type="fractalNoise" baseFrequency=".67" numOctaves="3" seed="41"/><feColorMatrix type="saturate" values="0"/></filter></defs>' +
    rect(0,0,768,480,0,'url(#carbon)') +
    '<rect width="768" height="480" opacity=".12" filter="url(#grain)" style="mix-blend-mode:soft-light"/>',
    'Satin black carbon composite, fine randomized grain');
asset('overlay-ribbon', 'Overlays', 768, 480,
    '<defs>' + linear('ribbon', [[0,'#101600'],[22,'#607700'],[43,'#c7fa00'],[49,'#efff8d'],[56,'#515f00'],[70,'#9cc300'],[86,'#273800'],[100,'#0b1100']]) +
    linear('edge', [[0,'#4d6100'],[29,'#e7ff73'],[46,'#304100'],[69,'#e4ff51'],[100,'#5d7b00']], 'horizontal') +
    '<filter id="halo"><feGaussianBlur stdDeviation="3.1"/></filter></defs>' +
    `<path d="${upper}" fill="#b9f400" opacity=".16" filter="url(#halo)"/>` +
    path(upper,'url(#ribbon)','url(#edge)',.65) +
    path('M7 176C19 132 28 93 71 78C124 60 181 75 284 76C396 78 449 72 484 58C522 43 532 17 592 11C643 6 708 2 758 2','none','url(#edge)',1.55) +
    path('M1 437C1 412 11 397 37 393L145 392Q163 392 178 390C158 400 141 405 112 405H36Q15 405 3 437Z','url(#ribbon)','url(#edge)',.6) +
    path('M723 279Q752 271 765 245V267Q762 281 744 284L713 284Z','url(#ribbon)','url(#edge)',.55),
    'Fixed tapered acid-lime laminate and glancing edge reflection');
asset('display-recess', 'Displays', 598, 217,
    '<defs>' + radial('glass',43,15,[[0,'#191d10'],[70,'#0c0e0b'],[100,'#080908']]) +
    linear('rim',[[0,'#5c5e51'],[25,'#101110'],[84,'#20231c'],[100,'#777a5a']]) + '</defs>' +
    path('M75 1H565Q597 1 597 30V189Q597 216 566 216H26Q1 216 1 191V68Q1 14 75 1Z','url(#glass)','url(#rim)',1.4) +
    path('M27 29Q54 11 94 9H558Q584 9 588 29','none','#a0aa78',.45),
    'Recessed low-reflection smoked optical glass and machined edge');
asset('overlay-optical-glass', 'Overlays', 598, 217,
    '<defs>' + linear('fade',[[0,'#f3ffd5',.09],[65,'#d7f0a3',.01],[100,'#d7f0a3',0]]) + '</defs>' +
    path('M76 4H565Q592 4 593 25V80C478 61 360 45 183 48Q40 51 9 74Q9 16 76 4Z','url(#fade)'),
    'Optional fixed low-opacity reflection for the tension display');
const cleanDefs = '<defs><clipPath id="shell">' + path(shell,'white') + '</clipPath>' +
    linear('black',[[0,'#333430'],[14,'#211f1e'],[53,'#242521'],[86,'#151613'],[100,'#080908']]) +
    linear('lip',[[0,'#b3b0a1'],[13,'#494c43'],[43,'#33362d'],[76,'#42443a'],[100,'#777c67']]) +
    radial('dock',31,0,[[0,'#2a2a24'],[70,'#151613'],[100,'#080908']]) + '</defs>';
asset('bg-panel-clean', 'Backgrounds', 768, 480, cleanDefs +
    '<g clip-path="url(#shell)">' + use('material-carbon') +
    path(lower,'url(#black)','url(#lip)',.8) +
    path(frame,'#070807','#404236',1.8) +
    use('display-recess',169,71) + use('overlay-optical-glass',169,71) +
    path(dock,'url(#dock)','#4e5143',.9) + use('overlay-ribbon') + '</g>' +
    path(shell,'none','url(#lip)',.75) + path('M9 462Q9 471 22 472H749Q758 472 759 462','none','#343a23',.5),
    'Composite static artwork. Contains no dynamic labels, controls, graph, or cards.');

const texture = '<filter id="shadow" x="-35%" y="-35%" width="170%" height="185%"><feGaussianBlur stdDeviation="2.3"/></filter>';
function knobSurface(id, folder, size) {
    const c = size / 2;
    const radius = c - 3;
    const rng = i => ((Math.sin(i * 91.357 + 27) * 48771.113) % 1 + 1) % 1;
    const sectors = Array.from({length: 360}, (_, i) => {
        const a = i * Math.PI / 180;
        const b = (i + 1.5) * Math.PI / 180;
        const shine = Math.cos(2 * (a - .62)) * .33 + Math.cos(a * 3 + .8) * .27;
        const tone = Math.max(12, Math.min(232, 96 + 160 * shine + 11 * rng(i)));
        const color = `rgb(${Math.round(tone+8)},${Math.round(tone+7)},${Math.round(tone)})`;
        return path(`M${c} ${c}L${(c+radius*Math.cos(a)).toFixed(3)} ${(c+radius*Math.sin(a)).toFixed(3)}A${radius} ${radius} 0 0 1 ${(c+radius*Math.cos(b)).toFixed(3)} ${(c+radius*Math.sin(b)).toFixed(3)}Z`,color);
    }).join('');
    const rings = Array.from({length: Math.round(radius*3)},(_,i) =>
        `<circle cx="${c}" cy="${c}" r="${(i+1)*.329}" fill="none" stroke="${i%3?'#000':'#fff'}" stroke-opacity="${.13+.25*rng(i)}" stroke-width="${.025+.075*rng(i)}"/>`).join('');
    asset(id, folder, size, size,
        '<defs>' + radial('shade',45,47,[[0,'#fff5cd',.28],[7,'#fff5cd',0],[65,'#040502',.04],[100,'#040502',.62]]) +
        linear('lip',[[0,'#fff4d6'],[25,'#a2a08a'],[45,'#2b2c24'],[75,'#454740'],[100,'#e5e2c5']]) + '</defs>' +
        circle(c,c,radius+1.6,'#11120f','url(#lip)',1.3) + sectors + rings +
        circle(c,c,radius,'url(#shade)','url(#lip)',.85),
        'Stationary anisotropic spun metal face with concentric machining', [c,c]);
}
for (const [id,size,folder] of [['mood',104,'Controls/Mood'],['compact',49,'Controls/Shared']]) {
    const c = size/2;
    knobSurface(`control-${id}-cap`,folder,size);
    asset(`control-${id}-socket`,folder,size+24,size+24,
        '<defs>' + linear('lip',[[0,'#a3a091'],[32,'#252721'],[61,'#080908'],[100,'#4e4e41']]) +
        radial('wall',37,28,[[0,'#313129'],[68,'#131413'],[100,'#060706']]) + '</defs>' +
        circle(c+12,c+12,c+11,'url(#wall)','url(#lip)',1) +
        circle(c+12,c+12,c+5,'#080908','#32352a',.6),
        'Recessed black machined socket with fixed lower bevel',[c+12,c+12]);
    asset(`control-${id}-shadow`,'Shadows',size+16,size+16,
        `<defs>${texture}</defs><ellipse cx="${c+8}" cy="${c+10}" rx="${c}" ry="${c-1}" fill="#000" opacity=".7" filter="url(#shadow)"/>`,
        'Fixed oval contact shadow; draw before the cap',[c+8,c+8]);
    asset(`control-${id}-pointer`,folder,size,size,
        '<defs>' + linear('p',[[0,'#f5ffbc'],[41,'#d4ff00'],[100,'#81a400']]) + '</defs>' +
        rect(c-1.6,4,3.2,id==='mood'?25:11,1.6,'url(#p)','#efff82',.44),
        'Acid-lime illuminated index. Rotate this layer alone.',[c,c]);
}

function surface(id, folder, w,h,kind='black',r=8) {
    const palettes = {
        black:[[0,'#474840'],[8,'#2a2b26'],[44,'#191a16'],[85,'#0b0c0a'],[100,'#23251b']],
        green:[[0,'#eaff89'],[11,'#bdff00'],[45,'#a3e600'],[82,'#a9ef00'],[100,'#71a400']],
        pressed:[[0,'#728c19'],[16,'#759800'],[67,'#94bf00'],[100,'#acd825']],
        card:[[0,'#282a22'],[14,'#20221c'],[70,'#141610'],[100,'#11130e']]
    };
    const rim = kind === 'green' ? '#e7ff70' : kind === 'pressed' ? '#afce4b' : '#858676';
    asset(id,folder,w,h,
        '<defs>' + linear('face',palettes[kind]) + linear('bevel',[[0,rim],[32,'#111310'],[70,'#454638'],[100,rim]]) + '</defs>' +
        rect(.6,1,w-1.2,h-1.4,r,'#090a08','url(#bevel)',1) +
        rect(2.2,2.4,w-4.4,h-4.9,Math.max(1,r-2),'url(#face)',kind==='green'?'#efffaf':'#55564a',.53) +
        path(`M${r} 3.4H${w-r}`,'none',kind==='green'?'#fbffd5':'#76776a',.6),
        kind==='green'||kind==='pressed'?'Machined backlit lime keycap':'Layered satin black bezel and recessed face');
}
surface('selector-housing','Controls/Shared',134,30,'black',14);
surface('button-secondary','Buttons',116,37);
surface('button-generate-idle','Buttons',125,42,'green',9);
surface('button-generate-pressed','Buttons',125,42,'pressed',9);
surface('card-frame','Chord-Cards',142,103,'card',10);
surface('inspector-frame','Inspectors',350,142,'black',11);
asset('card-selection-overlay','Chord-Cards',142,103,
    rect(1.3,1.3,139.4,100.4,9,'none',lime,1.8) + rect(3.2,3.2,135.6,96.6,7,'none','#a9ce30',.45),
    'Two crisp outlines, independent of lock and playback');
asset('control-tension-track','Controls/Tension',150,21,
    '<defs>'+linear('b',[[0,'#77796c'],[33,'#161714'],[68,'#10110d'],[100,'#777c62']])+'</defs>'+
    rect(.5,1,149,19,10,'#161712','url(#b)',1.1)+rect(5,5,140,11,6,'#070907','#22251e',.7),
    'Recessed black horizontal fader groove');
asset('control-tension-cap','Controls/Tension',23,23,
    '<defs>'+linear('f',[[0,'#f1ecce'],[38,'#9d9a83'],[57,'#4d4e41'],[92,'#a2a287'],[100,'#34362c']])+'</defs>'+
    circle(11.5,12,10.4,'#080907')+circle(11.5,10.8,8.8,'url(#f)','#e1dfc2',.8)+path('M10 5V17','none','#dddac2',.55),
    'Fixed-light cast metal fader handle',[11.5,11.5]);

const glyphs = {
    lock: '<path d="M6 10V7a6 6 0 0 1 12 0v3" fill="none" stroke="#fff5dd" stroke-width="2.5"/><rect x="3" y="9" width="18" height="14" rx="3" fill="#fff5dd"/><path d="M12 14v4" stroke="#161812" stroke-width="2.3" stroke-linecap="round"/>',
    unlock: '<path d="M6 11V8a6 6 0 0 1 11-3" fill="none" stroke="#fff5dd" stroke-width="2.2" stroke-linecap="round"/><rect x="4" y="11" width="17" height="12" rx="2.4" fill="none" stroke="#fff5dd" stroke-width="2.2"/>',
    play: path('M5 2L22 12 5 22Z',ivory), stop: rect(4,4,16,16,2,ivory),
    undo: path('M11 4L4 10l7 6M5 10h10q6 0 6 8','none',ivory,2.3),
    redo: path('M13 4l7 6-7 6m6-6H9q-6 0-6 8','none',ivory,2.3),
    'preset-previous':path('M16 3L6 12 16 21Z',lime),
    'preset-next':path('M8 3l10 9-10 9Z',lime),
    'preset-dropdown':path('M3 8h18l-9 10Z',lime),
    'preset-save':path('M3 3h16l2 2v16H3Zm4 0v7h10V3M7 21v-7h10v7','none',ivory,1.8),
    'midi-drag':Array.from({length:9},(_,i)=>circle(5+i%3*7,5+Math.floor(i/3)*7,1.65,ivory)).join(''),
    'midi-export':path('M12 15V2m-5 5 5-5 5 5M3 12v9h18v-9','none',lime,2.2),
    'duration-handle':path('M9 5v14m6-14v14','none',ivory,1.65),
    'playhead':path('M4 3h16l-8 8v11m0-11L4 3',lime,ivory,1),
    'drag-valid':path('M4 12l5 6L20 6','none',lime,2.4),
    'drag-unavailable':path('M5 5l14 14m0-14L5 19','none',ivory,2.2)
};
for (const [id,graphic] of Object.entries(glyphs)) asset('icon-'+id,'Icons',24,24,graphic,'Original semantic vector glyph');
const directions = {
    resolve:'M3 21C22 23 34 3 53 6C70 9 75 22 96 20',
    ascend:'M3 22C43 23 60 12 96 3', descend:'M3 3C43 3 60 15 96 22',
    wander:'M3 18C17 0 32 26 48 13S73 1 96 15',
    cycle:'M15 17C12 3 84 1 85 12C86 23 30 25 15 17L22 14M15 17l8 3',
    unresolved:'M3 21C31 23 49 9 65 7L89 5'
};
for (const [id,d] of Object.entries(directions)) {
    const end = id==='resolve' ? path('M88 15l8 5-8 4','none',lime,1.9) :
        id==='unresolved' ? circle(95,4,3,'none',lime,1.7) : '';
    asset('icon-direction-'+id,'Icons',100,26,path(d,'none',lime,2.1)+end,'Contour symbol for harmonic movement strategy');
}
asset('logo-brand','Branding',180,15,
    path('M0 13 10 1h6L6 13Zm9 0L19 1h6L15 13Zm9 0L28 1h6L24 13Z',lime) +
    type(39,12,'D.A PRODUCTION',12.3,{tracking:1.75,weight:900}),
    'Original three-slash symbol and editable brand lettering');
asset('logo-product','Branding',382,38,
    '<g transform="translate(21 0) skewX(-13)">'+
    type(0,31,'CHORD',33,{upright:true,weight:900,width:138}) +
    type(143,31,'ARCHITECT',33,{upright:true,weight:900,width:218,color:lime})+'</g>',
    'Two-tone italic product lettering. Uses local system typography, with fallback.');

const chordSlots = [
    {symbol:'Am9',fn:'i9',notes:'A2 E3 G3 B3 C4',root:9,quality:'minor',extensions:['7','9'],midi:[45,52,55,59,60],locked:true,estimate:.23},
    {symbol:'Fmaj7',fn:'VImaj7',notes:'F2 E3 A3 C4',root:5,quality:'major',extensions:['maj7'],midi:[41,52,57,60],estimate:.43},
    {symbol:'Em7',fn:'v7',notes:'E2 E3 G3 B3 D4',root:4,quality:'minor',extensions:['7'],midi:[40,52,55,59,62],estimate:.66},
    {symbol:'Am7',fn:'i7',notes:'A2 E3 G3 C4',root:9,quality:'minor',extensions:['7'],midi:[45,52,55,60],estimate:.47}
];
const sample = { mood:'Melancholic', tension:48, direction:'Resolve', key:'A', scale:'Natural Minor',
    length:4, complexity:65, voicing:'Smooth', preset:'MIDNIGHT RESOLVE', selected:1, playing:null };
const arcPoint = (cx,cy,r,a) => [cx+r*Math.sin(a*Math.PI/180),cy-r*Math.cos(a*Math.PI/180)];
function rotary(id,cx,cy,ratio,{size='compact',indexed=false,detents=12,record=false}={}) {
    const cap = size==='mood' ? 104 : 49;
    const socket = cap+24;
    const r=cap/2+4;
    const angle=-132+264*ratio;
    const a=arcPoint(cx,cy,r,-132), b=arcPoint(cx,cy,r,angle);
    let markup=use(`control-${size}-socket`,cx-socket/2,cy-socket/2)+
        use(`control-${size}-shadow`,cx-(cap+16)/2,cy-(cap+16)/2);
    for(let i=0;i<detents;i++) {
        const theta=-132+264*i/(detents-1);
        const p=arcPoint(cx,cy,r+3,theta), q=arcPoint(cx,cy,r+7,theta);
        markup+=path(`M${p.join(' ')}L${q.join(' ')}`,'none',ivory,i%5===0?1.35:.65);
    }
    if(!indexed && ratio>0) markup+=path(`M${a.join(' ')}A${r} ${r} 0 ${angle+132>180?1:0} 1 ${b.join(' ')}`,'none','#5a7300',5)+
        path(`M${a.join(' ')}A${r} ${r} 0 ${angle+132>180?1:0} 1 ${b.join(' ')}`,'none',lime,2.65);
    markup+=use(`control-${size}-cap`,cx-cap/2,cy-cap/2)+
        `<g transform="rotate(${angle} ${cx} ${cy})">${use(`control-${size}-pointer`,cx-cap/2,cy-cap/2)}</g>`;
    if(record) register(id,'rotary',[cx-socket/2,cy-socket/2,socket,socket],`control-${size}-cap`,{pivot:[cx,cy], angleRange:[-132,132], detents:indexed?detents:null});
    return markup;
}
function selector(x,y,w,h,value,{chevron=true,sz=13}={}) {
    return use('selector-housing',x,y,w,h)+
        type(x+(chevron? w/2-3 : w/2),y+h/2+sz*.34,value,sz,{anchor:'middle'})+
        (chevron?use('icon-preset-dropdown',x+w-19,y+(h-11)/2,11,11):'');
}
function button(x,y,w,h,text,{icon,primary=false,pressed=false,textSize=11}={}) {
    const id=primary ? 'button-generate-'+(pressed?'pressed':'idle') : 'button-secondary';
    const lines=text.split('|');
    let result=use(id,x,y,w,h);
    if(icon)result+=use('icon-'+icon,x+8,y+(h-14)/2,14,14);
    const firstBaseline=y+h/2+textSize*.34-(lines.length-1)*textSize*.51;
    result+=lines.map((s,i)=>type(x+w/2+(icon?7:0),firstBaseline+i*textSize*1.04,s,textSize,{anchor:'middle',color:primary?'#101500':ivory})).join('');
    return result;
}
function register(id,role,bounds,assetId,extra={}) {
    const resolvedAsset=assets.get(assetId)?.filename ?? null;
    components.push({ id, role, parameterOrActionId:extra.parameterOrActionId??id, rectangle:bounds,
        zIndex:extra.zIndex??30, pivot:null, angleRange:null, detents:null, sliderEndpoints:null, hitArea:bounds,
        labelRectangle:extra.labelRectangle??null, valueRectangle:extra.valueRectangle??null,
        fontRole:extra.fontRole??'label', colorRole:extra.colorRole??'text', assetFilename:resolvedAsset,
        scalingMode:'proportional', stateAssets:{}, interactive:extra.interactive??true, animated:false,
        accessibilityLabel:extra.accessibilityLabel??id.replaceAll('_',' ').replaceAll('-',' '),
        tooltip:extra.tooltip??id.replaceAll('_',' ').replaceAll('-',' '), valueFormatting:extra.valueFormatting??null, ...extra });
}

function composition(values,record=false) {
    const s={...sample,...values};
    let body=use('bg-panel-clean')+use('logo-brand',22,8,180,15)+use('logo-product',29,22,380,34);
    body+=selector(521,28,235,32,s.preset,{chevron:false,sz:12})+
        use('icon-preset-previous',532,37,12,12)+use('icon-preset-next',731,37,12,12)+
        use('icon-preset-dropdown',705,38,10,10)+path('M551 34v21m173-21v21','none','#515443',.55);
    body+=label(99,91,'MOOD',true)+selector(32,97,135,27,s.mood,{sz:12})+
        rotary('mood',95,200,(s.mood==='Joyful'?0:s.mood==='Suspenseful'?1:3/11),{size:'mood',indexed:true,record});
    body+=label(25,286,'TENSION')+type(155,287,s.tension+'%',14,{color:lime,anchor:'end'})+
        use('control-tension-track',20,296)+
        rect(27,303,Math.max(0,135*s.tension/100),6,3,'#779a00')+rect(27,304,Math.max(0,135*s.tension/100),3.7,2,lime)+
        use('control-tension-cap',15.5+135*s.tension/100,295,23,23);
    body+=label(25,343,'DIRECTION')+type(158,343,s.direction,12.5,{anchor:'end',color:lime})+
        use('selector-housing',23,351,148,34)+use('icon-direction-'+s.direction.toLowerCase(),33,356,126,22);
    body+=label(238,303,'KEY',true)+rotary('key_root',238,341,({C:0,D:2,A:9})[s.key]/11,{indexed:true,record})+
        type(238,385,s.key,13,{color:lime,anchor:'middle'});
    body+=label(357,303,'SCALE',true)+selector(295,326,125,30,s.scale,{sz:12.5});
    body+=label(482,303,'LENGTH',true)+rotary('progression_len',482,341,[2,4,8,16].indexOf(s.length)/3,{indexed:true,detents:4,record})+
        type(482,385,s.length+' chords',12.5,{color:lime,anchor:'middle'});
    body+=label(586,303,'COMPLEXITY',true)+rotary('complexity',586,341,s.complexity/100,{record})+
        type(586,385,s.complexity+'%',13,{color:lime,anchor:'middle'});
    body+=label(706,303,'VOICING',true)+selector(646,326,110,30,s.voicing,{sz:12.5})+
        path('M286 299v79m140-79v79m101-79v79m107-79v79','none','#5f6051',.58);
    const visible=Math.min(4,s.length);
    const cardW=(574-(visible-1)*4)/visible;
    const centers=Array.from({length:visible},(_,i)=>181+i*(cardW+4)+cardW/2);
    const height=101;
    body+=type(207,106,'Estimated tension',11.4,{weight:400})+
        type(746,97,`4/4   |   ${s.length} bars`,12.5,{anchor:'end'});
    const y=i=>169-85*chordSlots[i%4].estimate;
    let contour=`M181 ${y(0)}H${centers[0]}`;
    for(let i=1;i<visible;i++) {
        const middle=(centers[i-1]+centers[i])/2;
        contour+=`C${middle} ${y(i-1)} ${middle} ${y(i)} ${centers[i]} ${y(i)}`;
    }
    contour+=`H755`;
    body+='<defs>'+linear('estimate-area',[[0,'#b7ee00',.26],[100,'#8baa00',.03]])+
        '<filter id="trace-halo"><feGaussianBlur stdDeviation="3"/></filter></defs>';
    body+=path(contour+'V160H181Z','url(#estimate-area)');
    body+=`<path d="${contour}" fill="none" stroke="#baff00" stroke-width="5" opacity=".63" filter="url(#trace-halo)"/>`+
        path(contour,'none','#dbff56',1.6);
    for (let i=0;i<visible;i++) {
        const x=181+i*(cardW+4), card=chordSlots[i], yCard=165;
        if(i>0)body+=path(`M${x-2} 108V163`,'none','#858c55',.55);
        body+=circle(centers[i],y(i),3,'#1a2300',lime,.85)+circle(centers[i],y(i),1.6,'#eaff82');
        body+=use('card-frame',x,yCard,cardW,height);
        if(s.selected===i)body+=use('card-selection-overlay',x,yCard,cardW,height);
        body+=rect(x+5,yCard+4,21,19,4,'#0b0d09',s.selected===i?'#a1ca14':'#858675',.7)+
            type(x+15.5,yCard+19,i+1,14,{upright:true,anchor:'middle'})+
            type(x+34,yCard+31,card.symbol,26)+type(x+34,yCard+50,card.fn,13)+
            path(`M${x+11} ${yCard+55}H${x+cardW-11}`,'none','#a1a292',.61)+
            type(x+13,yCard+70,'1 bar',11.7)+type(x+13,yCard+88,card.notes,10.5)+
            use(i===0&&!s.unlockFirst?'icon-lock':'icon-unlock',x+cardW-27,yCard+66,18,19);
        if(s.playing===i) body+=use('icon-playhead',centers[i]-6,yCard-9,12,12);
    }
    if(s.length>4) {
        body+=rect(540,269,213,10,4,'#1e2a07','#596b32',.6)+
            type(646,277,`1–4 of ${s.length}   ›`,8,{anchor:'middle',upright:true,color:lime});
    }
    body+=button(20,418,137,37,'')+use('icon-play',32,429,15,15)+use('icon-stop',128,429,15,15)+
        type(87,441,s.playing===null?'Stopped':'Playing',11.1,{anchor:'middle',weight:400})+
        button(173,420,38,34,'')+use('icon-undo',183,428,18,18)+
        button(215,420,38,34,'')+use('icon-redo',225,428,18,18)+
        button(267,415,124,42,s.generateLabel??'GENERATE',{primary:true,pressed:s.generateLabel==='WORKING…',textSize:14})+
        button(399,417,113,38,'REGENERATE|SELECTED',{textSize:10.4})+
        button(525,420,101,34,'MIDI DRAG',{icon:'midi-drag',textSize:10.4})+
        button(634,418,121,37,'EXPORT MIDI',{icon:'midi-export',textSize:11.2})+
        rect(635,419,119,35,8,'none',lime,1.05);
    if(s.drag)body+=use(s.drag==='Ready'?'icon-drag-valid':'icon-drag-unavailable',613,407,12,12);
    if(s.message)body+=rect(363,390,392,21,6,'#151b09','#849e34',1)+
        type(559,404,s.message,10,{anchor:'middle',upright:true});
    if(s.menu)body+=use('inspector-frame',519,60,237,99)+type(534,80,'MIDNIGHT RESOLVE',12)+
        path('M532 88H743','none','#777b62',.55)+use('icon-preset-save',531,101,15,15)+
        type(555,114,'Save user preset…',11.5,{upright:true})+type(534,139,'Close    Esc',10,{upright:true,color:'#c6cbba'});
    if(s.inspector) {
        body+=use('inspector-frame',405,267,350,137)+label(420,287,'SELECTED CHORD')+
            type(739,287,'Esc',11,{anchor:'end',upright:true})+type(420,312,'Fmaj7',19)+
            type(420,329,'F2  E3  A3  C4',12.5,{upright:true})+
            label(420,350,'INVERSION')+selector(524,332,209,26,'Root Position',{sz:12})+
            label(420,378,'DURATION')+selector(524,360,114,26,'1 bar',{sz:12})+
            button(648,360,85,27,'AUDITION',{icon:'play',textSize:9.5});
    }
    if(record) {
        register('panel','static artwork',[0,0,768,480],'bg-panel-clean',{interactive:false,zIndex:0});
        register('brand','branding',[22,8,180,15],'logo-brand',{interactive:false,zIndex:5});
        register('product','branding',[29,22,380,34],'logo-product',{interactive:false,zIndex:5});
        register('preset','closed preset picker',[521,28,235,32],'selector-housing',{valueRectangle:[551,32,151,23]});
        register('preset_previous','previous preset',[524,31,26,26],'icon-preset-previous');
        register('preset_next','next preset',[725,31,28,26],'icon-preset-next');
        register('preset_save','save user preset',[532,93,207,30],'icon-preset-save',{zIndex:65});
        register('tension','continuous fader',[20,296,150,22],'control-tension-track',{sliderEndpoints:[[27,306],[162,306]],labelRectangle:[25,273,85,16],valueRectangle:[125,273,31,16],valueFormatting:'integer percent'});
        register('direction','indexed selector',[23,351,148,34],'selector-housing',{labelRectangle:[25,329,88,17],valueRectangle:[113,329,45,17],valueFormatting:'option display label'});
        register('scale_mode','indexed selector',[295,326,125,30],'selector-housing',{labelRectangle:[310,290,95,16],valueRectangle:[302,328,98,26]});
        register('voicing','indexed selector',[646,326,110,30],'selector-housing',{labelRectangle:[653,290,93,16],valueRectangle:[654,328,83,26]});
        register('tension_graph','read-only estimated harmonic contour',[181,104,574,56],null,{animated:true,interactive:false,zIndex:10});
        register('chord_lane','scrollable timed chord slots',[181,165,574,103],'card-frame',{zIndex:20});
        register('slot_card','repeated chord slot',[181,165,140.5,103],'card-frame',{stateAssets:{selected:assets.get('card-selection-overlay').filename}});
        register('slot_lock','toggle slot protection',[294,231,20,20],'icon-lock',{stateAssets:{unlocked:assets.get('icon-unlock').filename}});
        register('slot_duration','edit slot duration',[192,221,94,18],'icon-duration-handle');
        register('slot_inspector','anchored chord editor',[405,267,350,137],'inspector-frame',{zIndex:65});
        register('playhead','actual playback position',[181,156,574,112],'icon-playhead',{interactive:false,animated:true});
        for(const [id,x,w,assetId] of [['play',20,42,'icon-play'],['stop',115,42,'icon-stop'],['undo',173,38,'icon-undo'],['redo',215,38,'icon-redo'],
            ['generate',267,124,'button-generate-idle'],['regenerate_selected',399,113,'button-secondary'],['midi_drag',525,101,'icon-midi-drag'],['export_midi',634,121,'icon-midi-export']]) {
            register(id,'workflow action',[x,415,w,42],assetId,{stateAssets:id==='generate'?{pressed:assets.get('button-generate-pressed').filename}:{}});
        }
    }
    return body;
}

const approved = composition({},true);
save('QA/assembled-preview.svg',svg(768,480,approved));
const samples = {
    minimum:{tension:0,complexity:0,mood:'Joyful',direction:'Descend',key:'C',scale:'Major',length:2,voicing:'Close'},
    maximum:{tension:100,complexity:100,mood:'Suspenseful',direction:'Ascend',key:'D',scale:'Dorian',length:16,voicing:'Wide'},
    'direction-resolve':{}, 'direction-ascend':{direction:'Ascend'},'direction-descend':{direction:'Descend'},
    'direction-wander':{direction:'Wander'},'direction-cycle':{direction:'Cycle'},'direction-unresolved':{direction:'Unresolved'},
    'eight-slots':{length:8,voicing:'Open'},'four-slots':{},'root-position':{voicing:'Root Position'},
    'playing-while-selected':{playing:0},'unlocked-selection':{unlockFirst:true,selected:0},
    'generate-idle':{},'generate-working':{generateLabel:'WORKING…',message:'Generating alternatives'},
    'generate-cancelled':{message:'Generation cancelled · previous progression kept'},
    'generate-failed':{message:'Generation could not finish · progression kept'},
    'midi-drag-ready':{drag:'Ready',message:'Current progression ready to drag'},
    'midi-drag-unavailable':{drag:'Unavailable',message:'Drag unavailable · use Export MIDI'},
    'preset-open':{menu:true},'preset-navigation':{preset:'USER PRESET'}, 'selected-chord-inspector':{inspector:true},
    'pending-key-scale':{key:'D',scale:'Dorian',message:'Pending configuration · current progression remains A Natural Minor'},
};
for(const [id,settings] of Object.entries(samples)) {
    const folder=['minimum','maximum'].includes(id)?'Extremes':'Interaction-States';
    save(`References/${folder}/${prefix}${id}.svg`,svg(768,480,composition(settings)));
}

const original='References/Review/chord-architect-ribbon-harmony-refined.png';
const referenceData=readFileSync(join(root,original)).toString('base64');
const approvedData=Buffer.from(svg(768,480,approved)).toString('base64');
save('QA/reference-comparison.svg',svg(1552,514,
    rect(0,0,1552,514,0,'#171914')+
    type(8,19,'Approved ImageGen reference',13,{upright:true})+
    type(779,19,'Independent production assembly',13,{upright:true})+
    `<image href="data:image/png;base64,${referenceData}" x="4" y="27" width="768" height="480" preserveAspectRatio="none"/>`+
    `<image href="data:image/svg+xml;base64,${approvedData}" x="780" y="27" width="768" height="480"/>`));

for(const component of components) {
    const info={
        mood:{labelRectangle:[69,76,56,16],valueRectangle:[34,98,130,26],valueFormatting:'indexed mood label',tooltip:'Choose the emotional character used for subsequent generation'},
        key_root:{labelRectangle:[219,290,38,15],valueRectangle:[217,369,42,18],valueFormatting:'context-aware pitch-class name'},
        progression_len:{labelRectangle:[442,290,80,15],valueRectangle:[438,369,88,18],valueFormatting:'integer + chords'},
        complexity:{labelRectangle:[533,290,108,15],valueRectangle:[562,369,55,18],valueFormatting:'integer percent'},
        slot_lock:{tooltip:'Protect the chord from generation and destructive length changes'},
        regenerate_selected:{tooltip:'Replace selected unlocked slots while preserving adjacent slots'},
        export_midi:{tooltip:'Save the current progression as a Standard MIDI File'},
        midi_drag:{tooltip:'Drag the current progression as MIDI when supported by the host'}
    }[component.id];
    if(info)Object.assign(component,info);
}
json('Specifications/layout.json',{
    version:1, logicalCanvas:[768,480], aspectRatio:[8,5], editorSizes:{minimum:[640,400],default:[960,600],maximum:[1600,1000]},
    scale:'Uniform scale to available bounds; center editor and retain aspect ratio.',
    graphBounds:[181,104,574,56], chordLane:{viewport:[181,165,574,103],visualGap:4,maxVisibleCards:4,minimumCardWidth:140,
        minimumSize:'At 640×400 preserve four slots, or show up to four visible slots for 8 and 16 chords. Horizontally scroll at slot boundaries; preserve selection by stable ID.', duration:'Time axis is linear. Default span is one 4/4 bar. When durations differ, use proportional widths in the timeline and pan if the minimum card width would be violated.'},
    inspector:{anchor:'right edge of selected card clamped to workspace',maxBounds:[405,267,350,137],dismiss:'Esc or outside; preserve slot selection'},
    components
});

const manifest=[...assets.entries()].map(([id,a])=>({
    id, filename:a.filename, role:id, format:'svg', logicalSize:[a.w,a.h], actualPixelSize:null, scaleFactor:null,
    alpha:id!=='material-carbon', componentId:components.find(c=>c.assetFilename===a.filename)?.id??null,
    sha256:createHash('sha256').update(a.data).digest('hex'),
    provenance:'Independently drawn procedural vector artwork based on the approved visual design; no reference pixels extracted.',
    material:a.material,pivot:a.pivot,licensing:'Project-original SVG, with local system fonts only where text is used. See Licenses/NOTICES.md.',
    implementationNotes:id.includes('pointer')?'Rotate only this asset around pivot; leave the cap and lighting fixed.':id.includes('shadow')?'Composite behind moving asset, retain fixed orientation.':'Preserve aspect ratio unless layout defines a stretchable housing. Rasterize unsupported SVG filters when targeting JUCE.'
}));
json('Specifications/asset-manifest.json',{version:1,assets:manifest});
const exampleSettings={mood:'melancholic',tension:48,direction:'resolve',key_root:9,scale_mode:'natural-minor',progression_len:4,complexity:65,voicing:'smooth'};
json('Specifications/example-session.json',{
    description:'Illustrative, fixed preview fixture. No harmonic engine generated these notes.',
    schemaVersion:1,engineVersion:'design-fixture-v1',seed:'0000000000000000',
    generationSettings:exampleSettings,pendingSettings:exampleSettings,tonalContext:{keyRoot:9,scaleMode:'natural-minor'},
    tempoBpm:120,timeSignature:[4,4],totalBeats:16,editing:{selectedSlotIds:['slot-02'],revision:0},
    transport:{state:'stopped',activeNotes:[],playingSlot:null},
    slots:chordSlots.map(({symbol,fn,root,quality,extensions,midi,locked,estimate},i)=>({
        id:`slot-0${i+1}`,symbol,functionalLabel:fn,root,quality,extensions,startBeat:4*i,durationBeats:4,inversion:0,
        locked:!!locked,harmonicEstimate:estimate,notes:midi.map(number=>({number,channel:1,velocity:85,offsetBeats:0,durationBeats:4}))
    }))
});
