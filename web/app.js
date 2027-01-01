import {readGraph,kinds,display_kinds,markers,matchingForm,appendFormula,appendParts,definitionParts,constructionRows,constructionText} from './report.js?v=8'
import {problemText} from './problem.js?v=7'
import {autoLabels} from './labels.js?v=6'
import {diagram} from './diagram.js?v=4'

const $ = id=>document.getElementById(id)
const el = (tag,text='')=>Object.assign(document.createElement(tag),{textContent:text})
const fields=['bashMin','bashMax','pointsMin','pointsMax','unusedFilter','symFilter','proofFilter', 'genFilter']
const settings = ['source','customPair','trials','points','depth','scope','bound','minimum','easy',
                  'filterA','filterB','symmetric','sort','helpers','contacts','tangencies','mixedCircles',...fields]
const key = 'geo-writer-settings-v1'
let saved = {}
try { saved = JSON.parse(localStorage.getItem(key)) || {} } catch {}
let worker, request=0, timer, graph, report, visible, current, active, labels
const pending = new Map()
const label = i=>labels[i] || graph.objects[i].name
const board = diagram($,query)
const initial = $('source').value

function renderMath() {
  if (window.MathJax && MathJax.typesetPromise) {
    MathJax.typesetPromise().catch((err) => console.error(err))
  } else {
    window.addEventListener('load', () => {
      window.MathJax?.typesetPromise?.().catch(console.error)
    }, { once: true })
  }
}

function error(message='') {
  $('error').hidden = !message
  $('error').textContent = message
  if (message) scrollTo(0,0)
}
function page(id) {
  for (const name of ['setup','results','running']) $(name).hidden = name!==id
  $('about').hidden = id!=='setup'
  $('about-link').hidden = id!=='setup'
  $('new').hidden = $('save').hidden = id!=='results'
  $('import').disabled = id==='running'
  clearInterval(timer)
  error()
}
function query(action,input,files) {
  return new Promise((resolve,reject)=>{
    pending.set(++request,{resolve,reject})
    worker.postMessage({action,input,id:request,files})
  })
}
function boot() {
  $('generate').disabled=true
  worker = new Worker('./worker.js'+new URL(import.meta.url).search,{type:'module'})
  worker.onerror=()=>{
    for (const item of pending.values()) item.reject(Error('The geometry worker stopped. Reload or reduce the number of points.'))
    pending.clear()
    error('Cannot load the geometry engine. Build with make web and serve this folder over HTTP.')
  }
  worker.onmessage=({data})=>{
    if (data.tools) {
      const rows = data.tools.split('\n');
      const tools = [];
      for(let i=0; i<rows.length; i+=3){
        $('ref').innerHTML += `<tr><td><code>${rows[i]+'('+rows[i+1]+')'}</code></td> <td>${rows[i+2]}</td></tr>`
        tools.push(rows[i])
      }
      renderMath()
      choices('tools',tools,tools,'toolCount')
      symmetry(saved.symmetry??'B,C')
    } else if (data.trial) {
      $('status').textContent='Trial '+data.trial+' of '+data.total
      $('progress').max=data.total
      $('progress').value=data.trial-1
    } else {
      const item=pending.get(data.id)
      if (item) data.error?item.reject(Error(data.error)):item.resolve(data.text)
      pending.delete(data.id)
    }
  }
}
const checks = id=>[...$(id).querySelectorAll('input')]
const selected = (id,checked=true)=>checks(id).filter(x=>x.checked===checked).map(x=>x.value)
function choices(id,values,display_values,count) {
  const box=$(id)
  box.replaceChildren()
  const update=()=>{if (count) $(count).textContent=selected(id).length+' / '+values.length}
  if (count) for (const choice of ['All','None']) {
    const button=el('button',choice)
    button.type='button'
    button.className='plain'
    button.onclick=()=>{
      checks(id).forEach(x=>x.checked=choice==='All')
      update()
      persist()
    }
    box.append(button)
  }
  const grid=el('div')
  grid.className='choices'
  for (let i=0; i<values.length; ++i) { 
    const name = values[i]
    const display_name = display_values[i]
    const row=el('label')
    const input=el('input')
    input.type='checkbox'
    input.value=name
    input.checked=saved[id]?.includes(name) ?? Boolean(count)
    input.onchange=update
    input.innerHTML=display_name
    row.className='check'
    row.append(input,display_name.replaceAll('_',' '))
    grid.append(row)
  }
  box.append(grid)
  update()
}
let discovery,revision=0
function choosePair() {
  const custom=$('symmetry').value==='custom'
  $('customPair').hidden=!custom
  $('symmetric').disabled=!$('symmetry').value
}
function symmetry(pair=$('symmetry').value) {
  const version=++revision
  clearTimeout(discovery)
  $('generate').disabled=true
  $('discovery').textContent='Checking symmetries…'
  discovery=setTimeout(async()=>{
    try {
      const text=await query(3,$('source').value)
      if (version!==revision) return
      const lines=text.split('\n').filter(Boolean)
      const options=lines.filter(x=>!x.startsWith('#'))
      const select=$('symmetry')
      select.replaceChildren(new Option('None',''))
      for (const value of options) {
        const names=value.split(','), pairs=[]
        for (let i=0;i<names.length;i+=2) pairs.push(names[i]+' ↔ '+names[i+1])
        select.add(new Option(pairs.join(' and '),value))
      }
      select.add(new Option('Custom…','custom'))
      select.value=options.includes(pair)||pair==='custom'||!pair?pair:options.includes('B,C')?'B,C':''
      const limit_msg = lines.find(x=>x.startsWith('#'));
      if(limit_msg == undefined){
        $('discovery').textContent=options.length+' symmetries found'
      }else{
        $('discovery').textContent=limit_msg.substring(1)
      }
      choosePair()
    } catch(e) {
      if (version===revision) $('discovery').textContent=e.message
    } finally {
      if (version===revision) $('generate').disabled=false
    }
  },250)
}
function persist() {
  saved.noMarkers=($('noMarkers').checked)
  for (const id of [...settings,'symmetry']) saved[id]=$(id).type==='checkbox'?$(id).checked:$(id).value
  for (const id of ['tools','kinds','special','relations']) if (checks(id).length) saved[id]=selected(id)
  try { localStorage.setItem(key,JSON.stringify(saved)) } catch {}
}
choices('kinds',kinds,display_kinds,'kindCount')
choices('relations',kinds,display_kinds)
choices('special',markers,markers)
const none=$('noMarkers')
none.checked = (saved.noMarkers===true)
none.addEventListener('change', (event) => {
  refresh()
})
for (const id of settings) if (saved[id]!==undefined)
  $(id)[$(id).type==='checkbox'?'checked':'value']=saved[id]
