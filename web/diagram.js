import {labelParts} from './report.js'

const width=760, height=440
const add=([x,y],[a,b])=>[x+a,y+b]
const sub=([x,y],[a,b])=>[x-a,y-b]
const mul=([x,y],s)=>[x*s,y*s]
const distance=([x,y])=>Math.hypot(x,y)
// Try several deterministic starting positions. Keep cyclic vertices on
// the unit circle and the fourth triangle-side vertex on its segment.
function layout(kind,i) {
  if (kind==='triangle' || kind==='triangle_side') {
    const p=[[.71*Math.cos(2.4*i+1.2),-1-.6*Math.sin(i*1.7)],[-1,.6],[1,.6]]
    if (kind==='triangle_side') p.push([.46*Math.cos(2.1*i+.7),.6])
    return p
  }
  return Array.from({length:4},(_,j)=>{
    const t=j*Math.PI/2-2.1+.45*Math.cos(1.57*i+2.2*j)
    const r=kind==='cyclic_quadrilateral'?1:1+.27*Math.sin(2.4*i+j)
    return [r*Math.cos(t),r*Math.sin(t)]
  })
}
function parameters(graph,i) {
  const base=layout(graph.header,i)
  return graph.variables.map(({slot,args})=>{
    if (slot<graph.roots) return base[slot]
    const angle=2.4*slot+1.7*i
    if (!args.length) return [1.2*Math.cos(angle),Math.sin(angle)]
    return [graph.objects[args[0]].type==='C'?angle:1.6*Math.sin(angle),0]
  })
}
function circleThrough(a,b,c) {
  const [x,y]=sub(b,a),[u,v]=sub(c,a)
  const k=2*(x*v-y*u)
  if (Math.abs(k)<1e-8) return null
  const l=x*x+y*y,m=u*u+v*v
  const center=add(a,[(l*v-y*m)/k,(x*m-l*u)/k])
  return [center,distance(sub(center,a))]
}
export function diagram($,query) {
  const svg=$('diagram')
  let graph,claim,positions,key,label,roots,values,drag,scale,center,seq=0
  const screen=p=>add([width/2,height/2],mul(sub(p,center),scale))
  function put(tag,attrs) {
    const node=document.createElementNS(svg.namespaceURI,tag)
    for (const [k,v] of Object.entries(attrs)) node.setAttribute(k,v)
    svg.append(node)
    return node
  }
  function stroke(a,b,cls='edge') {
    const [x1,y1]=screen(a), [x2,y2]=screen(b)
    put('line',{x1,y1,x2,y2,class:cls})
  }
  function ring(p,r,cls='guide') {
    const [cx,cy]=screen(p)
    put('circle',{cx,cy,r:r*scale,class:cls})
  }
  const point=i=>values.get(i).p
  function draw() {
    if (!values) return
    svg.replaceChildren()
    const ids=claim.deps.filter(i=>graph.objects[i].type==='P')
    const handles=ids.filter(i=>graph.objects[i].slot!==undefined)
    const base=ids.filter(i=>i<graph.roots)
    if (graph.header==='cyclic_quadrilateral') ring([0,0],1)
    if (base.length>1) {
      const polygon=base.filter(i=>i!==3||graph.header!=='triangle_side')
      put('polygon',{points:polygon.map(i=>screen(point(i)).join(',')).join(' '),class:'base'})
    }
    if ($('helpers').checked) for (const i of claim.deps) {
      const {p,d,r}=values.get(i), o=graph.objects[i]
      if (o.type==='C') ring(p,r)
      if (o.type==='L') {
        const origin=add(p,mul(d,sub(center,p)[0]*d[0]+sub(center,p)[1]*d[1]))
        const ray=mul(d,width/scale)
        stroke(sub(origin,ray),add(origin,ray),'guide')
      }
      if (o.op==='foot') stroke(p,point(o.args[0]),'guide')
      if (o.op==='midpoint') stroke(point(o.args[0]),point(o.args[1]),'guide')
    }
    for (const {op,args} of claim.terms) {
      if (op==='tangent_line' || op==='tangent_circle') {
        const [a,b]=args.map(i=>values.get(i)), v=sub(b.p,a.p)
        ring(b.p,b.r,'edge')
        let contact
        if (op==='tangent_line') {
          contact=add(a.p,mul(a.d,v[0]*a.d[0]+v[1]*a.d[1]))
          const ray=mul(a.d,width/scale)
          stroke(sub(contact,ray),add(contact,ray))
        } else {
          ring(a.p,a.r,'edge')
          const d=distance(v)
          if (d<=1e-8*Math.max(a.r,b.r)) continue
          contact=add(a.p,mul(v,(d*d+(a.r-b.r)*(a.r+b.r))/(2*d*d)))
        }
        if ($('contacts').checked && Math.abs(distance(sub(contact,b.p))-b.r)<1e-6*b.r)
          ring(contact,5/scale,'contact')
        continue
      }
      const pts=args.map(point)
      if (op==='cyclic') {
        const circle=circleThrough(...pts)
        if (circle) ring(...circle,'edge')
      } else if (op==='collinear') {
        for (const p of pts.slice(1)) stroke(pts[0],p)
      } else {
        stroke(pts[0],pts[1])
        if (op==='angle') {
          stroke(pts[1],pts[2])
          const [a,b,c]=pts.map(screen),u=sub(a,b),v=sub(c,b)
          const r=Math.min(21,distance(u)*.32,distance(v)*.32)
          if (r>1) {
            const start=add(b,mul(u,r/distance(u))),end=add(b,mul(v,r/distance(v)))
            const sweep=u[0]*v[1]>u[1]*v[0]?1:0
            put('path',{class:'arc',d:'M'+start+' A'+r+' '+r+' 0 0 '+sweep+' '+end})
          }
        }
      }
    }
    const taken=ids.map(i=>screen(point(i)))
    for (const i of ids) {
      const p=screen(point(i)),[cx,cy]=p
      const given=graph.objects[i].slot!==undefined
      put('circle',{cx,cy,r:given?6:4.5,class:given?'root':'dot'})
      const angle=Math.atan2(cy-height/2,cx-width/2)
      let pos
      for (let j=0;j<16;j++) {
        const a=angle+j*Math.PI/4
        pos=add(p,mul([Math.cos(a),Math.sin(a)],j<8?19:34))
        if (taken.every(q=>distance(sub(q,pos))>17)) break
      }
      taken.push(pos)
      const [name,index]=labelParts(label(i))
      const text=put('text',{x:pos[0],y:pos[1]+5,'text-anchor':'middle'})
      text.textContent=name
      if (index) {
        const span=document.createElementNS(svg.namespaceURI,'tspan')
        span.setAttribute('dy',5)
        span.setAttribute('font-size',13)
        span.textContent=index
        text.append(span)
      }
    }
    for (const i of handles) {
      const [cx,cy]=screen(point(i))
      put('circle',{cx,cy,r:15,fill:'transparent','data-id':i,class:'handle'})
    }
  }
  function fit() {
    const pts=claim.deps.filter(i=>graph.objects[i].type==='P').map(point)
    const bounds=pts.slice()
    for (const {op,args} of claim.terms) if (op.startsWith('tangent_'))
      for (const i of args) if (graph.objects[i].type==='C') {
        const {p,r}=values.get(i)
        bounds.push(add(p,[r,r]),sub(p,[r,r]))
      }
    const low=[0,1].map(k=>Math.min(...bounds.map(p=>p[k])))
    const high=[0,1].map(k=>Math.max(...bounds.map(p=>p[k])))
    center=mul(add(low,high),.5)
    scale=Math.min((width-96)/(high[0]-low[0]||1),(height-88)/(high[1]-low[1]||1))
    let gap=Infinity
    for (let i=0;i<pts.length;i++) for (let j=0;j<i;j++)
      gap=Math.min(gap,distance(sub(pts[i],pts[j]))*scale)
    return gap
  }
  async function update(reset=false,search=false) {
    const id=++seq
    const attempts=search?Array.from({length:12},(_,i)=>parameters(graph,i)):[roots]
    const inputs=attempts.map(coords=>claim.deps.map(i=>{
      const o=graph.objects[i]
      if (o.slot!==undefined) {
        const q=coords[o.slot]
        return o.args.length?[i,'point',o.args[0],q[0]].join(' '):[i,'given',...q].join(' ')
      }
      return [i,o.op,...o.args].join(' ')
    }).join('\n'))
    try {
      const results=await query(1,inputs)
      if (id!==seq) return
      let best=-1,choice
      results.forEach((result,j)=>{
        if (!result) return
        values=new Map(result.split('\n').map(row=>{
          const [i,x,y,u,v,r]=row.split(' ').map(Number)
          return [i,{p:[x,y],d:[u,v],r}]
        }))
        const gap=reset?fit():0
        if (gap>best) {
          best=gap
          choice={values,roots:attempts[j]}
        }
      })
      if (!choice) throw Error('Degenerate construction. Move a vertex or reset the diagram.')
      values=choice.values
      roots=choice.roots
      if (reset) fit()
      draw()
      positions[key]=roots.map(p=>p.slice())
      $('hint').textContent='Drag vertices to explore or the background to pan.'
    } catch(e) {
      if (id===seq) $('hint').textContent=e.message
    }
  }
  function reset() {
    update(true,true)
  }
  $('reset').onclick=reset
  $('zoomIn').onclick=()=>{scale*=1.4;draw()}
  $('zoomOut').onclick=()=>{scale/=1.4;draw()}
  svg.onpointerdown=e=>{
    if (!values) return
    drag=e.target.hasAttribute('data-id')?Number(e.target.dataset.id):[e.clientX,e.clientY]
    svg.setPointerCapture(e.pointerId)
  }
  svg.onlostpointercapture=()=>{drag=undefined}
  svg.onpointermove=e=>{
    if (drag===undefined) return
    if (Array.isArray(drag)) {
      const pos=[e.clientX,e.clientY]
      center=sub(center,mul(sub(pos,drag),width/svg.getBoundingClientRect().width/scale))
      drag=pos
      draw()
      return
    }
    const {x,y}=new DOMPoint(e.clientX,e.clientY).matrixTransform(svg.getScreenCTM().inverse())
    let p=add(center,mul([x-width/2,y-height/2],1/scale))
    const variable=graph.objects[drag]
    if (variable.args.length) {
      const {p:origin,d,r}=values.get(variable.args[0])
      const [x,y]=sub(p,origin)
      p=[r?Math.atan2(y,x):x*d[0]+y*d[1],0]
    }
    if (drag<graph.roots && graph.header==='cyclic_quadrilateral') p=mul(p,1/(distance(p)||1))
    const prev=roots
    roots=roots.slice()
    roots[variable.slot]=p
    if (drag<graph.roots && graph.header==='triangle_side') {
      const v=sub(prev[2],prev[1]),u=sub(drag===3?p:prev[3],prev[1])
      const t=(u[0]*v[0]+u[1]*v[1])/(distance(v)**2 || 1)
      roots[3]=add(roots[1],mul(sub(roots[2],roots[1]),Math.max(.01,Math.min(.99,t))))
    }
    update()
  }
  return {redraw:draw,load(g,c,s,k,l) {
    graph=g;claim=c;positions=s;key=k;label=l
    values=null
    svg.replaceChildren()
    roots=s[k]
    update(true,!roots)
  }}
}
