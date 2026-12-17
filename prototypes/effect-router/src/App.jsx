import { useRef, useState } from 'react';
import { movedPosition } from './module-movement.js';
import './styles.css';

const stereoEffect = ['left-in','right-in','param','left-out','right-out'];
const types = {
  Input: { ports: ['left-out','right-out'], color: 'io' },
  Output: { ports: ['left-in','right-in'], color: 'io' },
  Saturation: { ports:stereoEffect,color:'delay',planned:true,params:[['Amount','0',false]] },
  Filters: { ports:stereoEffect,color:'eq',planned:true,params:[['LPF freq','50'],['LPF res','0'],['HPF freq','0'],['HPF res','0']] },
  'Bit reduction': { ports:stereoEffect,color:'delay',planned:true,params:[['Bitcrush','0'],['Sample rate','0']] },
  'Mod FX': { ports:stereoEffect,color:'delay',planned:true,params:[['Rate','25'],['Depth','0'],['Offset','25'],['Feedback','0'],['Type','Off',false]] },
  EQ: { ports:stereoEffect,color:'eq',params:[['Bass','0'],['Treble','0'],['Bass F','25'],['Treb F','25']] },
  Delay: { ports:stereoEffect,color:'delay',params:[['Rate','1/8'],['Amount','25'],['Sync','On',false],['Type','Digital',false],['Ping','Off',false]] },
  Stutter: { ports:stereoEffect,color:'delay',planned:true,params:[['Rate','25']] },
  'Reverb send': { ports:['left-in','right-in','param','mono-out'],color:'control',planned:true,params:[['Send','0']] },
  'Reverb bus': { ports:['mono-in'],color:'control',planned:true },
  'Level / pan': { ports:stereoEffect,color:'eq',planned:true,params:[['Volume','25'],['Pan','0']] },
  Compressor: { ports:stereoEffect,color:'delay',planned:true,params:[['Threshold','0']] },
  Chorus: { ports:stereoEffect,color:'delay',planned:true,params:[['Rate','25'],['Depth','25'],['Mix','25']] },
  Reverb: { ports:stereoEffect,color:'delay',planned:true,params:[['Size','25'],['Damping','25'],['Mix','25']] },
  LFO: { ports:['param','out'],color:'control',planned:true,params:[['Rate','25'],['Shape','Sine',false]] },
  Envelope: { ports:['param','out'],color:'control',planned:true,params:[['Attack','0'],['Decay','25'],['Sustain','25'],['Release','25']] },
  'Env follower': { ports:['left-in','right-in','param','out'],color:'control',planned:true,params:[['Attack','0'],['Release','25']] },
};
// Non-automatable settings remain in the menu but do not occupy a grid pad.
for (const type of Object.values(types)) type.ports=type.ports.flatMap(port=>port==='param'?type.params.filter(([, ,automatable])=>automatable!==false).map(([name])=>`param:${name}`):[port]);
for (const name of ['Input','Output','Reverb bus','EQ','Delay']) types[name].limit=1;
const categories = { 'Audio I/O': ['Input','Output','Reverb bus'], Effects: ['Saturation','Filters','Bit reduction','Mod FX','EQ','Delay','Stutter','Reverb send','Level / pan','Compressor','Chorus','Reverb'], Control:['LFO','Envelope'], Analysis:['Env follower'] };
// Audio Clip's fixed path, shown as a design sketch. The shared reverb bus is a send, not an inline effect.
const start = ['Input','Saturation','Filters','Bit reduction','Mod FX','EQ','Delay','Stutter','Reverb send','Reverb bus','Level / pan','Compressor','Output'].map((type,i)=>({id:i+1,type,page:type==='Output'?0:Math.floor(i/8),pos:type==='Output'?14:(i%8)*16}));
const defaultEdges = [[1,2],[2,3],[3,4],[4,5],[5,6],[6,7],[7,8],[8,9],[8,11],[11,12],[12,13]];
const startConnections = [...defaultEdges.flatMap(([from,to])=>['left','right'].map(channel=>({from,to,fromPort:`${channel}-out`,toPort:`${channel}-in`,signal:'mono'}))),{from:9,to:10,fromPort:'mono-out',toPort:'mono-in',signal:'mono'}];
const outputSignal = type => ['LFO','Envelope','Env follower'].includes(type) ? 'control' : 'audio';
const isParam = port => port.startsWith('param:');
const direction = port => isParam(port) || port === 'in' || port.endsWith('-in') ? 'in' : 'out';
const signalType = (type,port) => isParam(port) ? 'control' : port.startsWith('left-') || port.startsWith('right-') || port.startsWith('mono-') ? 'mono' : port === 'out' && outputSignal(type) === 'control' ? 'control' : 'stereo';
const portName = port => isParam(port)?port.slice(6).toUpperCase():({in:'L/R IN',out:'L/R OUT', 'left-in':'L IN', 'right-in':'R IN', 'left-out':'L OUT', 'right-out':'R OUT', 'mono-in':'MONO IN', 'mono-out':'MONO OUT'})[port] ?? port.toUpperCase();
const colors = ['Cyan','Blue','Green','Amber','Red','Magenta','Violet','White'];
const defaultColor = {io:'White',eq:'Cyan',delay:'Amber',control:'Violet'};
const sameCable = (a,b) => a.from === b.from && a.to === b.to && (a.fromPort??'out') === (b.fromPort??'out') && (a.toPort??(a.param?`param:${a.param}`:'in')) === (b.toPort??(b.param?`param:${b.param}`:'in')) && a.param === b.param;

