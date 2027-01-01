import './problem.mjs'
import './labels.mjs'
import {readGraph,matchingForm} from "../web/report.js"
import assert from 'node:assert/strict'
import create from '../web/engine.mjs'
globalThis.self = {postMessage: message => progress.push(message.trial)}
const progress = []
const engine = await create()
const call = (action, input) => engine.ccall('geometry','string',['number','string'],[action,input])
const tangent=readGraph(call(0,`points=0
show_easy=true
tangencies=explicit
triangle(A,B,C)
U = reflect_point(B,A)
l = perpendicular_line(A,line(A,B))
w = circle(B,A)
v = diameter(A,B)
u = circle(U,A)`))
const common=tangent.groups.filter(h=>h.kind.startsWith('tangent_'))
assert.equal(common.length,1)
const family=common[0], forms=[family,...family.alts]
assert.equal(forms.length,6)
assert.equal(forms.filter(h=>h.kind==='tangent_line').length,3)
assert.equal(forms.filter(h=>h.tags.includes('externally tangent')).length,2)
for (const form of forms) {
  assert.equal(form.curves.length,2)
  assert.deepEqual(form.incidences,[])
  assert.deepEqual(form.curves.map(c=>c.name),form.terms[0].args.map(i=>tangent.objects[i].name))
  assert.ok(form.curves.every(c=>c.known.includes(tangent.ids.get('A'))))
  assert.equal(form.deps.includes(tangent.ids.get('l')),form.kind==='tangent_line')
}
const filtered=matchingForm(family,{pointsMax:2},['tangent_circle'],[])
assert.equal(filtered.kind,'tangent_circle')
assert.equal(filtered.points,2)
assert.equal(filtered.alts.length,5)
assert.ok(!matchingForm(family,{pointsMax:1},['tangent_circle'],[]))
const incircle=call(0,'points=0\nshow_easy=true\ntriangle(A,B,C)\nl=line(B,C)\nw=incircle(A,B,C)')
assert.throws(()=>readGraph(incircle.replace('tangent_line(l, w)','tangent_line(A, w)')))
assert.throws(()=>readGraph(incircle.replace('tangent_line(l, w)','tangent_circle(w, w)')))
// Exercise the full bridge above the old web cap without a cubic search.
const large=readGraph(call(0,`points=201
only=midpoint
depth_penalty=1
disable_coincidences=collinear,cyclic,equal,angle,parallel,perpendicular,tangent_line,tangent_circle
triangle(A,B,C)`))
assert.equal(large.objects.filter(o=>o.type==='P').length,204)
assert.match(call(0,'mode=proof\ntriangle(A,B,C)'),/^!Use generation mode/)
progress.length=0
assert.match(call(2,''),/^midpoint\nA,B\nmidpoint of/m)
const report = call(0,'points=3\ntrials=2\nshow_easy=true\ntriangle(A,B,C)\nM=midpoint(B,C)')
assert.match(report,/M midpoint P 1 2/)
assert.match(report,/collinear\(B, C, M/)
assert.deepEqual(progress,[1,2])
const lineGroup=readGraph(report).groups.find(g=>g.value==='collinear(B, C, M)')
const more=report.replace('[generalization A: M = point(line(B, C))]',
  '[generalization A: M = point(perpendicular_line(A, line(B, C)))]')
const augmented=readGraph(more).groups.find(g=>g.value===lineGroup.value)
assert.deepEqual(augmented.generalizations[0].extra,[0])
assert.deepEqual(augmented.deps,lineGroup.deps)
assert.deepEqual(lineGroup.generalizations,[{type:'A',replacement:'M = point(line(B, C))'}])
assert.deepEqual(readGraph(report.replace(/ \[generalization [AB]: [^\]]+\]/g,''))
  .groups.flatMap(g=>g.generalizations),[])
const mixed='points=1\nonly=midpoint\nshow_easy=true\ntriangle(A,B,C)\nM=midpoint(A,B)'
for (const [setting,remaining] of [['a','B'],['b','A']]) {
  const text=call(0,'filter_generalizations_'+setting+'=true\n'+mixed)
  const types=readGraph(text).groups.flatMap(g=>g.generalizations.map(item=>item.type))
  assert.deepEqual([...new Set(types)],[remaining])
}
assert.match(call(1,'0 given 0 0\n1 given 4 6\n2 midpoint 0 1'),/2 2 3 0 0 0/)
assert.match(call(1,'0 line 1 2'),/^!/)
assert.match(call(0,'triangle(A,B)'),/^!/)
assert.ok(readGraph(report).groups.length)

import {matches} from '../web/report.js'
const g={kind:'angle',tags:['symmetric','proved'],unused:['B'],bash:5,points:6}
const limits={bashMin:'5',bashMax:'5',pointsMin:'6',pointsMax:'6',unusedFilter:'yes',symFilter:'symmetric'}
assert.ok(matches(g,limits,['angle','equal'],['None','parallelogram']))
assert.ok(matches(g,{},[],[]))
assert.ok(!matches(g,{},['equal'],[]))
assert.ok(!matches(g,{},[],['parallelogram']))
for (const override of [{bashMin:'6'},{bashMax:'4'},{pointsMin:'7'},{pointsMax:'5'},
                        {unusedFilter:'no'},{symFilter:'asymmetric'}])
  assert.ok(!matches(g,{...limits,...override},[],[]))
g.tags.push('two right angles')
assert.ok(!matches(g,limits,[],['None']))
assert.ok(matches(g,limits,[],['parallelogram','two right angles']))
for (const kind of ['quadrilateral','cyclic_quadrilateral']) {
  const text=call(0,'points=0\nshow_easy=true\nsymmetry=A,B,C,D\n'+kind+'(A,B,C,D)\nX=reflect_point(A,C)')
  assert.match(text,/reflect_point P 1 3/)
  const graph=readGraph(text)
  assert.equal(graph.pairs.get(0),1)
  assert.equal(graph.pairs.get(graph.ids.get('X')),5)
}
const ortho = 'triangle(A,B,C)\nH=orthocenter(A,B,C)\nE=point(line(A,C))\nF=intersect(line(A,B),perpendicular_line(H,line(H,E)))'
assert.match(call(3,Array.from({length:10},(_,i)=>'P'+i+'=point()').join('\n')),/truncated:/)
assert.ok(call(3,ortho).split('\n').includes('B,C,E,F'))
assert.equal(readGraph(call(0,'points=5\nshow_easy=true\nsymmetry=(B,C),(E,F)\n'+ortho)).variables.length,4)
assert.match(call(1,'0 given 0 0\n1 given 4 0\n2 line 0 1\n3 point 2 1.5'),/3 1.5 0 /)
assert.match(call(1,'0 given 0 0\n1 given 4 0\n2 circle 0 1\n3 point 2 0'),/3 4 0 /)

const header='points=0\nshow_easy=true\nseed=1972\n\f'
const slider='triangle(A,B,C)\nE=point(line(A,C))\n'
assert.match(call(0,header+slider+'F=intersect(line(A,B),perpendicular_line(C,line(B,E)))'),/collinear\(A, B, F\)/)
for (const [action,prefix] of [[0,header],[3,'']]) {
  const source=prefix+'\n# comment\n'+slider
  assert.match(call(action,source+'F=circumcenter(A,C,E)'),/^!invalid or degenerate construction on line 5$/)
  assert.match(call(action,source+'F=midpoint(A,Z)'),/^!line 5: unknown object Z$/)
}
