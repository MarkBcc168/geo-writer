// Use the page's revision for both parts of the Emscripten build.
const revision = new URL(import.meta.url).search
const {default:create} = await import('./engine.mjs'+revision)
const engine = await create({locateFile:name=>new URL(name+revision,import.meta.url).href})
function call(action, input) {
  const text = engine.ccall('geometry', 'string', ['number','string'], [action,input])
  if (text.startsWith('!')) {
    if (/unknown setting filter_generalizations_[ab]$/.test(text))
      throw Error('The geometry engine needs an update for generalization filters. Reload the page. For a local site, run make web before reloading.')
    throw Error(text.slice(1))
  }
  return text.trimEnd()
}
self.postMessage({tools:call(2,'')})
self.onmessage = ({data:{id,action,input,files}}) => {
  try {
    for (const [key,contents] of Object.entries(files || {})) {
      const path = '/custom'+key+id
      engine.FS.mkdir(path)
      contents.forEach((text,i)=>engine.FS.writeFile(path+'/'+String(i).padStart(6,'0')+'.rules',text))
      input = key+'='+path+'\n'+input
    }
    const text = action===1 ? input.map(coords=>{
      try { return call(1,coords) } catch { return null }
    }) : call(action,input)
    self.postMessage({id,text})
  } catch (e) {
    self.postMessage({id,error:e.message || String(e)})
  }
}