function CableScreen({cable,modules,connection}) {
  const control=Boolean(cable.param), minimum=control?-100:-120, maximum=control?100:24;
  const value=connection?.gain??(control?100:0);
  const position=Math.max(0,Math.min(100,(value-minimum)/(maximum-minimum)*100));
  const zero=(0-minimum)/(maximum-minimum)*100;
  const source=modules.find(m=>m.id===cable.from)?.type??'', destination=modules.find(m=>m.id===cable.to)?.type??'';
  const sourcePort=control?'OUT':portName(cable.fromPort??'out');
  const destinationPort=control?cable.param:portName(cable.toPort??'in');
  return <div className="cable-screen">
    <div className="cable-endpoints">
      <div className="cable-endpoint"><div className={types[source]?.planned?'planned-name':''} title={source}>{source.toUpperCase()}</div><div title={sourcePort}>{sourcePort.toUpperCase()}</div></div>
      <span className="cable-arrow" aria-hidden="true">→</span>
      <div className="cable-endpoint"><div className={types[destination]?.planned?'planned-name':''} title={destination}>{destination.toUpperCase()}</div><div title={destinationPort}>{destinationPort.toUpperCase()}</div></div>
    </div>
    <div className="cable-divider" />
    <div className="cable-value">{value}{control?'%':' dB'}</div>
    <div className="cable-scale" role="meter" aria-label={control?'Modulation strength':'Connection level'} aria-valuemin={minimum} aria-valuemax={maximum} aria-valuenow={value} aria-valuetext={`${value}${control?' percent':' decibels'}`}>
      {[0,20,40,60,80,100].map(tick=><span className="cable-tick" key={tick} style={{left:`${tick}%`}} />)}
      <span className="cable-zero" style={{left:`${zero}%`}} />
      <span className="cable-marker" style={{left:`${position}%`}} />
    </div>
  </div>;
}

