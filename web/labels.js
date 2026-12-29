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
  circumcenter:'O', orthocenter:'H', incenter:'I', excenter:'J',
  midpoint:'M', arc_midpoint:'M', opposite_arc_midpoint:'M'
}))
const reflected=new Map(Object.entries({
  reflect_point:0, reflect_line:0, parallelogram:1, trapezoid:2, antipode:1
}))
const indexed=(base,index)=>base+'_'+(String(index).length===1?index:'{'+index+'}')
const plain=s=>s.replace(/[_{}]/g,'')
const prime=s=>s.replace(/^([^_]+)/,"$1'")

// Keep object IDs stable. Only presentation names are assigned here.
export function autoLabels(graph,statement,symmetry,manual={}) {
  const {objects,header}=graph, {deps}=statement
  const triangle=header==='triangle'||header==='triangle_side'
  const points=deps.map(i=>objects[i]).filter(o=>o.type==='P')
  const twins=partners(graph,deps,symmetry)
  const labels={...manual}, used=new Set(Object.values(manual).map(plain))
  const free=s=>!used.has(plain(s))
  function assign(i,base) {
    let s=base
    for (let k=1;!free(s);k++) s=indexed(plain(base),k)
    used.add(plain(s))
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
  // Reserve role-specific letters before naming any anonymous points.
  for (const base of new Set(special.values())) {
    const family=points.filter(o=>special.get(o.op)===base && !labels[o.id])
    for (const {id,op,args} of family) {
      const main=triangle && args.length===3 && args.every(i=>i<3) && !['J','M'].includes(base)
      let v=op==='excenter'?args[0]:op.endsWith('arc_midpoint')?args[1]:vertex(args)
      const index=labels[v] || (v<graph.roots?objects[v].name:null)
      if (family.length===1 || main) assign(id,base)
      else if (index && free(indexed(base,plain(index)))) assign(id,indexed(base,plain(index)))
      else assign(id,indexed(base,family.indexOf(objects[id])+1))
    }
  }
  for (const {id,op,args} of points) {
    if (labels[id] || !triangle || !['point','foot','intersect','line_circle'].includes(op)) continue
    const side=args.map(i=>objects[i]).find(o=>o.op==='line'&&o.args.every(j=>j<3))
    if (side) assign(id,'DEF'[vertex(side.args)])
  }
  const pending=points.filter(o=>!labels[o.id]&&!reflected.has(o.op))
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
      const pairs=['PQ','RS','UV','XY','KL','YZ']
      while (true) {
        const pair=pairs.map(p=>[...p].map(c=>k?indexed(c,k):c)).find(p=>p.every(free))
        if (pair) { assign(id,pair[0]); assign(j,pair[1]); break }
        k++
      }
    }
  }
  // Topological order makes primes work even for a reflection of a reflection.
  for (const {id,op,args} of points) if (!labels[id]) {
    if (reflected.has(op)) assign(id,prime(labels[args[reflected.get(op)]]))
    else assign(id,[...'PQRSTXYZKLUVNWG'].find(free)||'P')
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
        const through=['l','k','p','q'].map(c=>indexed(c,plain(a[0])))
        assign(i,through.find(free)||through[0])
        break
      }
      case 'tangent': assign(i,indexed('t',plain(a[1]))); break
      case 'angle_bisector': case 'external_bisector': assign(i,indexed('b',plain(a[1]))); break
      default: assign(i,[...'lkpq'].find(free)||'l')
    }
  }
  return labels
}
