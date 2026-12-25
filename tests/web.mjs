import {readGraph} from "../web/report.js"
import assert from 'node:assert/strict'
import create from '../web/engine.mjs'
globalThis.self = {postMessage: message => progress.push(message.trial)}
const progress = []
const engine = await create()
const call = (action, input) => engine.ccall('geometry','string',['number','string'],[action,input])
assert.match(call(2,''),/midpoint PPP/)
const report = call(0,'points=3\ntrials=2\nshow_easy=true\ntriangle(A,B,C)\nM=midpoint(B,C)')
assert.match(report,/M midpoint P 1 2/)
assert.match(report,/collinear\(B, C, M/)
assert.deepEqual(progress,[1,2])
assert.match(call(1,'0 given 0 0\n1 given 4 6\n2 midpoint 0 1'),/2 2 3 0 0 0/)
assert.match(call(1,'0 line 1 2'),/^!/)
assert.match(call(0,'triangle(A,B)'),/^!/)
assert.ok(readGraph(report).groups.length)
