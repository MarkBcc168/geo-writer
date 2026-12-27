// Run after make web. Include parsing, construction, simplification,
// multi-sample verification, the prover and report serialization.
import create from '../web/engine.mjs'
import {readGraph} from '../web/report.js'
globalThis.self={postMessage(){}}
const engine=await create()
const run=source=>{
  const start=performance.now()
  const text=engine.ccall('geometry','string',['number','string'],[0,source])
  if(text.startsWith('!'))throw Error(text)
  const groups=readGraph(text).groups
  return [Math.round(performance.now()-start),groups.filter(g=>g.kind.startsWith('tangent_')).length]
}
run('points=3\ntriangle(A,B,C)')
for(const n of [14,28,50,80,100,120]){
  const input='seed=1\nshow_easy=true\npoints='+(n-3)+'\ntriangle(A,B,C)\nw=incircle(A,B,C)'
  const [baseline]=run('disable_coincidences=tangent_line,tangent_circle\n'+input)
  const [mixed,count]=run(input)
  console.log(n,{disabledMs:baseline,mixedMs:mixed,tangencies:count,rssMiB:Math.round(process.memoryUsage().rss/1048576)})
}
