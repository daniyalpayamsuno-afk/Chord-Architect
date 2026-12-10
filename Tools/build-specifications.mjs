import { mkdirSync, writeFileSync } from 'node:fs';
import { fileURLToPath } from 'node:url';
import { join } from 'node:path';

const dir=fileURLToPath(new URL('../Specifications/',import.meta.url));
mkdirSync(dir,{recursive:true});
const write=(name,value)=>writeFileSync(join(dir,name+'.json'),JSON.stringify(value,null,2)+'\n');
const options=labels=>labels.map(label=>({id:label.toLowerCase().replaceAll(' ','-'),label}));
const percent=(id,label,defaultValue,asset)=>({id,label,kind:'continuous',minimum:0,maximum:100,default:defaultValue,
    unit:'percent',normalized:'value / 100',display:'round(value) + %',asset});
const indexed=(id,label,choices,defaultValue,asset)=>({id,label,kind:'indexed',options:choices,default:defaultValue,
    normalized:'index / (optionCount - 1); decode using nearest index',display:'option label',asset});
const settings=[
    indexed('mood','MOOD',options(['Joyful','Hopeful','Romantic','Melancholic','Nostalgic','Dreamy','Dark','Dramatic','Mysterious','Peaceful','Energetic','Suspenseful']),'melancholic','control-mood-cap'),
    percent('tension','TENSION',35,'control-tension-track'),
    indexed('direction','DIRECTION',options(['Resolve','Ascend','Descend','Wander','Cycle','Unresolved']),'resolve','selector-housing'),
    indexed('key_root','KEY',['C','C♯','D','E♭','E','F','F♯','G','A♭','A','B♭','B'].map((label,id)=>({id,label})) ,9,'control-compact-cap'),
    indexed('scale_mode','SCALE',options(['Major','Natural Minor','Harmonic Minor','Melodic Minor','Dorian','Phrygian','Lydian','Mixolydian','Locrian','Phrygian Dominant']),'natural-minor','selector-housing'),
    indexed('progression_len','LENGTH',[2,4,8,16].map(id=>({id,label:id+' chords'})),4,'control-compact-cap'),
    percent('complexity','COMPLEXITY',40,'control-compact-cap'),
    indexed('voicing','VOICING',options(['Close','Open','Smooth','Wide','Root Position']),'smooth','selector-housing')
];
write('parameter-map',{version:1,
    automationPolicy:'Initial integration stores generation settings in session and presets. Host automation is disabled by default until the host-specific policy is tested. If an adapter exposes settings, write pending scalar values using atomics; no host automation event generates, transposes, revoices, deletes, or exports.',
    binding:'Generation settings update pending configuration only. Current progression metadata, playback and export refer to the committed immutable snapshot.',
    parameters:settings.map(p=>({...p,hostAutomatable:false,
        rotary:p.asset.includes('cap')?{startDegrees:-132,endDegrees:132,detents:p.kind==='indexed'?p.options.length:null}:null})),
    modeNotes:{'melodic-minor':'Use ascending or jazz pitch collection in both melodic directions.',pitchSystem:'12-tone equal temperament; spelling follows key and scale context.'},
    actions:{
        generate:'Generate from pending settings, preserving locked slots. Publish only a validated complete transaction.',
        regenerate_selected:'Regenerate exactly the selected unlocked slots, preserving all other slots.',
        slot_lock:'Toggle protection by stable slot ID.',
        slot_edit:'Edit chord, inversion, notes or duration by stable slot ID after validation. Explicit manual edit requires unlocking a locked slot.',
        slot_audition:'Audition the selected slot using snapshot notes.',
        play:'Start local audition or start consuming host transport according to routing mode.',
        stop:'Stop audition and flush only plugin-owned active notes.',
        undo:'Restore previous committed edit transaction.',
        redo:'Restore next committed edit transaction.',
        midi_drag:'Prepare a Standard MIDI File from the current snapshot before supported drag.',
        export_midi:'Save exact committed progression to disk.',
        preset_previous:'Select preceding preset while preserving committed progression until explicit generation.',
        preset_next:'Select next preset while preserving committed progression until explicit generation.',
        preset_save:'Save a user configuration and optionally its documented fixed progression.'
    }});