export function App() {
  const [modules,setModules]=useState(start), [connections,setConnections]=useState(startConnections);
  const [screen,setScreen]=useState('grid'), [cursor,setCursor]=useState(0), [category,setCategory]=useState('Audio I/O');
  const [page,setPage]=useState(0), [acrossPage,setAcrossPage]=useState(null);
  const [selected,setSelected]=useState(null), [position,setPosition]=useState(null), [replacing,setReplacing]=useState(false), [pending,setPending]=useState(null);
  const [selectedPad,setSelectedPad]=useState(null), [modulePreview,setModulePreview]=useState(null);
  const [connectionScroll,setConnectionScroll]=useState(0);
  const [editing,setEditing]=useState(false), [values,setValues]=useState({});
  const [parametersFromActions,setParametersFromActions]=useState(false);
  const [cable,setCable]=useState(null);
  const [held,setHeld]=useState([]);
  const undoHistory=useRef([]);
  const [notice,setNotice]=useState('Tap an empty pad to add a module.');
  const current=modules.find(m=>m.id===selected), occupied=new Map();
  // Edits replace these objects rather than mutating them, so each snapshot remains intact.
  function remember(){undoHistory.current.push({modules,connections,values});if(undoHistory.current.length>100)undoHistory.current.shift();}
  function undo(){const previous=undoHistory.current.pop();if(!previous){setNotice('Nothing to undo.');return;}setModules(previous.modules);setConnections(previous.connections);setValues(previous.values);setSelected(null);setSelectedPad(null);setModulePreview(null);setPending(null);setAcrossPage(null);setHeld([]);setCable(null);setEditing(false);setReplacing(false);setCursor(0);setScreen('grid');setNotice('Undid the last edit.');}
  const pageModules=modules.filter(m=>(m.page??0)===page);
  pageModules.forEach(m=>types[m.type].ports.forEach((port,i)=>occupied.set(m.pos+i,{m,port})));
  const available=name=>!types[name].limit||modules.filter(m=>m.type===name&&(!replacing||m.id!==selected)).length<types[name].limit;
  const availableCategories=Object.keys(categories).filter(name=>categories[name].some(available));
  const choices=screen==='categories'?availableCategories:screen==='modules'?categories[category].filter(available):screen==='actions'?['Edit','Replace','Delete','Connect','Color']:screen==='color'?colors:screen==='cable-actions'?['Disconnect','Back']:[];
  const previewType=screen==='modules'?choices[cursor]:null;
  const previewPosition=replacing?current?.pos:position;
  const previewPads=previewType&&previewPosition!=null?types[previewType].ports.map((_,i)=>previewPosition+i).filter(i=>i<128&&Math.floor(i/16)===Math.floor(previewPosition/16)):[];
  const previewFits=previewType&&available(previewType)&&previewPads.length===types[previewType].ports.length&&previewPads.every(i=>!occupied.has(i)||(replacing&&occupied.get(i).m.id===selected));
  const selectedEndpoint=occupied.get(selectedPad);
  const endpointConnections=selectedEndpoint?connections.flatMap(c=>{
    const fromPort=c.fromPort??'out',toPort=c.toPort??(c.param?`param:${c.param}`:'in');
    const fromHere=c.from===selectedEndpoint.m.id&&fromPort===selectedEndpoint.port;
    const toHere=c.to===selectedEndpoint.m.id&&toPort===selectedEndpoint.port;
    if(!fromHere&&!toHere)return [];
    const peer=modules.find(m=>m.id===(fromHere?c.to:c.from));
    return peer?[{peer,port:fromHere?toPort:fromPort,arrow:fromHere?'→':'←'}]:[];
  }):[];
  function deleteCurrent(){
    if((screen==='cable'||screen==='cable-actions')&&cable){if(connections.some(c=>sameCable(c,cable)))remember();setConnections(cs=>cs.filter(c=>!sameCable(c,cable)));setCable(null);setScreen('grid');setNotice('Connection removed.');return;}
    if(!current){setNotice('Select a module or connection to delete.');return;}
    remember();setHeld([]);setPending(null);setConnections(cs=>cs.filter(c=>c.from!==selected&&c.to!==selected));setModules(ms=>ms.filter(m=>m.id!==selected));setSelected(null);setSelectedPad(null);setModulePreview(null);setScreen('grid');setNotice('Module and its connections removed.');
  }
  function rotate(n){
    if(screen==='cable'&&cable){const target=connections.find(c=>sameCable(c,cable));if(!target)return;const old=target.gain??(target.signal==='control'?100:0),next=target.signal==='control'?Math.min(100,Math.max(-100,old+n)):Math.min(24,Math.max(-120,old+n));if(next!==old){remember();setConnections(cs=>cs.map(c=>sameCable(c,cable)?{...c,gain:next}:c));}return;}
    if(screen==='parameters'&&editing&&current){const [name,initial]=types[current.type].params[cursor],key=`${current.id}:${name}`,value=values[key]??initial,num=Number(value);let next;if(Number.isFinite(num))next=String(Math.max(0,Math.min(50,num+n)));else{const options=name==='Sync'||name==='Ping'?['Off','On']:name==='Type'?['Digital','Analog']:['1/4','1/8','1/16'];next=options[(Math.max(0,options.indexOf(value))+n+options.length)%options.length];}if(next!==value){remember();setValues(v=>({...v,[key]:next}));}return;}
    if(screen==='grid'&&selectedEndpoint&&!acrossPage){setConnectionScroll(i=>Math.max(0,Math.min(Math.max(0,endpointConnections.length-4),i+n)));return;}
    const max=screen==='parameters'?(types[current.type].params.length-1):choices.length-1;if(max>=0)setCursor(i=>Math.max(0,Math.min(max,i+n)));
  }
  function back(){if(acrossPage){setAcrossPage(null);setNotice('Pending connection cancelled.');return;}if(screen==='color'){setScreen('actions');setCursor(4);setModulePreview(null);setNotice('Color change cancelled.');return;}if(screen==='parameters'&&editing){setEditing(false);return;}if(screen==='parameters'&&parametersFromActions){setScreen('actions');setCursor(0);setParametersFromActions(false);return;}if(screen==='cable-actions'){setScreen('cable');setCursor(0);}else if(screen==='modules'){setScreen('categories');setCursor(Math.max(0,availableCategories.indexOf(category)));}else if(screen!=='grid'){setScreen('grid');setCursor(0);}else{setSelected(null);setSelectedPad(null);setModulePreview(null);setPending(null);}}
  function choose(){
    if(screen==='color'&&current){const color=colors[cursor];if(color!==(current.color??defaultColor[types[current.type].color])){remember();setModules(ms=>ms.map(m=>m.id===selected?{...m,color}:m));}setModulePreview(null);setScreen('grid');setNotice(`${current.type} color set to ${color}.`);return;}
    if(screen==='cable'){setCursor(0);setScreen('cable-actions');return;}
    if(screen==='cable-actions'){if(cursor===0)deleteCurrent();else setScreen('cable');setCursor(0);return;}
    if(screen==='categories'){setCategory(choices[cursor]);setCursor(0);setScreen('modules');return;}
    if(screen==='modules'){
      const type=choices[cursor], pos=replacing?current.pos:position;
      if(!available(type)){setNotice(`${type} has reached its instance limit.`);return;}
      if(types[type].ports.some((_,i)=>pos+i>=128||Math.floor((pos+i)/16)!==Math.floor(pos/16)||(occupied.has(pos+i)&&occupied.get(pos+i).m.id!==selected))){setNotice('Module does not fit at this position.');return;}
      if(replacing){const incompatible=connections.some(c=>{const port=c.from===selected?(c.fromPort??'out'):c.to===selected?(c.toPort??(c.param?`param:${c.param}`:'in')):null;return port&&(!types[type].ports.includes(port)||signalType(current.type,port)!==signalType(type,port));});if(incompatible){setNotice('Replacement has incompatible ports. Existing connections are unchanged.');return;}if(type!==current.type)remember();setHeld([]);setPending(null);setModules(ms=>ms.map(m=>m.id===selected?{...m,type}:m));setModulePreview(selected);setSelectedPad(null);setNotice('Module replaced; compatible connections preserved.');}
      else{const id=Math.max(0,...modules.map(m=>m.id))+1;remember();setModules(ms=>[...ms,{id,type,pos,page}]);setSelected(id);setPending(null);setModulePreview(id);setSelectedPad(null);setNotice(`${type} added.${types[type].planned?' This module is a design example, not implemented routing.':''}`);}
      setScreen('grid');setCursor(0);return;
    }
    if(screen==='actions'){
      if(cursor===0){if(!types[current.type].params?.length){setNotice(`${current.type} has no editable settings.`);return;}setCursor(0);setEditing(false);setParametersFromActions(true);setScreen('parameters');setNotice(`Editing ${current.type}. Turn Select to choose a parameter.`);}
      if(cursor===1){setReplacing(true);setCursor(0);setScreen('categories');}
      if(cursor===2)deleteCurrent();
      if(cursor===3){setScreen('grid');setNotice('Hold one endpoint, then tap another to connect.');}
      if(cursor===4){setPending(null);setCursor(Math.max(0,colors.indexOf(current.color??defaultColor[types[current.type].color])));setModulePreview(selected);setScreen('color');setNotice('Turn Select to preview colors, press Select to apply, or Back to cancel.');}
      return;
    }
    if(screen==='parameters'){setEditing(v=>!v);setNotice(editing?'Turn Select to choose a parameter.':'Turn Select to change the value; press Select or Back to finish.');return;}
    if(current){setCursor(0);setScreen('actions');}
  }
  function connectControl(source,destination){
    const param=destination.port.slice(6),candidate={from:source.id,to:destination.id,fromPort:source.port,toPort:destination.port,param,signal:'control'};
    if(!connections.some(c=>sameCable(c,candidate)))remember();
    setConnections(cs=>cs.some(c=>sameCable(c,candidate))?cs:[...cs,{...candidate,gain:100}]);
    setCable(candidate);setPending(null);setAcrossPage(null);setScreen('cable');setNotice('Control connection selected. Turn Select to adjust modulation strength.');
  }
  function tap(i){
    const hit=occupied.get(i);
    setModulePreview(null);setSelectedPad(hit?i:null);
    const lastHeld=[...held].reverse().find(p=>p.index!==i&&occupied.get(p.index)?.m.id===p.moduleId);
    const heldHit=lastHeld?occupied.get(lastHeld.index):null;
    const activePending=heldHit?{id:heldHit.m.id,port:heldHit.port}:acrossPage&&acrossPage.page!==page?acrossPage:null;
    if(held.some(p=>p.index===i)){setNotice('This pad is held. Shift-click it again to release.');return;}
    if(!hit){setAcrossPage(null);setPosition(i);setSelected(null);setPending(null);setReplacing(false);setCursor(0);setScreen('categories');setNotice(`Adding at row ${Math.floor(i/16)+1}, column ${i%16+1}.`);return;}
    setSelected(hit.m.id);setScreen('grid');
    if(acrossPage&&activePending&&(activePending.id===hit.m.id||direction(activePending.port)===direction(hit.port))){setNotice('Choose a compatible endpoint, or press Back to cancel the pending connection.');return;}
    if(activePending&&isParam(activePending.port)&&direction(hit.port)==='out'&&activePending.id!==hit.m.id){if(signalType(hit.m.type,hit.port)!=='control'){setNotice('Audio outputs cannot connect to control parameters.');return;}connectControl({id:hit.m.id,port:hit.port},{id:activePending.id,port:activePending.port});return;}
    if(isParam(hit.port)&&activePending&&direction(activePending.port)==='out'&&activePending.id!==hit.m.id){const source=modules.find(m=>m.id===activePending.id);if(signalType(source.type,activePending.port)!=='control'){setNotice('Audio outputs cannot connect to control parameters.');return;}connectControl(activePending,{id:hit.m.id,port:hit.port});return;}
    if(activePending&&activePending.id!==hit.m.id&&direction(activePending.port)!==direction(hit.port)){const output=direction(hit.port)==='out'?{id:hit.m.id,port:hit.port}:activePending;const input=direction(hit.port)==='in'?{id:hit.m.id,port:hit.port}:activePending;const source=modules.find(m=>m.id===output.id),dest=modules.find(m=>m.id===input.id);const signal=signalType(source.type,output.port);if(signal!==signalType(dest.type,input.port)){setNotice(`Incompatible ports: ${signal} output and ${signalType(dest.type,input.port)} input.`);return;}const candidate={from:output.id,to:input.id,fromPort:output.port,toPort:input.port,signal};if(!connections.some(c=>sameCable(c,candidate)))remember();setConnections(cs=>cs.some(c=>sameCable(c,candidate))?cs:[...cs,{...candidate,gain:0}]);setCable(candidate);setScreen('cable');setPending(null);setAcrossPage(null);setNotice(`${signal==='mono'?'Mono':'Stereo'} audio connection selected. Turn Select to adjust its level in dB.`);return;}
    if(activePending&&acrossPage){setNotice('Choose a compatible endpoint, or press Back to cancel the pending connection.');return;}
    if(screen==='grid'&&selectedPad===i&&held.length===0&&!activePending&&!acrossPage){
      if(!types[hit.m.type].params?.length){setNotice(`${hit.m.type} has no editable settings.`);return;}
      setCursor(isParam(hit.port)?types[hit.m.type].params.findIndex(([name])=>name===hit.port.slice(6)):0);setParametersFromActions(false);setEditing(false);setScreen('parameters');setPending(null);setNotice(`Editing ${hit.m.type}${isParam(hit.port)?` ${portName(hit.port)}`:''}.`);return;
    }
    setConnectionScroll(0);setPending({id:hit.m.id,port:hit.port});setNotice(`${hit.m.type} ${portName(hit.port)} selected. Tap again to edit; turn Select to browse connections.`);
  }
  function shiftTap(i){
    if(held.some(p=>p.index===i)){setHeld(pads=>pads.filter(p=>p.index!==i));setPending(null);setNotice('Pad released.');return;}
    const hit=occupied.get(i);
    setModulePreview(null);setSelectedPad(hit?i:null);
    if(held.length){tap(i);setHeld(pads=>[...pads,{index:i,moduleId:hit?.m.id}]);return;}
    setHeld([{index:i,moduleId:hit?.m.id}]);setPending(hit?{id:hit.m.id,port:hit.port}:null);
    if(hit){setSelected(hit.m.id);setScreen('grid');setNotice(`${hit.m.type} ${hit.port} is held. Click another pad; Shift-click this pad to release.`);}
    else{setPosition(i);setSelected(null);setReplacing(false);setCursor(0);setScreen('categories');setNotice('Empty pad held. Shift-click it again to release.');}
  }
  function moveModule(dx,dy){
    const pad=[...held].reverse().find(p=>occupied.get(p.index)?.m.id===p.moduleId&&p.moduleId!==undefined);
    const module=pad&&modules.find(m=>m.id===pad.moduleId);
    if(!module){setNotice('Hold a module pad with Shift-click before turning an encoder.');return;}
    const next=movedPosition(pageModules,module,dx,dy,type=>types[type].ports.length);
    if(next===null){setNotice('The module cannot move there: the grid edge or another module blocks it.');return;}
    const offset=next-module.pos;
    remember();
    setModules(items=>items.map(item=>item.id===module.id?{...item,pos:next}:item));
    // The browser latch follows the moved module so repeated encoder turns stay attached to the same pad.
    setHeld(pads=>pads.map(item=>item.moduleId===module.id?{...item,index:item.index+offset}:item));
    setSelectedPad(pad.index+offset);
    setSelected(module.id);setPending(null);setModulePreview(null);setScreen('grid');
    setNotice(`${module.type} moved to row ${Math.floor(next/16)+1}, column ${next%16+1}. Connections are unchanged.`);
  }
  function vertical(n){
    if(held.some(p=>occupied.get(p.index)?.m.id===p.moduleId&&p.moduleId!==undefined)){moveModule(0,n);return;}
    const next=Math.max(0,page+n);if(next===page)return;
    const source=occupied.get(selectedPad);
    const pendingEndpoint=acrossPage??(source&&['grid','parameters'].includes(screen)?{id:source.m.id,port:source.port,page}:null);
    setAcrossPage(pendingEndpoint);setPage(next);setSelected(null);setSelectedPad(null);setPending(null);setHeld([]);setModulePreview(null);setScreen('grid');setEditing(false);
    setNotice(pendingEndpoint?`Page ${next+1}: choose the other endpoint, or press Back to cancel.`:`Page ${next+1}. Tap an empty pad to add a module.`);
  }
  const crossSource=acrossPage&&modules.find(m=>m.id===acrossPage.id);
  const litSources=[...held.map(p=>occupied.get(p.index)).filter(Boolean),occupied.get(selectedPad),crossSource?{m:crossSource,port:acrossPage.port}:null].filter(Boolean);
  function padColor(module){const color=screen==='color'&&module.id===selected?colors[cursor]:module.color;return color?`palette-${color.toLowerCase()}`:types[module.type].color;}
  function connectedTo(hit){
    if(!hit)return false;
    const endpoint=(module,port,item)=>item.m.id===module&&item.port===port;
    return litSources.some(source=>connections.some(c=>{
      const fromPort=c.fromPort??'out',toPort=c.toPort??(c.param?`param:${c.param}`:'in');
      return endpoint(c.from,fromPort,source)&&endpoint(c.to,toPort,hit)
        ||endpoint(c.to,toPort,source)&&endpoint(c.from,fromPort,hit);
    })) || (screen==='cable'&&cable&&(endpoint(cable.from,cable.fromPort??'out',hit)||endpoint(cable.to,cable.toPort??(cable.param?`param:${cable.param}`:'in'),hit)));
  }
  return <main><header><div><p className="eyebrow">DELUGE / DESIGN PROTOTYPE</p><h1>Track routing</h1><p>Explore the interface. No audio is processed and no firmware is changed.</p></div><small>LOCAL CONCEPT</small></header>
    <section className="instrument"><div className="top"><div className="knobs"><button className="knob" onClick={choose}>SELECT</button><div><button onClick={()=>rotate(-1)}>− Turn</button><button onClick={()=>rotate(1)}>Turn +</button></div></div>
    <div className="oled" aria-live="polite">{['categories','modules','actions','cable-actions','color'].includes(screen)?<>
      <div className="title">{screen==='categories'?(replacing?'REPLACE MODULE':'ADD MODULE'):screen==='modules'?category.toUpperCase():screen==='cable-actions'?'CONNECTION':<span className={`module-name ${types[current?.type]?.planned?'planned-name':''}`}>{current?.type.toUpperCase()}{screen==='color'?' COLOR':''}</span>}</div>
      <div className="list">{choices.slice(Math.max(0,cursor-3),Math.max(0,cursor-3)+4).map((s,i)=><div className={`${cursor===i+Math.max(0,cursor-3)?'selected':''} ${screen==='modules'&&types[s].planned?'planned-name':''}`} key={s}>{s}</div>)}</div>
    </>:screen==='parameters'&&current?<><div className="title"><span className={`module-name ${types[current.type].planned?'planned-name':''}`}>{current.type.toUpperCase()}</span> <span>{editing?'EDIT':`${cursor+1}/${types[current.type].params.length}`}</span></div><div className="tiles">{types[current.type].params.slice(Math.max(0,cursor-3),Math.max(0,cursor-3)+4).map(([name,value],i)=><div className={Math.max(0,cursor-3)+i===cursor?'tile selected':'tile'} key={name}><b>{values[`${current.id}:${name}`]??value}</b><small>{name}</small></div>)}</div></>:screen==='cable'&&cable?<CableScreen cable={cable} modules={modules} connection={connections.find(c=>sameCable(c,cable))} />:<><div className="title">TRACK ROUTING <span>PAGE {page+1}</span></div><p className={selectedEndpoint&&!acrossPage?'endpoint-heading':''}>{acrossPage?<>CONNECT <span className={types[crossSource?.type]?.planned?'planned-name':''}>{crossSource?.type.toUpperCase()}</span> / {portName(acrossPage.port)}</>:current?<><span className="endpoint-label"><span className={types[current.type].planned?'planned-name':''}>{current.type.toUpperCase()}</span>{pending?` / ${portName(pending.port)}`:''}</span>{selectedEndpoint&&<span className="connection-count" aria-label={`${endpointConnections.length} connections`}>C[{endpointConnections.length}]</span>}</>:'SELECT A PAD'}</p>{acrossPage?<small>SELECT ENDPOINT · BACK TO CANCEL</small>:selectedEndpoint&&<div className="endpoint-connections">{endpointConnections.slice(connectionScroll,connectionScroll+4).map((c,i)=><div key={i}>{c.arrow} <span className={types[c.peer.type].planned?'planned-name':''}>{c.peer.type.toUpperCase()}</span> / {portName(c.port)} · P{(c.peer.page??0)+1}</div>)}</div>}</>}</div><div className="hardware-buttons"><button className="back" onClick={back}>BACK</button><button className="back" onClick={undo}>UNDO</button><button className="back" onClick={deleteCurrent}>DELETE</button></div></div>
    <div className="encoders"><div><span>HORIZONTAL</span><button onClick={()=>moveModule(-1,0)}>Left</button><button onClick={()=>moveModule(1,0)}>Right</button></div><div><span>VERTICAL</span><button onClick={()=>vertical(-1)}>Up</button><button onClick={()=>vertical(1)}>Down</button></div></div>
    <div className="pad-area"><div className="matrix" role="grid" aria-label="Routing grid, sixteen columns by eight rows">{Array.from({length:128},(_,i)=>{const h=occupied.get(i);const connected=connectedTo(h), preview=previewPads.includes(i);return <button key={i} role="gridcell" className={`pad ${h?padColor(h.m):''} ${h&&(i===selectedPad||h.m.id===modulePreview)?'active':''} ${connected?'connected':''} ${held.some(p=>p.index===i)?'held':''} ${screen==='categories'&&!replacing&&i===position?'placement-anchor':''} ${preview?`placement-preview ${previewFits?'placement-valid':'placement-invalid'} ${types[previewType].color}`:''}`} onClick={e=>e.shiftKey?shiftTap(i):tap(i)} aria-pressed={held.some(p=>p.index===i)} aria-label={h?`${h.m.type} ${h.port}, row ${Math.floor(i/16)+1}, column ${i%16+1}`:`Empty pad, row ${Math.floor(i/16)+1}, column ${i%16+1}`} title={preview?`${previewType} placement${previewFits?'':' (does not fit)'}`:h?`${h.m.type} · ${h.port}`:'Add module'}/>})}</div><div className="sidebar" aria-label="Page indicators">{Array.from({length:16},(_,i)=>{const indicator=Math.floor(page/8)*8+Math.floor(i/2),hasModules=modules.some(m=>(m.page??0)===indicator),isPage=i%2===1;return <button key={i} className={`pad ${isPage&&hasModules?'page-content':''} ${isPage&&indicator===page?'page-current':''}`} disabled aria-label={isPage?`Page ${indicator+1}${hasModules?', has modules':''}${indicator===page?', current':''}`:'Sidebar pad not assigned'} />;})}</div></div><div className="legend"><span>Colors identify modules</span><span>Right column: pages</span><span>Shift-click to hold</span></div></section>
    <section className="help"><div><h2>Explore</h2><ol><li>Turn Vertical to change pages. The right column shows pages with modules and the current page.</li><li>Tap an empty pad, then turn and press Select to choose a category and module.</li><li>Tap a module pad to see its connections; turn Select to browse the list. Tap it again to edit its parameter or module.</li><li>Tap an endpoint and press Select for Edit, Replace, Delete, or Color. Use UNDO to reverse edits.</li><li>Shift-click any module pad to hold it; use Horizontal or Vertical to move the module. Shift-click the held pad again to release it.</li><li>On one page, hold an endpoint and click another to connect. Across pages, tap an endpoint, change pages, and tap the other endpoint. Press Back to cancel.</li><li>Turn Select to adjust an audio connection in dB or a control connection in percent.</li></ol></div><div><h2>Current state</h2><p>{notice}</p><p className="muted">{connections.length} connections. Red LCD names mark planned routing modules, not missing effects in the fixed firmware path. Modules at their instance limit are hidden when adding.</p><p className="muted">The default sketch follows the Audio Clip path. Reverb is a shared bus fed by a mono send; the sketch does not model every gain detail. No audio is processed.</p><p className="muted">Separate left and right ports, per-channel routing, control routing, and hardware gestures are concepts only. The current firmware routes stereo pairs together.</p></div></section></main>
}
