// Older reports lack the generator's twin IDs. Match only constructions
// whose operands are known images, respecting each operation's symmetries.
function partners(graph, deps, symmetry) {
  if (graph.pairs.size) return graph.pairs
  const image=new Map(), byKey=new Map()
  const names=String(symmetry || '').match(/[^(),\s]+/g) || []
  for (let i=1;i<names.length;i+=2) {
    const a=graph.ids.get(names[i-1]), b=graph.ids.get(names[i])
    if (a!==undefined && b!==undefined) image.set(a,b).set(b,a)
  }
  function key(op,args) {
    const a=args.slice()
    if (['line','midpoint','perpendicular_bisector','diameter','intersect','circumcenter',
         'orthocenter','incenter','circumcircle','incircle'].includes(op)) a.sort()
    if (op==='excenter' && a[1]>a[2]) [a[1],a[2]]=[a[2],a[1]]
    if (op==='circle_circle' && a[0]>a[1]) [a[0],a[1]]=[a[1],a[0]]
    if (['angle_bisector','external_bisector','parallelogram','arc_midpoint',
         'opposite_arc_midpoint'].includes(op) && a[0]>a[2]) a.reverse()
    return op+':'+a.join(',')
  }
  const objects=deps.map(i=>graph.objects[i])
  for (const {id,op,args} of objects) byKey.set(key(op,args),id)
  for (const {id,op,args} of objects) {
    if (image.has(id)) continue
    if (op==='given'||op==='point') image.set(id,id)
    else if (args.every(j=>image.has(j))) {
      const other=byKey.get(key(op,args.map(j=>image.get(j))))
      if (other!==undefined) image.set(id,other)
    }
  }
  return image
}

