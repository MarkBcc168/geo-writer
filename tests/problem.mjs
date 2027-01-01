import assert from 'node:assert/strict'
import {readGraph} from '../web/report.js'
import {problemText} from '../web/problem.js'

const base=['triangle','A given P','B given P','C given P','j line L 0 1','k line L 1 2',
  'l perpendicular_line L 0 3','n perpendicular_line L 1 4','P intersect P 5 6',
  'w circumcircle C 0 1 2','X line_circle P 5 8 0','Y line_circle P 6 8 1',
  's circumcircle C 7 9 10','M midpoint P 0 1']
const lines=base.concat('', 'tangent_circle(w, s) [symmetric] num_points(6) bash(4)',
  '  curve: circle #3 w known(A, B, C, X, Y) sampled(M)',
  '  curve: circle #4 s known(P, X, Y)',
  'tangent_line(l, s) [asymmetric] num_points(6) bash(4)',
  '  curve: line #5 l known(A, P, X)',
  '  curve: circle #4 s known(P, X, Y)',
  '(line(A, B) || line(X, Y)) perp (line(B, C)) [symmetric] num_points(5) bash(2)',
  'collinear(A, B, P) [symmetric] num_points(3) bash(2)')
const g=readGraph(lines.join('\n'))
const text=(k,edits={})=>problemText(g,g.groups[k],i=>edits[i]||g.objects[i].name,edits)
assert.deepEqual(g.groups[0].context,[12])
assert.deepEqual(g.groups[0].curves[1].related,[0,1])
assert.ok(!g.groups[0].deps.includes(12))
assert.ok(text(0).includes('Let \\(\\Omega\\) be the circumcircle'))
assert.ok(text(0).includes('again at \\(X\\ne A\\)'))
assert.ok(text(0).includes('Prove that \\(\\Omega\\) is tangent to the circumcircle'))
assert.ok(text(0,{8:'W',9:'X_{P_B}'}).includes('again at \\(X_{P_{B}}\\ne A\\)'))
assert.ok(text(2).includes('(AB\\parallel XY)\\perp BC'))
assert.ok(text(3).includes('The line through \\(A\\) perpendicular to line \\(AB\\) meets the line through'))
assert.ok(!text(3).includes('Let \\(j\\)'))
assert.ok(!text(3,{7:'\\href{test}'}).includes('\\href'))