$('source').oninput=()=>symmetry()
$('symmetry').onchange=choosePair
$('config').oninput=persist
$('config').onchange=persist
$('sample').onclick=()=>{
  $('source').value=initial+'\nm = line(A, M)'
  symmetry('B,C')
  persist()
}
$('home').onclick=$('new').onclick=()=>{
  if (!$('running').hidden) $('stop').click()
  page('setup')
}
$('stop').onclick=()=>{
  worker.terminate()
  pending.clear()
  page('setup')
  boot()
}
saved.rules ??= {}
for (const [name,id] of [['rules','proofRules'],['simplifications','rewrites']]) {
  const clear=el('button')
  clear.type='button'
  clear.className='plain'
  $(id).parentElement.after(clear)
  const refresh=()=>{
    const files=saved.rules[name]||[]
    clear.hidden=!files.length
    clear.textContent='Clear '+files.map(item=>item.name).join(', ')
  }
  clear.onclick=()=>{
    delete saved.rules[name]
    $(id).value=''
    refresh()
    persist()
  }
  $(id).onchange=async()=>{
    const list=[...$(id).files].sort((a,b)=>a.name.localeCompare(b.name))
    if (!list.length) return
    $('generate').disabled=true
    try {
      saved.rules[name]=await Promise.all(list.map(async file=>({name:file.name,text:await file.text()})))
      refresh()
      persist()
    } catch(e) { error(e.message) }
    finally { $('generate').disabled=false }
  }
  refresh()
}
$('config').onsubmit=async e=>{
  e.preventDefault()
  if (Number($('depth').value)<=0) return error('Depth penalty must be positive.')
  const options={
    trials:$('trials').value,points:$('points').value,
    symmetry:$('symmetry').value==='custom'?$('customPair').value.trim():$('symmetry').value,symmetric_only:Boolean($('symmetry').value && $('symmetric').checked),
    seed:$('seed').value || String(crypto.getRandomValues(new Uint32Array(1))[0]),
    depth_penalty:$('depth').value,scope:$('scope').value,bound:$('bound').value,
    show_easy:$('easy').checked, minimum_bash_score:$('minimum').value,
    tangencies:$('tangencies').value,mixed_circles:$('mixedCircles').value,
    disable:selected('tools',false).join(','),disable_coincidences:selected('kinds',false).join(',')
  }
  if ($('filterA').checked) options.filter_generalizations_a=true
  if ($('filterB').checked) options.filter_generalizations_b=true
  if ($('symmetry').value==='custom' && !options.symmetry) return error('Enter a symmetry pair.')
  const header=Object.entries(options).filter(([,v])=>v!=='').map(([k,v])=>k+'='+v).join('\n')+'\n'
  const source=$('source').value
  persist()
  page('running')
  $('progress').removeAttribute('value')
  $('status').textContent='Preparing the generator…'
  const start=Date.now()
  $('timer').textContent=''
  timer=setInterval(()=>$('timer').textContent=Math.floor((Date.now()-start)/1000)+' seconds elapsed',500)
  try {
    const files={}
    for (const [key,items] of Object.entries(saved.rules || {}))
      if (items.length) files[key]=items.map(item=>item.text)
    openReport({version:1,text:await query(0,header+'\f'+source,files),
                input:header+source,options,labels:{},positions:{}})
  } catch(e) { page('setup');error(e.message) }
}

