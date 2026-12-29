// Report text is kept separate from canonical IDs and user-defined labels.
export const kinds = ['collinear','cyclic','parallel','perpendicular','equal','angle','tangent_line','tangent_circle']
export const display_kinds = ['collinear points', 'cyclic quadrilaterals', 'parallel lines', 'perpendicular lines', 'equal lengths', 'equal angles', 'line–circle tangencies', 'circle–circle tangencies']
export const markers = ['parallelogram','isosceles trapezoid','90 degrees','two right angles']

export function readGraph(text) {
  if (typeof text !== 'string') throw Error('Expected a Geo Writer report')
  const [header,...lines] = text.trimEnd().split('\n')
  const roots = {general:1,triangle:3,triangle_side:4,quadrilateral:4,cyclic_quadrilateral:4}[header]
  if (!Number.isInteger(roots)) throw Error('Invalid base configuration')
  const pairs = new Map(), objects = [], ids = new Map(), groups = []
  const end = lines.indexOf('')
  // Empty reports have no separator after trimming the final newline.
  for (const line of lines.slice(0,end<0 ? lines.length : end)) {
    if (/^@pair \d+ \d+$/.test(line)) {
      const [,i,j]=line.split(' ').map(Number)
      if (i>=j || pairs.has(i) || pairs.has(j)) throw Error('Invalid symmetry pair')
      pairs.set(i,j).set(j,i)
      continue
    }
    const [name,op,type,...parents] = line.split(' ')
    const args = parents.map(Number), id = objects.length
    if (!name || !op || !/^[PLC]$/.test(type) || ids.has(name) ||
        (id<roots)!==(op==='given') || args.some(x=>!Number.isInteger(x)||x<0||x>=id))
      throw Error('Invalid construction graph')
    if (op==='point' && (type!=='P' || args.length>1 || (args.length && objects[args[0]].type==='P')))
      throw Error('Invalid variable')
    objects.push({name,op,type,args,id})
    ids.set(name,id)
  }
  if (objects.length<roots) throw Error('Missing base points')
  for (const i of pairs.keys()) if (objects[i]?.type!=='P') throw Error('Invalid symmetry point')
  function statement(value) {
    if (value.startsWith('tangent_')) {
      const match=/^(tangent_line|tangent_circle)\(([^(), ]+), ([^(), ]+)\)$/.exec(value)
      if (!match) throw Error('Invalid tangency')
      const [,op,a,b]=match, args=[ids.get(a),ids.get(b)]
      if (a===b || objects[args[0]]?.type!==(op==='tangent_line'?'L':'C') || objects[args[1]]?.type!=='C')
        throw Error('Invalid tangency objects')
      return statementTerms(value,[{op,args}])
    }
    const terms = [...value.matchAll(/(angle|line|length|cyclic|collinear)\(([^)]+)\)/g)].map(m=>{
      const args = m[2].split(', ').map(name=>ids.get(name))
      if (args.some(i=>objects[i]?.type!=='P') || args.length<(m[1]==='angle'?3:2))
        throw Error('Invalid theorem points')
      return {op:m[1],args}
    })
    if (!terms.length) throw Error('Invalid theorem')
    return statementTerms(value,terms)
  }
  function statementTerms(value,terms) {
    const deps = new Set(terms.flatMap(t=>t.args))
    for (const i of deps) for (const j of objects[i].args) deps.add(j)
    return {value,terms,deps:[...deps].sort((a,b)=>a-b)}
  }
  for (const line of lines.slice(end<0 ? lines.length : end+1)) {
    if (line.startsWith('  equivalent: ')) {
      groups.at(-1).alts.push(statement(line.slice(14)))
      continue
    }
    const [claim] = line.split(' [')
    const kind = claim.startsWith('(') ? (claim.includes(' perp ')?'perpendicular':'parallel')
      : claim.startsWith('length')?'equal':claim.split('(')[0]
    const tags = [...line.matchAll(/\[([^\]]+)\]/g)].map(m=>m[1])
    const unused = line.match(/ unused\((.*?)\)/)?.[1].split(', ') || []
    if (unused.length) tags.push('unused')
    const points = Number(line.match(/num_points\((\d+)\)/)?.[1])
    const bash = Number(line.match(/ bash\((\d+)\)/)?.[1])
    if (!kinds.includes(kind) || !points || !Number.isFinite(bash)) throw Error('Invalid report metrics')
    groups.push({...statement(claim),kind,tags,unused,points,bash,alts:[],index:groups.length})
  }
  // Keep separate proof scopes for the circles sharing a tangent.
  const byLine=new Map()
  for (const group of groups) if (group.kind==='tangent_line') {
    const [l]=group.terms[0].args
    if (!byLine.has(l)) byLine.set(l,[])
    byLine.get(l).push(group.index)
  }
  for (const indices of byLine.values()) if (indices.length>1) for (const i of indices) {
    groups[i].common=indices
    groups[i].tags.push('common tangent')
  }
  const variables=objects.filter(o=>o.op==='given'||o.op==='point')
  variables.forEach((o,slot)=>o.slot=slot)
  return {header,roots,objects,ids,groups,variables,pairs}
}

