// SPDX-License-Identifier: AGPL-3.0-only
// Shared by both standalone pages. Only explicit choices are saved.
const languageKey='liushang.language'
function browserLanguage(){
  const tags=navigator.languages?.length?navigator.languages:[navigator.language]
  for(const tag of tags){
    const primary=String(tag).toLowerCase().split(/[-_]/)[0]
    if(primary==='zh'||primary==='en')return primary
  }
  return 'en'
}
let language=browserLanguage(),manualLanguage=false
try{
  const saved=localStorage.getItem(languageKey)
  if(saved==='zh'||saved==='en'){language=saved;manualLanguage=true}
}catch{}
const L=(zh,en)=>language==='zh'?zh:en
function bindLanguage(render){
  const button=document.getElementById('lang')
  const labels=[...document.querySelectorAll('[data-en]')].map(el=>[el,el.textContent,el.dataset.en])
  function update(){
    document.documentElement.lang=L('zh-Hans','en')
    button.textContent=L('EN','中文')
    button.lang=L('en','zh-Hans')
    button.title=L('Switch to English','切换到中文')
    button.setAttribute('aria-label',button.title)
    for(const [el,zh,en] of labels)el.textContent=L(zh,en)
    render()
  }
  button.onclick=()=>{
    language=L('en','zh')
    manualLanguage=language!==browserLanguage()
    try{
      if(manualLanguage)localStorage.setItem(languageKey,language)
      else localStorage.removeItem(languageKey)
    }catch{}
    update()
  }
  window.addEventListener('languagechange',()=>{
    if(!manualLanguage){language=browserLanguage();update()}
  })
  update()
}