write('design-tokens',{version:1,
    colors:{text:'#fff5dd',secondaryText:'#c6cbba',accent:'#c9ff00',accentHighlight:'#efff8d',accentDark:'#607700',
        graphite:'#171816',enamel:'#262724',glass:'#0c0e0b',selectedEdge:'#c9ff00',playing:'#fff5dd',
        failed:'#ffc29d',disabledText:'#a7ab99',focus:'#fbffbc'},
    spacing:[2,4,6,8,12,16,24],radii:{card:10,workflow:8,selector:14,frame:22},
    strokes:{hairline:.6,outline:1.05,selection:1.8,contour:1.6,focus:2},
    typography:{family:'Arial',fallback:['Helvetica','Liberation Sans','sans-serif'],units:'logical px',
        roles:{
            brand:{size:12.3,weight:900,style:'italic',tracking:1.75,lineHeight:15,align:'left'},
            product:{size:33,weight:900,style:'13° oblique transform',tracking:0,lineHeight:38,align:'left'},
            chord:{size:26,weight:700,style:'italic',tracking:0,lineHeight:30,align:'left'},
            label:{size:12,weight:700,style:'upright',tracking:1.05,lineHeight:15,align:'centered if local'},
            value:{size:13,weight:700,style:'italic',tracking:0,lineHeight:16,align:'by control'},
            notes:{size:10.5,weight:700,style:'italic',tracking:0,lineHeight:13,align:'left'},
            action:{size:11.2,weight:700,style:'italic',tracking:0,lineHeight:12,align:'center'},
            status:{size:11.1,weight:400,style:'italic',tracking:0,lineHeight:14,align:'by control'}
        }},
    shadows:{cap:'Stationary, 2.3 px deviation, black 70%, 2 px lower bias',focus:'Crisp secondary 2 px outline without changing target bounds'},
    metal:{finish:'Directional radial brush and small fixed concentric grooves',rotation:'Only pointer moves'},
    optical:{ribbon:'Fixed lime laminate with glancing highlight',reflection:'9% maximum opacity and static',curveBloom:'3 px deviation on a separate low-opacity underlay'},
    visualRules:{moodAccent:'Keep the product lime identity. An optional mood tint is secondary to the plain-language mood label.',
        harmonicFunction:'Use chord symbol and optional function text; distinguish intentional chromatic content with an accessible text annotation.',
        tension:'Solid four-point trace over beat coordinates, no audio units, with separate dashed target only when the model supplies one.',
        selected:'Double outline and selected semantics.',locked:'Filled closed lock with dark keyhole; unlocked uses outline with lifted shackle.',
        playing:'White triangle and beat line, independent of selection and lock.',export:'Pair status glyph with text. Do not indicate host drop acceptance without evidence.'},
    animation:{maxHz:60,guiSnapshotHz:30,stateTransitionMs:120,overshoot:false,reducedMotion:'Disable easing and glow pulses; retain necessary playhead movement.'},
    interaction:{
        idle:'Base surface',hover:'Increase rim luminance; retain name',pressed:'Inset highlight or pressed Generate asset',
        active:'Visible pointer or pressed state',selected:'Independent double outline',disabled:'Muted contrast, accessible unavailable reason',
        keyboardFocused:'Outer 2 px ivory ring',automationHighlighted:'Temporary inset indicator when a supported host adapter reports a change',
        locked:'Filled padlock',playing:'White playhead',pendingConfiguration:'Pending badge beside configuration group with explicit action',
        working:'Text Working with progress only when measured',failed:'Status with retry and unchanged progression',
        cancelled:'Text confirms cancellation and retained progression'
    }});

