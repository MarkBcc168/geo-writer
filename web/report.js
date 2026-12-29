// Report text is kept separate from canonical IDs and user-defined labels.
export const kinds = ['collinear','cyclic','parallel','perpendicular','equal','angle','tangent_line','tangent_circle']
export const display_kinds = ['collinear points', 'cyclic quadrilaterals', 'parallel lines', 'perpendicular lines', 'equal lengths', 'equal angles', 'line–circle tangencies', 'circle–circle tangencies']
export const markers = ['parallelogram','isosceles trapezoid','90 degrees','two right angles']

// Object names can be nested inside a proposed point definition.
const operands = value=>value.matchAll(/(?:^|(?<=[(,])\s*)([^(),\s]+)(?=[,)]| = point\()/g)

export function readGraph(text) {
  if (typeof text !== 'string') throw Error('Expected a Geo Writer report')
  const [header,...lines] = text.trimEnd().split('\n')
  const roots = {general:1,triangle:3,triangle_side:4,quadrilateral:4,cyclic_quadrilateral:4}[header]
  if (!Number.isInteger(roots)) throw Error('Invalid base configuration')
  const objects = [], ids = new Map(), groups = []
  const end = lines.indexOf('')
  // Empty reports have no separator after trimming the final newline.
  for (const line of lines.slice(0,end<0 ? lines.length : end)) {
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
  function dependencies(args) {
    const deps = new Set(args)
    for (const i of deps) for (const j of objects[i].args) deps.add(j)
    return [...deps].sort((a,b)=>a-b)
  }
  function statementTerms(value,terms) {
    return {value,terms,deps:dependencies(terms.flatMap(t=>t.args))}
  }
  for (const line of lines.slice(end<0 ? lines.length : end+1)) {
    if (line.startsWith('  equivalent: ')) {
      groups.at(-1).alts.push(statement(line.slice(14)))
      continue
    }
    const [claim] = line.split(' [')
    const kind = claim.startsWith('(') ? (claim.includes(' perp ')?'perpendicular':'parallel')
      : claim.startsWith('length')?'equal':claim.split('(')[0]
    const tags = [], generalizations = []
    for (const [,tag] of line.matchAll(/\[([^\]]+)\]/g)) {
      const match=/^generalization ([AB]): (.+)$/.exec(tag)
      if (match) generalizations.push({type:match[1],replacement:match[2]})
      else tags.push(tag)
    }
    const unused = line.match(/ unused\((.*?)\)/)?.[1].split(', ') || []
    if (unused.length) tags.push('unused')
    const points = Number(line.match(/num_points\((\d+)\)/)?.[1])
    const bash = Number(line.match(/ bash\((\d+)\)/)?.[1])
    if (!kinds.includes(kind) || !points || !Number.isFinite(bash)) throw Error('Invalid report metrics')
    const primary=statement(claim)
    // A later independent anchor may be outside the original construction.
    // Show its definition with the suggestion, preserving the original diagram.
    for (const item of generalizations) {
      const idsUsed=[...operands(item.replacement)].map(m=>ids.get(m[1])).filter(i=>i!==undefined)
      const extra=dependencies(idsUsed).filter(i=>!primary.deps.includes(i))
      if (extra.length) item.extra=extra
    }
    groups.push({...primary,kind,tags,generalizations,unused,points,bash,alts:[],index:groups.length})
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
  return {header,roots,objects,ids,groups,variables}
}

export function labelParts(name) {
  const m = /^(.+?)_(?:\{([^{}]+)\}|([^{}]+))$/.exec(name)
  return m ? [m[1],m[2]||m[3]] : [name]
}

export function appendFormula(node,value,graph,label) {
  node.replaceChildren()
  let offset = 0
  for (const match of operands(value)) {
    const id = graph.ids.get(match[1])
    if (id===undefined) continue
    const start = match.index + match[0].length-match[1].length
    const [base,index] = labelParts(label(id))
    node.append(value.slice(offset,start),base)
    if (index) {
      const sub = document.createElement('sub')
      sub.textContent = index
      node.append(sub)
    }
    offset = start+match[1].length
  }
  node.append(value.slice(offset))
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