$('import').onclick=()=>$('file').click()
$('file').onchange=async()=>{
  try { openReport(JSON.parse(await $('file').files[0].text())) }
  catch(e) { error('Could not read this report. '+e.message) }
  $('file').value=''
}
$('save').onclick=()=>{
  const a=el('a')
  a.href=URL.createObjectURL(new Blob([JSON.stringify(report)],{type:'application/json'}))
  a.download='geo-writer-'+report.options.seed+'.json'
  a.click()
  setTimeout(()=>URL.revokeObjectURL(a.href),1000)
}
function openReport(data) {
  if (data.version!==1 || typeof data.options?.seed!=='string') throw Error('Unsupported report format')
  const parsed=readGraph(data.text)
  data.manual ??= {}
  for (const set of [...Object.values(data.labels),...Object.values(data.manual)])
    if (!set || Object.values(set).some(x=>typeof x!=='string')) throw Error('Invalid labels')
  for (const points of Object.values(data.positions))
    if (!Array.isArray(points)||points.length!==parsed.variables.length||points.some(p=>!Array.isArray(p)||p.length!==2||!p.every(Number.isFinite)))
      throw Error('Invalid diagram')
  graph=parsed
  report=data
  current=null
  page('results')
  $('meta').textContent='Seed '+data.options.seed+' · '+data.options.trials+' trials' + ' · ' + data.options.points + ' points per trial'
  filter(data.selected)
}

