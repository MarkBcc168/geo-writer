import {labelParts} from './report.js'

const width=760, height=440
const add=([x,y],[a,b])=>[x+a,y+b]
const sub=([x,y],[a,b])=>[x-a,y-b]
const mul=([x,y],s)=>[x*s,y*s]
const distance=([x,y])=>Math.hypot(x,y)
function defaults(kind) {
  if (kind==='triangle') return [[0.27,1.24],[-1,-0.52],[1,-0.52]]
  if (kind==='triangle_side') return [...defaults('triangle'),[0.16,-0.52]]
  if (kind==='cyclic_quadrilateral') return [1.9,3.7,5.4,6.7].map(t=>[Math.cos(t),Math.sin(t)])
  return [[-0.45,1.1],[-1,-0.5],[0.8,-0.78],[1.18,0.75]]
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
      const given=i<graph.roots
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
    for (const i of base) {
      const [cx,cy]=screen(point(i))
      put('circle',{cx,cy,r:15,fill:'transparent','data-id':i,class:'handle'})
    }
  }
  function fit() {
    const pts=claim.deps.filter(i=>graph.objects[i].type==='P').map(point)
    const low=[0,1].map(k=>Math.min(...pts.map(p=>p[k])))
    const high=[0,1].map(k=>Math.max(...pts.map(p=>p[k])))
    center=mul(add(low,high),.5)
    scale=Math.min((width-96)/(high[0]-low[0]||1),(height-88)/(high[1]-low[1]||1))
  }
  async function update(reset=false) {
    const id=++seq
    const input=claim.deps.map(i=>{
      const o=graph.objects[i]
      return [i,o.op,...(o.op==='given'?roots[i]:o.args)].join(' ')
    }).join('\n')
    try {
      const result=await query(1,input)
      if (id!==seq) return
      values=new Map(result.split('\n').map(row=>{
        const [i,x,y,u,v,r]=row.split(' ').map(Number)
        return [i,{p:[x,y],d:[u,v],r}]
      }))
      if (reset) fit()
      draw()
      positions[key]=roots.map(p=>p.slice())
      $('hint').textContent='Drag the green vertices to explore.'
    } catch(e) {
      if (id===seq) $('hint').textContent=e.message
    }
  }
  function reset() {
    roots=defaults(graph.header)
    update(true)
  }
  $('reset').onclick=reset
  svg.onpointerdown=e=>{
    if (!e.target.hasAttribute('data-id')) return
    drag=Number(e.target.dataset.id)
    svg.setPointerCapture(e.pointerId)
  }
  svg.onlostpointercapture=()=>{drag=undefined}
  svg.onpointermove=e=>{
    if (drag===undefined) return
    const {x,y}=new DOMPoint(e.clientX,e.clientY).matrixTransform(svg.getScreenCTM().inverse())
    let p=add(center,mul([x-width/2,y-height/2],1/scale))
    if (graph.header==='cyclic_quadrilateral') p=mul(p,1/(distance(p)||1))
    const prev=roots
    roots=roots.slice()
    roots[drag]=p
    if (graph.header==='triangle_side') {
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
    roots=s[k]||defaults(g.header)
    update(true)
  }}
}
