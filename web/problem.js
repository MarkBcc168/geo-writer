import {labelParts} from './report.js?v=6'

// Labels come from editable fields or imported reports. Only emit TeX
// commands from this module, never interpret a label as a command.
const greek=['\\Omega','\\omega','\\Gamma','\\gamma']
const special={'Ω':'\\Omega ','ω':'\\omega ','Γ':'\\Gamma ','γ':'\\gamma ',
  '’':"'",'\\':'\\backslash ','^':'\\wedge ','~':'\\sim ','*':'^{*}',
  "l" : "\\ell", "ell" : "\\ell",
  "gamma" : "\\gamma", "Gamma" : "\\Gamma",
  "omega" : "\\omega", "Omega" : "\\Omega",
  "delta" : "\\delta"}
function texLabel(name) {
  function encode(parts) {
    return parts.map(p=>Array.isArray(p)?'_{'+encode(p)+'}':
      [...p].map(c=>special[c]??('{}%#$&'.includes(c)?'\\'+c:c)).join('')).join('')
  }
  return encode(labelParts(name))
}
const math=s=>'\\('+s+'\\)'
const sentence=s=>s[0].toUpperCase()+s.slice(1)+'.'

export function problemText(graph,statement,label,manual={}) {
  const {objects,header,roots}=graph, {deps,terms}=statement
  const uses=new Map(), names=new Map(), prose=[], inline=new Map()
  const count=i=>uses.set(i,(uses.get(i)||0)+1)
  for (const i of deps) objects[i].args.forEach(count)
  for (const t of terms) t.args.forEach(count)
  let next=0
  for (const i of deps) {
    const {op,type}=objects[i]
    if (op==='line') continue
    if (type==='C' && !manual[i] && uses.get(i)>1) {
      const n=next++
      names.set(i,greek[n%4]+(n<4?'':'_{'+Math.floor(n/4)+'}'))
    } 
    else if(label(i).startsWith("_")){
      names.set(i,"P_{" + texLabel(label(i)).substring(1) + "}")
    }
    else{
      names.set(i,texLabel(label(i)))
    }
  }
  const join=ids=>ids.map(i=>names.get(i)).join('')
  const name=i=>math(names.get(i))
  const ref=i=>inline.get(i)??name(i)
  if (header==='triangle_side' && deps.includes(3))
    for (const i of [1,2]) names.set(i,texLabel(label(i)))
  const given=deps.filter(i=>i<roots)
  const centers=new Set(deps.filter(i=>{
    const {op,args}=objects[i]
    return given.length===3 && !(header==='triangle_side' && given.includes(3)) && ['incenter','circumcenter','orthocenter'].includes(op)
      && args.length===3 && args.every(j=>given.includes(j))
  }))
  if (given.length) {
    if (header==='triangle_side' && given.includes(3)) {
      if (given.includes(0)) prose.push('Let '+math(join([0,1,2]))+' be a triangle.')
      prose.push('Let '+name(3)+' lie on segment '+math(join([1,2]))+'.')
    } else if (given.length>=3) {
      const kind=given.length===3?'triangle':header.replace('_',' ')
      const roles=[...centers].map(i=>objects[i].op+' '+name(i))
      const withCenters=roles.length?' with '+new Intl.ListFormat('en').format(roles):''
      prose.push('Let '+math(join(given))+' be a '+kind+withCenters+'.')
    } else prose.push('Take '+given.map(name).join(' and ')+'.')
  }
  for (const i of deps) {
    if (i<roots || centers.has(i)) continue
    const {op,type,args}=objects[i], [a,b,c]=args, x=name(i)
    const [u,v]=args.map(ref), ab=math(join(args.slice(0,2)))
    let description
    switch(op) {
      case 'line': inline.set(i,'line '+ab); continue
      case 'circumcircle' : inline.set(i, math('\\odot('+ join(args) + ')')); continue
      case 'perpendicular_line': case 'parallel_line':
        description='the line through '+u+(op==='parallel_line'?' parallel':' perpendicular')+' to '+v; break
      case 'perpendicular_bisector': description='the perpendicular bisector of '+ab; break
      case 'angle_bisector': case 'external_bisector':
        description='the '+(op==='external_bisector'?'external ':'internal ')+'angle bisector of '+math('\\angle '+join(args)); break
      case 'tangent': description='the tangent to '+u+' at '+v; break
      case 'circle': description='the circle centered at '+u+' through '+v; break
      case 'diameter': description='the circle with diameter '+ab; break
      case 'incircle': case 'incenter': case 'orthocenter': case 'circumcenter':
        description='the '+op+' of '+math('\\triangle '+join(args)); break
      case 'excenter': description='the excenter of '+math('\\triangle '+join(args))+' opposite to '+u; break
      case 'point': prose.push(args.length?'Let '+x+' lie on '+u+'.':'Choose a point '+x+'.'); continue
      case 'midpoint': description='the midpoint of '+ab; break
      case 'foot': description='the foot of altitude of '+u+' onto '+v; break
      case 'reflect_line': case 'reflect_point': description='the reflection of '+u+' across '+v; break
      case 'antipode': description='the antipode of '+v+' on '+u; break
      case 'arc_midpoint': case 'opposite_arc_midpoint':
        description='the midpoint of arc '+math('\\widehat{'+join([a,c])+'}')+' of '+math('\\odot('+join(args)+')')+
          (op==='arc_midpoint'?' containing ':' not containing ')+v; break
      case 'trapezoid':
        description = `the reflection of ${math(join([a]))} across the perpendicular bisector of ${math(join([b,c]))}`
        break
      case 'parallelogram':
        prose.push('Choose '+x+' so that '+math(join([...args,i]))+' is a parallelogram.')
        continue
      case 'intersect':
        prose.push(sentence(objects[a].op==='line' && objects[b].op==='line'
          ? 'lines '+u.slice(5)+' and '+v.slice(5)+' meet at '+x
          : u+' meets '+v+' at '+x))
        continue
      case 'line_circle': case 'circle_circle':
        prose.push(sentence(u+' intersects '+v+' again at '+math(names.get(i)+'\\ne '+names.get(c))))
        continue
      default: return 'No wording available for this construction.'
    }
    if (type!=='P' && uses.get(i)===1 && !manual[i]) inline.set(i,description)
    else prose.push('Let '+x+' be '+description+'.')
  }
  const {op,args}=terms[0]
  let goal
  if (op.startsWith('tangent_')) goal=ref(args[0])+' is tangent to '+ref(args[1])
  else if (op==='collinear'||op==='cyclic')
    goal=math(args.map(i=>names.get(i)).join(', '))+' are '+(op==='cyclic'?'concyclic':'collinear')
  else if (op==='line') {
    const sides=statement.value.split(' perp ')
    let from=0
    goal=math(sides.map(side=>{
      const n=side.match(/line\(/g).length
      const part=terms.slice(from,from+n).map(t=>join(t.args)).join('\\parallel ')
      from+=n
      return sides.length>1 && n>1?'('+part+')':part
    }).join('\\perp '))
  } else {
    const chain=terms.map(t=>(op==='angle'?'\\measuredangle ':'')+join(t.args))
    if (op==='angle' && statement.tags?.includes('90 degrees')) chain.push('90^\\circ')
    goal=math(chain.join(' = '))
  }
  prose.push('Prove that '+goal+'.')
  return prose.join(' ')
}