const special=new Map(Object.entries({
  circumcenter:'O', orthocenter:'H', incenter:'I', excenter:'I',
  midpoint:'M', arc_midpoint:'N', opposite_arc_midpoint:'M'
}))
const reflected=new Map(Object.entries({
  reflect_point:0, reflect_line:0, parallelogram:1, trapezoid:2, antipode:1
}))
const pairNames=['PQ','XY','KL','RS','UV']
// P_B and M_{12} contribute B and 12. If that name is already
// occupied, keep a flattened version of the distinguishing point.
function shortIndex(name) {
  if (!name.includes('_')) return name
  const tail=name.slice(name.lastIndexOf('_')+1).replace(/[{}]/g,'').split(',').at(-1)
  return /^(?:\p{L}['’*]*|\d+)$/u.test(tail) ? tail : name.replace(/[_{}]/g,'')
}

// Extend an already indexed base without producing a double subscript.
function indexed(base,index) {
  const split=base.indexOf('_')
  if (split>0 && !base.startsWith('(')) {
    const old=base.slice(split+1).replace(/^\{(.*)\}$/,'$1')
    return base.slice(0,split)+'_{'+old+','+index+'}'
  }
  return base+'_'+(String(index).length===1?index:'{'+index+'}')
}
// P_B and P_{B} look alike, but both differ from the line PB.
const canonical=s=>s.replace(/_\{([\p{L}]|\d+)\}/gu,'_$1')
const prime=s=>s.replace(/^([^_]+)/,"$1'")

function distinguishedPoints(objects,families,twins,rootCount) {
  // Compare the defining points, excluding the shared source of a
  // reflection. Expand an axis to its anchors, not the entire ancestry.
  function anchors({op,args}) {
    const result=new Set()
    function visit(i) {
      if (objects[i].type==='P') result.add(i)
      else objects[i].args.forEach(visit)
    }
    args.forEach((i,k)=>{ if (k!==reflected.get(op)) visit(i) })
    return result
  }
  const indices=new Map()
  for (const family of families.values()) {
    if (family.length<2) continue
    const byId=new Map(family.map(o=>[o.id,o]))
    for (const o of family) {
      const mate=byId.get(twins.get(o.id))
      const other=mate && mate!==o ? mate : family.length===2 ? family.find(p=>p!==o) : null
      if (!other || indices.has(o.id)) continue
      if (!reflected.has(o.op) && o.op!==other.op) continue
      const a=anchors(o), b=anchors(other)
      // Keep opposite-side names when the base vertices already distinguish
      // the two centers. Otherwise use the differing point, as in AP and AQ.
      if (!reflected.has(o.op) && !o.op.endsWith('arc_midpoint')) {
        if (o.op==='excenter') continue
        if ([...a,...b].some(i=>i<rootCount && a.has(i)!==b.has(i))) continue
      }
      const left=[...a].filter(i=>!b.has(i)), right=[...b].filter(i=>!a.has(i))
      // A unique changed vertex takes precedence over other simultaneous
      // swaps. If the anchors agree, the arc selector can still distinguish them.
      const pairs=[]
      for (const i of left) {
        const j=twins.get(i)
        if (right.includes(j)) pairs.push([i,j])
      }
      if (!pairs.length && left.length===1 && right.length===1) pairs.push([left[0],right[0]])
      const roots=pairs.filter(([i,j])=>i<rootCount && j<rootCount)
      const selector=o.op.endsWith('arc_midpoint')
        && o.args[1]!==other.args[1] ? [o.args[1],other.args[1]] : null
      const pair=roots.length===1 ? roots[0] : selector || (pairs.length===1 && pairs[0])
      // Explicitly mark ambiguous pairs so neither takes a shared selector.
      indices.set(o.id,pair ? pair[0] : undefined)
      indices.set(other.id,pair ? pair[1] : undefined)
    }
  }
  return indices
}

// Keep object IDs stable. Only presentation names are assigned here.
export function autoLabels(graph,statement,symmetry,manual={}) {
  const {objects,header}=graph, {deps}=statement
  const triangle=header==='triangle'||header==='triangle_side'
  const points=deps.map(i=>objects[i]).filter(o=>o.type==='P')
  const twins=partners(graph,deps,symmetry)
  const labels={...manual}, used=new Set(Object.values(manual).map(canonical))
  const free=s=>!used.has(canonical(s))
  function assign(i,base) {
    let s=base
    for (let k=1;!free(s);k++) s=indexed(base,k)
    used.add(canonical(s))
    labels[i]=s
  }
  for (const {id,op,args,name} of points) {
    if (!labels[id] && (op==='given'||(op==='point'&&!args.length))) assign(id,name)
  }
  function vertex(args) {
    if (!triangle) return
    const roots=args.filter(i=>i<3)
    if (roots.length===1) return roots[0]
    if (roots.length===2) return 3-roots[0]-roots[1]
  }
  const familyKey=({op,args})=>special.get(op) ?? args[reflected.get(op)]
  const families=new Map()
  for (const o of points) {
    const key=familyKey(o)
    if (key===undefined) continue
    if (!families.has(key)) families.set(key,[])
    families.get(key).push(o)
  }
  const indices=distinguishedPoints(objects,families,twins,graph.roots)
  for (const {id,op,args} of points) {
    if (labels[id] || !triangle || !['point','foot','intersect','line_circle'].includes(op)) continue
    const side=args.map(i=>objects[i]).find(o=>o.op==='line'&&o.args.every(j=>j<3))
    if (side) assign(id,'DEF'[vertex(side.args)])
  }
  const pending=points.filter(o=>!labels[o.id]&&!reflected.has(o.op)&&!special.has(o.op))
  const ids=new Set(pending.map(o=>o.id))
  for (const {id,args} of pending) {
    const j=twins.get(id)
    if (!ids.has(j)||j<=id||twins.get(j)!==id) continue
    const other=objects[j]
    const source=args.find(a=>/^[DEF]$/.test(labels[a]) && other.args.includes(twins.get(a))
      && twins.get(a)!==a && /^[DEF]$/.test(labels[twins.get(a)]))
    if (source!==undefined) {
      const a=labels[source], b=labels[twins.get(source)]
      let k=1
      while (!free(indexed(a,k))||!free(indexed(b,k))) k++
      assign(id,indexed(a,k))
      assign(j,indexed(b,k))
    } else {
      let k=0
      while (true) {
        const pair=pairNames.map(p=>[...p].map(c=>k?indexed(c,k):c)).find(p=>p.every(free))
        if (pair) { assign(id,pair[0]); assign(j,pair[1]); break }
        k++
      }
    }
  }
  // Resolve names in topological order so an index can itself be indexed.
  const counters=new Map()
  // Use whole letters first. When all three are taken, try each
  // letter at a given index before moving to the next index.
  function midpointName(preferred) {
    const bases=preferred==='N'?['N','M','L']:['M','N','L']
    for (let n=0;;n++) for (const base of bases) {
      const candidate=n?indexed(base,n):base
      if (free(candidate)) return candidate
    }
  }
  for (const {id,op,args} of points) if (!labels[id]) {
    const source=args[reflected.get(op)]
    const key=special.get(op) ?? source
    if (key===undefined) {
      assign(id,[...'PQRSTXYZKLUVWG'].find(free)||'P')
      continue
    }
    const family=families.get(key)
    const base=source===undefined ? key : labels[source]
    const main=triangle && ['circumcenter','orthocenter','incenter'].includes(op) && args.every(i=>i<3)
    const role=op==='excenter'?args[0]:op.endsWith('arc_midpoint')?args[1]:vertex(args)
    const v=indices.has(id) ? indices.get(id) : source===undefined ? role : undefined
    const name=labels[v] || (v<graph.roots?objects[v].name:null)
    const candidates=name?[shortIndex(name),name.replace(/[_{}]/g,'')]:[]
    const index=candidates.find(s=>s && free(indexed(base,s)))
    const midpoint=op==='midpoint'||op.endsWith('arc_midpoint')
    if (source!==undefined && family.length===1) assign(id,prime(base))
    else if (midpoint && (!index || (op==='midpoint' && family.length===1)))
      assign(id,midpointName(base))
    else if (main || (family.length===1 && !op.endsWith('arc_midpoint'))) assign(id,base)
    else if (index) assign(id,indexed(base,index))
    else {
      let n=(counters.get(key)||0)+1
      while (!free(indexed(base,n))) n++
      counters.set(key,n)
      assign(id,indexed(base,n))
    }
  }
  for (const i of deps) if (!labels[i]) {
    const {op,args}=objects[i], a=args.map(j=>labels[j])
    const joined=a.join('')
    switch (op) {
      case 'line': assign(i,joined); break
      case 'circumcircle': case 'diameter': assign(i,'('+joined+')'); break
      case 'circle': assign(i,'('+a.join(',')+')'); break
      case 'incircle': assign(i,'ω'); break
      case 'parallel_line': case 'perpendicular_line': {
        const through=['l','k','p','q'].map(c=>indexed(c,shortIndex(a[0])))
        assign(i,through.find(free)||through[0])
        break
      }
      case 'tangent': assign(i,indexed('t',shortIndex(a[1]))); break
      case 'angle_bisector': case 'external_bisector': assign(i,indexed('b',shortIndex(a[1]))); break
      default: assign(i,[...'lkpq'].find(free)||'l')
    }
  }
  return labels
}