const id={type:'string',minLength:1};
const locked={type:'boolean'};
const beat={type:'number',minimum:0};
const duration={type:'number',exclusiveMinimum:0};
const settingProperties=Object.fromEntries(settings.map(item=>[
    item.id,item.kind==='indexed'?{enum:item.options.map(o=>o.id)}:{type:'number',minimum:0,maximum:100}
]));
write('progression-schema',{
    $schema:'https://json-schema.org/draft/2020-12/schema',title:'CHORD ARCHITECT progression',type:'object',
    required:['schemaVersion','engineVersion','seed','generationSettings','pendingSettings','tonalContext','timeSignature','totalBeats','slots','editing'],
    properties:{
        schemaVersion:{const:1},engineVersion:id,seed:{type:'string',pattern:'^[0-9a-f]{16}$'},
        generationSettings:{$ref:'#/$defs/settings'},pendingSettings:{$ref:'#/$defs/settings'},
        tonalContext:{type:'object',required:['keyRoot','scaleMode'],properties:{keyRoot:settingProperties.key_root,scaleMode:settingProperties.scale_mode}},
        timeSignature:{type:'array',prefixItems:[{type:'integer',minimum:1,maximum:32},{enum:[1,2,4,8,16,32]}],items:false,minItems:2},
        totalBeats:duration,
        slots:{type:'array',minItems:2,maxItems:16,items:{$ref:'#/$defs/slot'}},
        editing:{type:'object',required:['selectedSlotIds'],properties:{selectedSlotIds:{type:'array',uniqueItems:true,items:id},revision:{type:'integer',minimum:0}}},
        provenance:{enum:['generated','manual','factory-fixed','user-fixed']}
    },
    $defs:{
        settings:{type:'object',required:Object.keys(settingProperties),properties:settingProperties,additionalProperties:false},
        slot:{type:'object',required:['id','root','quality','extensions','symbol','notes','startBeat','durationBeats','inversion','locked'],
            properties:{id,root:{type:'integer',minimum:0,maximum:11},quality:id,extensions:{type:'array',items:id},symbol:id,
                functionalLabel:{type:['string','null']},spelling:{type:'string'},intentionalChromatic:locked,
                startBeat:beat,durationBeats:duration,inversion:{type:'integer',minimum:0},locked,manualEdit:locked,
                harmonicEstimate:{type:['number','null'],minimum:0,maximum:1},notes:{type:'array',minItems:1,maxItems:16,items:{$ref:'#/$defs/note'}}}},
        note:{type:'object',required:['number','channel','velocity','offsetBeats','durationBeats'],
            properties:{number:{type:'integer',minimum:0,maximum:127},channel:{type:'integer',minimum:1,maximum:16},
                velocity:{type:'integer',minimum:1,maximum:127},offsetBeats:beat,durationBeats:duration}}
    },
    $comment:'Cross-field validation: require unique IDs, contiguous sorted slots, sum of durations equals totalBeats, supported committed slot count 2/4/8/16, note intervals within owning slot, unique same channel/note for overlapping intervals, symbol/notes consistent with the voiced chord, and selected IDs resolve to slots. Preserve all locked chord/note content and manual edits outside the regeneration scope. Migrate unknown versions explicitly; reject invalid imports without replacing current state. Engine version and seed determine reusable generation choices.'
});

write('visual-telemetry',{version:1,
    transportUnits:'Quarter-note beats in the committed progression timeline.',
    publication:'GUI polls immutable versioned progression snapshots. Bounded preallocated audio-to-GUI status queue carries revision and transport data. Drop stale/unmatched revisions.',
    realtime:'No allocation, blocking, file IO, GUI calls or model computation on the audio thread.',
    sources:[
        {id:'beat',source:'host or local audition clock',type:'number|null',range:'0..totalBeats',maxHz:60,smoothing:'Interpolate only while valid and playing. Snap on discontinuity.',destination:'playhead',idle:null},
        {id:'current_slot',source:'Scheduler interval lookup',type:'slotId|null',range:'current revision IDs',maxHz:60,smoothing:'none',destination:'playing marker',idle:null},
        {id:'audition_state',source:'Audition or host transport adapter',type:'enum',range:['stopped','playing','unavailable'],maxHz:60,smoothing:'none',destination:'transport label',idle:'stopped'},
        {id:'active_notes',source:'Scheduler owned note counts',type:'bounded array',range:'MIDI 0..127, channels 1..16',maxHz:60,smoothing:'none',destination:'optional inspector note activity',idle:[]},
        {id:'estimated_tension',source:'Composition model using harmony function, dissonance, chromaticism and local context',type:'number|null per slot',range:'0..1',maxHz:30,smoothing:'curve between beat-centered points only; no estimate if unavailable',destination:'estimated harmonic tension contour',idle:'show committed progression'},
        {id:'direction_metric',source:'Voice assignment or bass notes from committed snapshot',type:'number|null per slot',range:'signed semitones',maxHz:30,smoothing:'none',destination:'optional detail overlay',idle:'last valid revision'},
        {id:'generation',source:'Background generation job',type:'state and optional measured fraction',range:'0..1 or null',maxHz:15,smoothing:'none',destination:'workflow status',idle:'idle'}
    ], unavailable:'Hide stale playheads, unknown estimates, and unknown note activity. Display unavailable routing explicitly. The tension heuristic is a compositional estimate, with no audio measurements.'});