function filter(preferred) {
  const sort=$('sort').value
  const types=selected('relations'), special=selected('special')
  if (none.checked) special.push('None')
  const values=Object.fromEntries(fields.map(id=>[id,$(id).value]))
  visible=graph.groups.map(g=>matchingForm(g,values,types,special)).filter(Boolean)
  if (sort!=='default') visible.sort((a,b)=>sort==='bash' ? b.bash-a.bash:sort==='points'?a.points-b.points:a.unused.length-b.unused.length)
  const count=Object.values(values).filter(Boolean).length+types.length+special.length
  $('filters-text').textContent='Filters'+(count?' ('+count+')':'')
  $('total').textContent=visible.length+' theorem'+(visible.length===1?'':'s')
  $('list').replaceChildren()
  $('detail').hidden=!visible.length
  $('prev').disabled=$('next').disabled=true
  $('position').textContent=''
  if (!visible.length) {
    $('list').textContent=graph.groups.length?'No matches. Change the filters.':'No theorems found. Try more trials or include proved groups.'
    return
  }
  for (const g of visible) {
    const b=el('button')
    b.onclick=()=>select(g)
    const title=el('p',g.value)
    if (report.labels[g.index]) appendFormula(title,g.value,graph,i=>report.labels[g.index][i]||graph.objects[i].name)
    b.append(el('small','#'+(g.index+1)
      +' · '+g.kind
      +' · '+g.points+' points'
      +' · bash '+g.bash
    ),title)
    if(g.unused.length>0){
      b.append(el('small','unused: '+g.unused.join(', ')))
    }
    if (g.generalizations.length == 1) {
      b.append(el('small','1 Generalization'))
    }
    if (g.generalizations.length > 1) {
      b.append(el('small',g.generalizations.length + ' Generalizations'))
    }
    $('list').append(b);
  }
  select(visible.find(g=>g.index===preferred)||visible[0])
}
function refresh() {
  persist()
  filter(current?.index)
}
$('filters').oninput=refresh
$('sort').onchange=refresh
$('clearFilters').onclick=()=>{
  none.checked = false;
  for (const id of fields) $(id).value=''
  for (const id of ['special','relations']) checks(id).forEach(x=>x.checked=false)
  refresh()
}
function select(group) {
  current=group
  report.selected=group.index
  labels=report.labels[group.index]??={}
  const i=visible.indexOf(group)
  $('position').textContent=(i+1)+' / '+visible.length
  $('prev').disabled=!i
  $('next').disabled=i===visible.length-1
  $('prev').onclick=()=>select(visible[i-1])
  $('next').onclick=()=>select(visible[i+1])
  $('list').querySelector('.active')?.classList.remove('active')
  const b=$('list').children[i]
  b.classList.add('active')
  $('list').scrollTop=b.offsetTop-$('list').clientHeight/3
  $('alternatives').open=false
  $('alternatives').hidden=!group.alts.length
  $('altCount').textContent='Equivalent statements ('+group.alts.length+')'
  $('generalizations').open=false
  $('rename').open=false
  show(group)
}
// A manual map exists while automatic naming is enabled for this group.
// Keep edits in it so Undo removes only our suggestions, even after import.
function suggest() {
  const manual=report.manual[current.index]
  const primary=autoLabels(graph,active,report.options.symmetry,manual)
  const extra=[current,...current.alts].flatMap(form=>form.kind
    ? form.context.concat(form.generalizations.flatMap(item=>item.extra || [])) : [])
  const deps=[...new Set([...extra,...[current,...current.alts].flatMap(s=>s.deps)])].sort((a,b)=>a-b)
  labels=report.labels[current.index]=deps.length>active.deps.length
    ? autoLabels(graph,{deps},report.options.symmetry,primary) : primary
}
function refreshNames() {
  $('undoRename').hidden=!report.manual[current.index]
  $('names').querySelectorAll('input').forEach((input,k)=>{
    if (input!==document.activeElement) input.value=label(active.deps[k])
  })
  render()
  board.redraw()
}
$('autoRename').onclick=()=>{
  report.manual[current.index]??={...labels}
  suggest()
  refreshNames()
}
$('undoRename').onclick=()=>{
  labels=report.labels[current.index]=report.manual[current.index]
  delete report.manual[current.index]
  refreshNames()
}

$('copyConstruction').onclick=()=>copy($('copyConstruction'),constructionText(constructionRows(graph,active),label))
$('copyProblem').onclick=()=>copy($('copyProblem'),problemSource())
const problemSource=()=>problemText(graph,active,label,report.manual[current.index]||labels)
async function copy(button,text) {
  let copied=false
  try {
    await navigator.clipboard.writeText(text)
    copied=true
  } catch {
    // Non-secure hosts may still support copying a selected text area.
    const field=el('textarea')
    field.value=text
    field.style.position='fixed'
    field.style.top='0'
    document.body.append(field)
    field.select()
    try { copied=document.execCommand('copy') } catch {}
    field.remove()
    button.focus()
  }
  button.innerHTML=copied?'Copied!':'Copy failed'
  clearTimeout(button.copyTimer)
  button.copyTimer=setTimeout(()=>button.innerHTML=button.id==='copyProblem'?'Copy LaTeX':'<span class="material-symbols-outlined">content_copy</span>',1800)
}

