// Report text is kept separate from canonical IDs and user-defined labels.
export const kinds = ['collinear','cyclic','parallel','perpendicular','equal','angle','tangent_line','tangent_circle']
export const display_kinds = ['collinear points', 'cyclic quadrilaterals', 'parallel lines', 'perpendicular lines', 'equal lengths', 'equal angles', 'line–circle tangencies', 'circle–circle tangencies']
export const markers = ['parallelogram','isosceles trapezoid','90 degrees','two right angles']

// Object names can be nested inside a proposed point definition.
const operands = value=>value.matchAll(/(?:^|(?<=[(,])\s*)([^(),\s]+)(?=[,)]| = (?:point|circle_through|circle_centered|line_through|line_parallel|line_perpendicular)\()/g)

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
  function dependencies(args) {
    const deps = new Set(args)
    for (const i of deps) for (const j of objects[i].args) deps.add(j)
    return [...deps].sort((a,b)=>a-b)
  }
  function statementTerms(value,terms) {
    return {value,terms,deps:dependencies(terms.flatMap(t=>t.args))}
  }
  let owner
  for (let line of lines.slice(end<0 ? lines.length : end+1)) {
    if (line.startsWith('  curve: ')) {
      const match=/^  curve: (circle|line) #(\d+) (line\([^()]+\)|\S+)(?: known\(([^()]+)\))?(?: sampled\(([^()]+)\))?$/.exec(line)
      const group=owner
      if (!match || !group) throw Error('Invalid curve annotation')
      const [,type,id,name,known,sampled]=match
      const points=list=>list?list.split(', ').map(p=>{
        const i=ids.get(p)
        if (objects[i]?.type!=='P') throw Error('Unknown curve point')
        return i
      }):[]
      const curve={type,id,name,known:points(known),sampled:points(sampled)}
      group.curves.push(curve)
      continue
    }
    const alternative=line.startsWith('  equivalent: ')
    if (alternative) {
      if (!groups.length) throw Error('Missing primary statement')
      line=line.slice(14)
      // Older alternatives and ordinary angle equivalents are bare claims.
      if (!line.includes(' [')) {
        groups.at(-1).alts.push(statement(line))
        continue
      }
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
    owner={...primary,kind,tags,generalizations,unused,points,bash,curves:[],context:[],
      index:alternative?groups.length-1:groups.length}
    if (alternative) groups.at(-1).alts.push(owner)
    else {
      owner.alts=[]
      groups.push(owner)
    }
  }
  // A mixed family can use several curves. Keep links between distinct
  // families, and attach incidence and proof metadata to each formulation.
  const forms=groups.flatMap(g=>[g,...g.alts.filter(a=>a.kind)])
  const related=new Map()
  for (const form of forms) {
    // Retain IDs for related-result links, including on saved reports.
    // Only display a curve if it has a member beyond its definition.
    form.incidences=form.curves.filter(c=>{
      const anchors=objects[ids.get(c.name)]?.args ??
        [...operands(c.name)].map(m=>ids.get(m[1]))
      return [...c.known,...c.sampled].some(i=>!anchors.includes(i))
    })
    if (form.incidences.length) {
      const points=form.incidences.flatMap(c=>[...c.known,...c.sampled])
      form.context=dependencies(points).filter(i=>!form.deps.includes(i))
    }
    const keys=form.curves.map(c=>c.type+c.id)
    if (!keys.length && form.kind==='tangent_line') keys.push('legacy'+form.terms[0].args[0])
    for (const key of keys) {
      if (!related.has(key)) related.set(key,new Set())
      related.get(key).add(form.index)
    }
  }
  for (const form of forms) {
    for (const c of form.curves) c.related=[...related.get(c.type+c.id)]
    if (form.kind==='tangent_line') {
      const indices=form.curves.find(c=>c.type==='line')?.related ??
        [...(related.get('legacy'+form.terms[0].args[0])||[])]
      if (indices.length>1) {
        form.common=indices
        form.tags.push('common tangent')
      }
    }
  }
  const variables=objects.filter(o=>o.op==='given'||o.op==='point')
  variables.forEach((o,slot)=>o.slot=slot)
  return {header,roots,objects,ids,groups,variables,pairs}
}

// A nested array represents a subscript. Parse braces once and keep
// unfinished edits literal. The depth limit bounds work on imported labels.
export function labelParts(name) {
  const parts=[], stack=[parts]
  let start=0
  for (let i=1;i<name.length;i++) {
    const row=stack.at(-1)
    if (name[i]==='}' && stack.length>1) {
      if (start<i) row.push(name.slice(start,i))
      stack.pop()
      start=i+1
    } else if (name[i]==='_' && /[\p{L}\d'*’}]/u.test(name[i-1])) {
      if (name[i+1]==='{') {
        if (stack.length>=16) return [name]
        if (start<i) row.push(name.slice(start,i))
        row.push([])
        stack.push(row.at(-1))
        start=i+2
        i++
      } else {
        const index=/^(\d+|\p{L})/u.exec(name.slice(i+1))?.[0]
        if (!index) continue
        row.push(name.slice(start,i),[index])
        i+=index.length
        start=i+1
      }
    }
  }
  if (stack.length!==1) return [name]
  if (start<name.length) parts.push(name.slice(start))
  return parts
}

export function appendLabel(node,name,svg=false) {
  function append(parent,parts) {
    for (const part of parts) {
      if (typeof part==='string') { parent.append(part); continue }
      const sub=svg ? document.createElementNS(node.namespaceURI,'tspan') : document.createElement('sub')
      if (svg) {
        sub.setAttribute('baseline-shift','sub')
        sub.setAttribute('font-size','75%')
      }
      append(sub,part)
      parent.append(sub)
    }
  }
  append(node,labelParts(name))
}

// Keep literal text and numeric object IDs separate until the final render.
// This also avoids parsing commas and parentheses in a renamed circle twice.
function formulaParts(value,graph) {
  const parts=[]
  let offset=0
  for (const match of operands(value)) {
    const id=graph.ids.get(match[1])
    if (id===undefined) continue
    const start=match.index+match[0].length-match[1].length
    parts.push(value.slice(offset,start),id)
    offset=start+match[1].length
  }
  return [...parts,value.slice(offset)]
}

const call=(op,args)=>[op+'(', ...args.flatMap((i,k)=>k?[', ',i]:[i]), ')']

export function definitionParts({id,op,args}) {
  return [id,' = ',...call(op==='given'?'point':op,args)]
}

export function constructionRows(graph,statement) {
  const rows=[], general=graph.header==='general'
  const given=statement.deps.filter(i=>i<graph.roots)
  if (!general && given.length)
    rows.push(call(given.length===graph.roots?graph.header:'given',given))
  for (const i of statement.deps) {
    const {op}=graph.objects[i]
    if (op==='given' && !general) continue
    rows.push(definitionParts(graph.objects[i]))
  }
  rows.push(['Goal: ',...formulaParts(statement.value,graph)])
  return rows
}

export function constructionText(rows,label) {
  return rows.map(row=>row.map(p=>typeof p==='number'?label(p):p).join('')).join('\n')
}

export function appendParts(node,parts,label,replace=true) {
  if(replace) node.replaceChildren()
  for (const part of parts) {
    if (typeof part==='string') { node.append(part); continue }
    appendLabel(node,label(part))
  }
}

export function appendFormula(node,value,graph,label,replace=true) {
  appendParts(node,formulaParts(value,graph),label,replace)
}

export function matches(group,f,types,special) {
  const {tags,unused,kind,bash,points,generalizations}=group
  if (types.length && !types.includes(kind)) return false
  if (f.symFilter && !tags.includes(f.symFilter)) return false
  if (f.genFilter && (f.genFilter==='yes')!==(generalizations.length>0)) return false
  if (f.unusedFilter && (f.unusedFilter==='yes')!==Boolean(unused.length)) return false
  if (f.proofFilter && (f.proofFilter==='yes')!==tags.includes('proved')) return false
  if ((f.bashMin && bash<Number(f.bashMin)) || (f.bashMax && bash>Number(f.bashMax)) ||
      (f.pointsMin && points<Number(f.pointsMin)) || (f.pointsMax && points>Number(f.pointsMax))) return false
  if (!special.length) return true
  const shapes=markers.filter(tag=>tags.includes(tag))
  return shapes.length ? shapes.some(tag=>special.includes(tag)) : special.includes('None')
}

// Match the whole filter against one formulation, keeping one row per
// family. Reorder the view without modifying the saved representative.
export function matchingForm(group,filters,types,special) {
  if (matches(group,filters,types,special)) return group
  const match=group.alts.find(a=>a.kind && matches(a,filters,types,special))
  if (match) return {...match,alts:[group,...group.alts.filter(a=>a!==match)]}
}
