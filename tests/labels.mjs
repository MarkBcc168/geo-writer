import assert from 'node:assert/strict'
import {autoLabels} from '../web/labels.js'
import {readGraph,constructionRows,constructionText} from '../web/report.js'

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
  'A','B','C','BC','CA','AB','D','E','F','H','I','J','O','O_B','O_C','M_A','M_B',
  "B'","C'",'(ABC)','(AB)','(A,C)','E_1','F_1','l_E','k_E',"A'"
])
assert.throws(()=>readGraph(text.replace('@pair 1 2','@pair 1 3')))
const group=graph.groups[0]
const names=autoLabels(graph,group,'B,C',{7:'X_B',0:'A_{BC}'})
assert.equal(constructionText(constructionRows(graph,group),i=>names[i]),
  'triangle(A_{BC}, B, C)\nCA_{BC} = line(C, A_{BC})\nA_{BC}B = line(A_{BC}, B)\n'+
  'X_B = point(CA_{BC})\n(A_{BC}BC) = circumcircle(A_{BC}, B, C)\n'+
  'l_{XB} = perpendicular_line(X_B, A_{BC}B)\nGoal: tangent_line(l_{XB}, (A_{BC}BC))')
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
assert.deepEqual([sym[7],sym[8]],['R','S'])