function showTags(group) {
  $('tags').replaceChildren(...[group.points+' points','Bash score: '+group.bash,...group.tags.filter(x=>x!=='unused')].map(x=>el('small',x)))
  if(group.generalizations.length > 1){
    $('tags').appendChild(el('small', group.generalizations.length + ' generalizations'))
  }
  if(group.generalizations.length == 1){
     $('tags').appendChild(el('small', '1 generalization'))
  }
  if (group.unused.length) $('tags').append(el('small','Unused: '+group.unused.join(', ')))
  for (const j of group.common||[]) {
    const target=visible.find(g=>g.index===j)
    if (!target || target===current) continue
    const button=el('button','Same tangent #'+(j+1))
    button.onclick=()=>select(target)
    $('tags').append(button)
  }
  // Related tangencies remain accessible even with no extra incidences.
  const related=new Set(group.curves.filter(c=>c.type==='circle').flatMap(c=>c.related))
  for (const j of related) {
    const target=visible.find(g=>g.index===j)
    if (!target || target===current) continue
    const button=el('button','Related tangency #'+(j+1))
    button.onclick=()=>select(target)
    $('tags').append(button)
  }
  $('generalizationCount').textContent='Generalizations ('+group.generalizations.length+')'
}

function show(statement) {
  $('undoRename').hidden=!report.manual[current.index]
  active=statement
  showTags(active.kind?active:current)
  $('names').replaceChildren()
  for (const i of active.deps) {
    const o = graph.objects[i]
    const row=el('label',o.name), input=el('input')
    if(o.op != "given") row.title = o.op+'('+o.args.map(j=>graph.objects[j].name).join(', ')+')'
    input.value=label(i)
    input.maxLength=40
    input.oninput=()=>{
      const manual=report.manual[current.index]
      const edits=manual||labels
      if (input.value.trim()) edits[i]=input.value.trim()
      else delete edits[i]
      if (manual) suggest()
      refreshNames()
    }
    row.append(input)
    $('names').append(row)
  }
  render()
  board.load(graph,active,report.positions,current.index,label)
}
let mathQueue=Promise.resolve(), mathRevision=0
function renderProblem() {
  const node=$('problem'), version=++mathRevision
  window.MathJax?.typesetClear?.([node])
  node.textContent=problemSource()
  mathQueue=mathQueue.then(async()=>{
    if (version===mathRevision) await window.MathJax?.typesetPromise?.([node])
  }).catch(console.error)
}

function render() {
  renderProblem()
  const formula=(node,str)=>appendFormula(node,str,graph,label)
  formula($('claim'),active.value)
  formula($('list').children[visible.indexOf(current)].children[1],current.value)
  function definition(parts) {
    const row=el('div')
    row.classList.add('definitions')
    appendParts(row,parts,label)
    return row
  }
  const rows=constructionRows(graph,active)
  appendParts($('goal'),rows.pop(),label)
  $('definitions').replaceChildren(...rows.map(definition))
  const incidences=active.incidences || []
  $('incidences').hidden=!incidences.length
  const list=$('curveList')
  list.replaceChildren()
  for (const c of incidences) {
    const row=el('div'), title=el('h3')
    const name=el('span')
    if (graph.ids.has(c.name)) {
      title.append(c.type==='circle'?'Circle ':'Line ')
      appendParts(name,[graph.ids.get(c.name)],label)
    } else formula(name,c.name.replace(/^line\(/,'Line('))
    title.append(name)
    row.append(title)
    for (const key of ['known','sampled']) if (c[key].length) {
      const points=el('div')
      appendParts(points,c[key].flatMap((i,k)=>[k?', ':key==='known'?'Proven: ':'Not proven: ',i]),label)
      row.append(points)
    }
    list.append(row)
  }
  if (active.context?.length) list.append(el('h3','Additional definitions'),
    ...active.context.map(i=>definition(definitionParts(graph.objects[i]))))
  $('generalizations').hidden=!active.generalizations?.length
  $('replacements').replaceChildren()
  for (const {type,replacement,extra} of active.generalizations||[]) {
    const row=el('div'),code=el('code')
    formula(code,replacement)
    row.append('Type '+type+': ',code)
    if (extra) row.append(...extra.map(i=>definition(definitionParts(graph.objects[i]))))
    $('replacements').append(row)
  }
  $('equivs').replaceChildren()
  for (const alt of [current,...current.alts]) {
    const b=el('button')
    formula(b,alt.value)
    b.disabled=active===alt
    b.onclick=()=>show(alt)
    $('equivs').append(b)
  }
}
$('contacts').onchange=$('helpers').onchange=()=>{persist();board.redraw()}
boot()