write('workflow-state-machine',{version:1,
    regions:{configuration:['clean','pending'],generation:['idle','requested','generating','completed','cancelled','failed'],
        editor:['idle','editing'],transport:['stopped','auditioning','unavailable'],export:['idle','exporting','completed','failed','unavailable'],
        slot:['selected','locked','playing']},
    transitions:[
        ['configuration','clean','setting changed','pending','Keep committed progression, including locks.'],
        ['configuration','pending','validated generation commit','clean','Only clear if committed settings match current pending settings.'],
        ['generation','idle','generate or regenerate selection','requested','Capture base revision, seed, pending settings and protected slot IDs.'],
        ['generation','requested','job accepted','generating','Run on worker. Preserve audible and visible committed content.'],
        ['generation','generating','valid current revision result','completed','Publish atomically as one undoable edit. Preserve locked slots.'],
        ['generation','generating','cancel requested','cancelled','Suppress late result; previous progression remains.'],
        ['generation','generating','invalid, revision conflict or job error','failed','Keep previous committed progression; show reason.'],
        ['generation','requested','cancel requested','cancelled','Drop request before worker starts.'],
        ['generation','completed|cancelled|failed','dismiss or new action','idle','Keep rollback or commit result as appropriate.'],
        ['editor','idle','begin edit','editing','Capture stable slot ID. Locked slots require explicit unlock.'],
        ['editor','editing','commit valid edit or cancel','idle','Commit one transaction, or roll back draft.'],
        ['transport','stopped','valid play','auditioning','Schedule from committed revision.'],
        ['transport','auditioning','stop or path unavailable','stopped|unavailable','Flush owned active notes.'],
        ['export','idle','file export or supported drag','exporting','Freeze revision and serialize SMF on worker.'],
        ['export','idle','drag unsupported','unavailable','Show Export MIDI fallback.'],
        ['export','exporting','write success or error','completed|failed','No inferred host drop acceptance.']
    ],
    transactions:'Store before and after revision, affected slot IDs, selection and pending settings. Reject destructive length change when it would remove a locked slot until explicitly resolved. Undo and redo create a new consistent revision.',
    restore:'Restore committed slots, lock and selection, seed, versioned settings and pending settings. Start stopped and idle. Do not restore an active job, held MIDI note or drag.',
    slotPolicy:'Selected, locked and playing are independent flags. Only the scheduler marks playing. Render all applicable glyphs without covering chord text.',
    progress:'Show working text if actual progress is unavailable. Reserved routing and IO failures remain explicit.'});

write('midi-integration-spec',{version:1,
    scheduling:{beatUnit:'quarter note',sampleOffset:'For a constant-tempo interval, round((eventBeat - blockStartBeat) * 60 * sampleRate / bpm). For tempo changes, integrate piecewise within host-provided intervals.',bounds:'Treat blocks as half-open [start,end); carry boundary events forward. Validate finite host beat and BPM.',
        policy:'Schedule note-offs before note-ons at an equal timestamp. Track active notes by channel and number with the owning revision. Pair every note-on with its note-off, and cap voices at 16 per slot.',
        discontinuity:'On stop, seek, loop wrap, route change or revision boundary, flush owned active notes before rescheduling. Chase held notes at a seek point only in a defined and tested mode.',
        velocity:'Use stored integer 1..127. Channel 1 default; honor stored channel 1..16. Never emit velocity-zero note-on as a musical onset.'},
    standardMidiFile:{format:0,ppq:960,trackCount:1,timing:'Round absolute beat to tick; convert to delta after stable sort. Enforce duration >= one tick. At equal tick order note-offs before note-ons. Write tempo, meter and end-of-track meta at defined locations.',
        semantics:'Freeze the committed revision; write exact note numbers, channels, normalized timing and velocities. Configuration changes alone do not modify exports. Do not generate alternative material during export.',
        storage:'Serialize off the audio callback to a complete temporary file before publishing or starting drag.'},
    routing:{internalAudition:'Optional instrument path to test separately. Do not infer this capability from plugin format.',external:'VST3 instrument/MIDI-output configuration and AU MIDI effect need per-host validation.',
        drag:'Enable only after valid file preparation and available host/platform drag route. No claim of drop acceptance absent explicit confirmation.',
        fallback:'Always provide Export MIDI as explicit Save As. Surface failure without changing the progression.'},
    verification:'Planned engineering verification for Windows VST3 x64 and macOS universal AU: transport, tempo/meter, routing, drag/drop, atomic export and stuck-note cleanup under seek, loop and revision change.'});
