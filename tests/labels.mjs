import assert from 'node:assert/strict'
import {autoLabels} from '../web/labels.js'
import {labelParts,readGraph,constructionRows,constructionText} from '../web/report.js'

const text = `triangle
@pair 1 2
@pair 7 8
@pair 22 23
A given P
B given P
C given P
_3 line L 1 2
_4 line L 2 0
_5 line L 0 1
_6 foot P 0 3
_7 point P 4
_8 point P 5
_9 orthocenter P 0 1 2
_10 incenter P 0 1 2
_11 excenter P 1 0 2
_12 circumcenter P 0 1 2
_13 circumcenter P 0 2 8
_14 circumcenter P 0 1 7
_15 midpoint P 1 2
_16 arc_midpoint P 2 1 0
_17 parallelogram P 0 1 2
_18 trapezoid P 0 1 2
_19 circumcircle C 0 1 2
_20 diameter C 0 1
_21 circle C 0 2
_22 line_circle P 4 21 7
_23 line_circle P 5 20 8
_24 perpendicular_line L 7 5
_25 parallel_line L 7 3
_26 reflect_point P 0 9

tangent_line(_24, _19) [symmetric] num_points(4) bash(1)
  equivalent: collinear(A, C, _7)`
const graph=readGraph(text)
const all={deps:graph.objects.map(o=>o.id)}
const labels=autoLabels(graph,all,'B,C')
assert.deepEqual(Object.values(labels),[
  'A','B','C','BC','CA','AB','D','E','F','H','I','I_B','O','O_B','O_C','M','N_B',
  "B'","C'",'(ABC)','(AB)','(A,C)','E_1','F_1','l_E','k_E',"A'"
])
assert.throws(()=>readGraph(text.replace('@pair 1 2','@pair 1 3')))
const group=graph.groups[0]
const names=autoLabels(graph,group,'B,C',{7:'X_B',0:'A_{BC}'})
assert.equal(constructionText(constructionRows(graph,group),i=>names[i]),
  'triangle(A_{BC}, B, C)\nCA_{BC} = line(C, A_{BC})\nA_{BC}B = line(A_{BC}, B)\n'+
  'X_B = point(CA_{BC})\n(A_{BC}BC) = circumcircle(A_{BC}, B, C)\n'+
  'l_B = perpendicular_line(X_B, A_{BC}B)\nGoal: tangent_line(l_B, (A_{BC}BC))')
assert.equal(constructionText(constructionRows(graph,group.alts[0]),i=>names[i]),
  'given(A_{BC}, C)\nCA_{BC} = line(C, A_{BC})\nX_B = point(CA_{BC})\nGoal: collinear(A_{BC}, C, X_B)')
const old=readGraph('triangle\nA given P\nB given P\nC given P\nx line L 0 1\ny line L 2 0\n'+
  'u perpendicular_line L 1 4\nv perpendicular_line L 2 3\nw line L 1 2\n'+
  'a intersect P 5 6\nb intersect P 7 5\nc intersect P 6 7')
const legacy=autoLabels(old,{deps:old.objects.map(o=>o.id)},'B,C')
assert.deepEqual([legacy[8],legacy[9],legacy[10]],['P','D','D_1'])
const pair=readGraph('triangle\nA given P\nB given P\nC given P\nu line L 0 1\nv line L 2 0\n'+
  'x perpendicular_line L 1 4\ny perpendicular_line L 2 3\nh foot P 0 5\nk foot P 0 6')
const sym=autoLabels(pair,{deps:pair.objects.map(o=>o.id)},'B,C',{0:'P'})
assert.deepEqual([sym[7],sym[8]],['X','Y'])

// Compare axes and arc anchors even when more than one pair is swapped.
function namesFor(rows,manual={}) {
  const g=readGraph(['triangle','A given P','B given P','C given P','P point P',...rows].join('\n'))
  return autoLabels(g,{deps:g.objects.map(o=>o.id)},'',manual)
}
const axes=['u line L 0 1','v line L 2 0','x reflect_line P 3 4','y reflect_line P 3 5']
for (const pairs of [[],['@pair 1 2','@pair 6 7']]) {
  const n=namesFor([...pairs,...axes,'t parallel_line L 6 5'])
  assert.deepEqual([n[6],n[7],n[8]],['P_B','P_C','l_B'])
}
assert.equal(namesFor(axes.slice(0,3))[6],"P'")
const nested=namesFor(axes,{1:'X_1',2:'X_2'})
assert.deepEqual([nested[6],nested[7]],['P_1','P_2'])
assert.equal(namesFor(axes,{3:'P_A'})[6],'P_{A,B}')
const ambiguous=namesFor(['u line L 0 1','v perpendicular_bisector L 0 1',
  'x reflect_line P 3 4','y reflect_line P 3 5'])
assert.deepEqual([ambiguous[6],ambiguous[7]],['P_1','P_2'])
const multi=namesFor(['@pair 1 2','@pair 4 5','@pair 8 9','@pair 10 11','@pair 12 13',
  'E point P','F point P','u line L 1 4','v line L 5 2',
  'x reflect_line P 3 6','y reflect_line P 3 7',
  'm arc_midpoint P 1 0 4','n arc_midpoint P 5 0 2',
  'r opposite_arc_midpoint P 0 1 2','s opposite_arc_midpoint P 0 2 1'])
assert.deepEqual(Object.values(multi).slice(8),['P_B','P_C','N_B','N_C','M_B','M_C'])
assert.deepEqual(labelParts('l_{P_{X_1}}Q_C'),['l',['P',['X',['1']]],'Q',['C']])
assert.deepEqual(labelParts('P_{X_B'),['P_{X_B'])
assert.deepEqual(labelParts('_123'),['_123'])

const compact=namesFor([...axes,'t parallel_line L 6 5','s parallel_line L 7 4',
  'r perpendicular_line L 6 4'])
assert.deepEqual([compact[8],compact[9],compact[10]],['l_B','l_C','k_B'])

const midpoints=namesFor(['Q point P','u midpoint P 0 3','v midpoint P 0 4'])
assert.deepEqual([midpoints[5],midpoints[6]],['M_P','M_Q'])
const relaxed=readGraph(text.replace('[symmetric]','[symmetric] [generalization B: _24 = line_through(midpoint(A, _6))]'))
assert.deepEqual(relaxed.groups[0].generalizations[0].extra,[3,6])

// A distinguishing midpoint can itself have a numeric subscript.
const centers=['Q point P','m midpoint P 0 3','n midpoint P 0 4',
  'a circumcenter P 1 2 5','b circumcenter P 1 2 6']
const simple=namesFor(centers,{5:'M_1',6:'M_{12}'})
assert.deepEqual([simple[7],simple[8]],['O_1','O_{12}'])
const taken=namesFor(centers,{3:'O_{1}',5:'M_1',6:'M_2'})
assert.deepEqual([taken[7],taken[8]],['O_{M1}','O_2'])
const many=['Q point P','R point P','S point P','a midpoint P 3 4','b midpoint P 3 5',
  'c midpoint P 3 6','d midpoint P 4 5','e midpoint P 4 6','f midpoint P 5 6']
assert.deepEqual(Object.values(namesFor(many)).slice(7),['M','N','L','M_1','N_1','L_1'])
const reserved=namesFor(many,{3:'M',4:'N_1'})
assert.deepEqual(Object.values(reserved).slice(7),['N','L','M_1','L_1','M_2','N_2'])