export function labelParts(name) {
  const m = /^(.+?)_(?:\{([^{}]+)\}|([^{}]+))$/.exec(name)
  return m ? [m[1],m[2]||m[3]] : [name]
}

// Keep literal text and numeric object IDs separate until the final render.
// This also avoids parsing commas and parentheses in a renamed circle twice.
function formulaParts(value,graph) {
  const parts=[]
  let offset=0
  for (const match of value.matchAll(/(?<=[(,])\s*([^(),\s]+)(?=[,)])/g)) {
    const id=graph.ids.get(match[1])
    if (id===undefined) continue
    const start=match.index+match[0].length-match[1].length
    parts.push(value.slice(offset,start),id)
    offset=start+match[1].length
  }
  return [...parts,value.slice(offset)]
}

export function constructionRows(graph,statement) {
  const rows=[], general=graph.header==='general'
  const given=statement.deps.filter(i=>i<graph.roots)
  const call=(op,args)=>[op+'(', ...args.flatMap((i,k)=>k?[', ',i]:[i]), ')']
  if (!general && given.length)
    rows.push(call(given.length===graph.roots?graph.header:'given',given))
  for (const i of statement.deps) {
    const {op,args}=graph.objects[i]
    if (op==='given' && !general) continue
    rows.push([i,' = ',...call(op==='given'?'point':op,args)])
  }
  rows.push(['Goal: ',...formulaParts(statement.value,graph)])
  return rows
}

export function constructionText(rows,label) {
  return rows.map(row=>row.map(p=>typeof p==='number'?label(p):p).join('')).join('\n')
}

export function appendParts(node,parts,label) {
  node.replaceChildren()
  for (const part of parts) {
    if (typeof part==='string') { node.append(part); continue }
    const name=label(part)
    let offset=0
    for (const m of name.matchAll(/(?<=[\p{L}\d'*’}])_(?:\{([^{}]+)\}|(\d+|\p{L}))/gu)) {
      const sub=document.createElement('sub')
      sub.textContent=m[1]||m[2]
      node.append(name.slice(offset,m.index),sub)
      offset=m.index+m[0].length
    }
    node.append(name.slice(offset))
  }
}

export function appendFormula(node,value,graph,label) {
  appendParts(node,formulaParts(value,graph),label)
}

export function matches(group,f,types,special) {
  const {tags,unused,kind,bash,points}=group
  if (types.length && !types.includes(kind)) return false
  if (f.symFilter && !tags.includes(f.symFilter)) return false
  if (f.unusedFilter && (f.unusedFilter==='yes')!==Boolean(unused.length)) return false
  if (f.proofFilter && (f.proofFilter==='yes')!==tags.includes('proved')) return false
  if ((f.bashMin && bash<Number(f.bashMin)) || (f.bashMax && bash>Number(f.bashMax)) ||
      (f.pointsMin && points<Number(f.pointsMin)) || (f.pointsMax && points>Number(f.pointsMax))) return false
  if (!special.length) return true
  const shapes=markers.filter(tag=>tags.includes(tag))
  return shapes.length ? shapes.some(tag=>special.includes(tag)) : special.includes('None')
}
