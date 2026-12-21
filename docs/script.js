const content=document.getElementById('content'),nav=document.getElementById('nav'),search=document.getElementById('search'),menu=document.getElementById('menu'),backdrop=document.getElementById('backdrop');
const pluginName=document.querySelector('.brand strong').textContent.trim();
const distribution=document.documentElement.dataset.distribution;
const preferencesKey='plugin-docs:'+pluginName+':';
const buttons={en:document.getElementById('en'),ru:document.getElementById('ru')};
const labels={en:{search:'Search sections...',searchLabel:'Search sections',footer:pluginName+' documentation',loading:'Loading documentation…',failed:'Could not load the documentation page. Open the local README below.'},ru:{search:'Поиск по разделам...',searchLabel:'Поиск по разделам',footer:'Документация '+pluginName,loading:'Загрузка документации…',failed:'Не удалось загрузить страницу документации. Откройте локальный README по ссылке ниже.'}};
const cache={};let translatedSection=-1;let language='en',headings=[],links=[];
function slug(s){return s.toLocaleLowerCase().trim().normalize('NFC').replace(/[\u0300-\u036f]/g,'').replace(/[^\p{L}\p{N}_\s-]/gu,'').replace(/\s+/g,'-').replace(/-+/g,'-')}
const compactNavigation=matchMedia('(max-width: 880px)');
const sidebar=document.getElementById('sidebar');
const navigationLabels={
  en:{show:'Show contents',hide:'Hide contents'},
  ru:{show:'Показать оглавление',hide:'Скрыть оглавление'}
};
let desktopSidebarOpen=true;
let mobileSidebarOpen=false;
const more=document.getElementById('more');
const actions=document.getElementById('actions');
function closeActions(){
  more.setAttribute('aria-expanded','false');
}
more.addEventListener('click',()=>{
  const opening=more.getAttribute('aria-expanded')==='false';
  closeMenu();
  more.setAttribute('aria-expanded',String(opening));
});
function dismissActions(event){
  if(!more.contains(event.target)&&!actions.contains(event.target))closeActions();
}
document.addEventListener('click',dismissActions);
document.addEventListener('focusin',dismissActions);
document.addEventListener('keydown',event=>{
  if(event.key==='Escape'&&more.getAttribute('aria-expanded')==='true'){
    closeActions();
    more.focus();
  }
});
compactNavigation.addEventListener('change',closeActions);
function syncSidebar(){
  more.setAttribute('aria-label',language==='ru'?'Другие действия':'More options');
  const open=compactNavigation.matches?mobileSidebarOpen:desktopSidebarOpen;
  if(!open&&sidebar.contains(document.activeElement))menu.focus({preventScroll:true});
  sidebar.hidden=!open;
  document.body.classList.toggle('nav-open',compactNavigation.matches&&open);
  document.body.classList.toggle('sidebar-collapsed',!compactNavigation.matches&&!open);
  const label=navigationLabels[language][open?'hide':'show'];
  menu.setAttribute('aria-expanded',String(open));
  menu.setAttribute('aria-label',label);
  menu.title=label;
}
function closeMenu(){
  mobileSidebarOpen=false;
  syncSidebar();
}
function toggleMenu(){
  if(compactNavigation.matches){
    mobileSidebarOpen=!mobileSidebarOpen;
    syncSidebar();
    if(mobileSidebarOpen)search.focus({preventScroll:true});
    return;
  }
  const section=current();
  const top=section?.getBoundingClientRect().top;
  desktopSidebarOpen=!desktopSidebarOpen;
  syncSidebar();
  if(section&&top!==undefined){
    window.scrollBy({top:section.getBoundingClientRect().top-top,behavior:'instant'});
  }
  updateNav();
}
compactNavigation.addEventListener('change',()=>{
  closeMenu();
  const target=headings.find(heading=>heading.id===sectionId(location.hash));
  if(target&&Math.abs(target.getBoundingClientRect().top)<160){
    requestAnimationFrame(restoreSection);
  }
});
syncSidebar();
let navigationTargetId=null;
function setActiveNav(id){
  const heading=headings.find(h=>h.id===id);
  const parent=heading?.tagName==='H3'?headings.slice(0,headings.indexOf(heading)).reverse().find(h=>h.tagName==='H2'):null;
  for(const {h,a} of links){
    const active=h.id===id;
    a.classList.toggle('active',active);
    a.classList.toggle('active-parent',h===parent);
    if(active)a.setAttribute('aria-current','location');
    else a.removeAttribute('aria-current');
  }
}
function navigateToHeading(heading,link,event){if(event.ctrlKey||event.metaKey||event.shiftKey||event.altKey)return;event.preventDefault();closeMenu();if(location.hash!==link.hash)history.pushState(null,'',link.hash);navigationTargetId=heading.id;setActiveNav(heading.id);const headerHeight=document.querySelector('header').getBoundingClientRect().height;const offset=headerHeight+12;const currentTop=heading.getBoundingClientRect().top;const targetTop=Math.max(0,window.scrollY+currentTop-offset);const reduced=window.matchMedia&&window.matchMedia('(prefers-reduced-motion: reduce)').matches;if(Math.abs(currentTop-offset)<=2){navigationTargetId=null;return}if(reduced){window.scrollTo({top:targetTop,behavior:'instant'});navigationTargetId=null;updateNav();return}window.scrollTo({top:targetTop,behavior:'smooth'})}
function makeLink(h,depth,cls='navlink'){const a=document.createElement('a');a.className=cls+(depth===3?' level3':'');a.href='#'+h.id;a.textContent=h.textContent.trim();a.dataset.id=h.id;a.dataset.search=a.textContent.toLocaleLowerCase();a.addEventListener('click',event=>navigateToHeading(h,a,event));return a}
function prepare(){const name=language==='ru'?'содержание':'contents';const all=[...content.querySelectorAll('h2,h3')];const seen=new Map();all.forEach((h,i)=>{const b=slug(h.textContent)||'section-'+i,n=seen.get(b)||0;seen.set(b,n+1);h.id=n?b+'-'+n:b});headings=all.filter(h=>!(h.tagName==='H2'&&h.textContent.trim().toLocaleLowerCase()===name))}
function handleDocumentationImages(){
  for(const img of content.querySelectorAll('img')){
    img.addEventListener('error',()=>{
      const note=document.createElement('div');
      note.className='image-error';
      const path=document.createElement('code');
      path.textContent=img.getAttribute('src');
      const label=language==='ru'?'Не удалось загрузить изображение':'Could not load image';
      note.append(label+' ',path);
      if(img.alt)note.append(' — '+img.alt);
      (img.closest('a.screenshot')||img).replaceWith(note);
    },{once:true});
  }
}

function websiteMarkdown(readme){
  // Keep repository instructions on free sites. Only explicitly free sites include them.
  return readme.replace(/<!-- readme-only:start -->([\s\S]*?)<!-- readme-only:end -->/g,
    (_,section)=>distribution==='free'?section:'');
}
function buildNav(){nav.replaceChildren();links=[];let group=null;headings.forEach(h=>{if(h.tagName==='H2'){group=document.createElement('div');group.className='navgroup';const a=makeLink(h,2);group.append(a);nav.append(group);links.push({h,a})}else if(group){const a=makeLink(h,3);group.append(a);links.push({h,a})}})}
function current(){if(scrollY>0 && innerHeight+scrollY>=document.documentElement.scrollHeight-2)return headings.at(-1);const threshold=document.querySelector('header').getBoundingClientRect().height+72;let h=headings[0]||null;for(const x of headings){if(x.getBoundingClientRect().top<=threshold)h=x;else break}return h}
function updateNav(){if(!headings.length||navigationTargetId)return;const h=current();setActiveNav(h&&h.id)}
function filter(){const q=search.value.trim().toLocaleLowerCase();let found=0;nav.querySelectorAll('.navgroup').forEach(g=>{let n=0;g.querySelectorAll('.navlink').forEach(a=>{a.hidden=!!q&&!a.dataset.search.includes(q);if(!a.hidden)n++});g.hidden=!n;if(n){const parent=g.querySelector(".navlink");if(parent)parent.hidden=false}found+=n});let empty=nav.querySelector('.empty');if(q&&!found){if(!empty){empty=document.createElement('p');empty.className='empty';nav.append(empty)}empty.textContent=language==='ru'?'Ничего не найдено.':'No matching sections.'}else empty?.remove()}
async function show(next){language=next;document.documentElement.lang=language;try{localStorage.setItem(preferencesKey+'language',language)}catch(e){}Object.entries(buttons).forEach(([k,b])=>b.setAttribute('aria-pressed',String(k===language)));document.getElementById('search-label').textContent=labels[language].searchLabel;document.getElementById('footer-text').textContent=labels[language].footer;search.placeholder=labels[language].search;content.innerHTML='<p>'+labels[language].loading+'</p>';try{if(!cache[next]){const r=await fetch(next==='ru'?'./README.ru.md':'./README.md',{cache:'no-cache'});if(!r.ok)throw Error('HTTP '+r.status);cache[next]=await r.text()}if(next!==language)return;if(!window.marked)throw Error('Markdown renderer unavailable');content.innerHTML=window.marked.parse(websiteMarkdown(cache[language]));prepare();handleDocumentationImages();prepareArticle();buildNav();filter();navigationTargetId=null;if(translatedSection>=0&&headings[translatedSection]){const url=new URL(location.href);url.hash=headings[translatedSection].id;history.replaceState(null,"",url)}translatedSection=-1;closeMenu();if(location.hash||pendingInitialAnchor){await settleArticleImages();if(next!==language)return}if(pendingInitialAnchor){const url=new URL(location.href);url.hash=pendingInitialAnchor;history.replaceState(null,'',url);pendingInitialAnchor=''}restoreSection();updateNav()}catch(e){content.innerHTML='<p>'+labels[language].failed+'</p><p><a href="./'+(language==='ru'?'README.ru.md':'README.md')+'">README</a></p>';nav.replaceChildren()}}

async function settleArticleImages(){
  const images=[...content.querySelectorAll('img')];
  await Promise.race([
    Promise.allSettled(images.map(image=>image.decode())),
    new Promise(resolve=>setTimeout(resolve,650))
  ]);
}

function sectionId(hash){
  try{return decodeURIComponent(hash.slice(1))}
  catch{return ''}
}

function restoreSection(){
  navigationTargetId=null;
  const target=headings.find(heading=>heading.id===sectionId(location.hash));
  if(target){
    target.scrollIntoView({block:'start',behavior:'instant'});
    setActiveNav(target.id);
  }else{
    if(location.hash){
      const url=new URL(location.href);
      url.hash='';
      history.replaceState(null,'',url);
    }
    window.scrollTo({top:0,behavior:'instant'});
    updateNav();
  }
}

function switchLanguage(next){
  if(next===language)return;
  const url=new URL(location.href);
  url.searchParams.set('lang',next);
  translatedSection=headings.findIndex(heading=>heading.id===sectionId(location.hash));
  url.hash='';
  history.pushState(null,'',url);
  search.value='';
  show(next);
}

function prepareArticle(){
  const toc=[...content.querySelectorAll('h2')].find(heading=>heading.id==='contents'||heading.id==='содержание');
  let element=toc;
  while(element){
    const next=element.nextElementSibling;
    element.remove();
    if(next?.tagName==='H2')break;
    element=next;
  }
  content.querySelectorAll('img').forEach(img=>{
    if(img.closest('a'))return;
    const link=document.createElement('a');
    link.className='screenshot';
    link.href=img.getAttribute('src');
    link.target='_blank';
    link.rel='noopener';
    img.replaceWith(link);
    link.append(img);
  });
}

content.addEventListener('click',event=>{
  const link=event.target.closest('a');
  if(!link||event.ctrlKey||event.metaKey||event.shiftKey||event.altKey)return;
  const href=link.getAttribute('href');
  if(href==='README.md'||href==='README.ru.md'){
    event.preventDefault();
    switchLanguage(href==='README.ru.md'?'ru':'en');
    return;
  }
  const heading=href?.startsWith('#')&&headings.find(item=>item.id===sectionId(link.hash));
  if(heading)navigateToHeading(heading,link,event);
});

let initialLanguage;
let pendingInitialAnchor='';
function languageFromUrl(fallback){
  const requested=new URL(location.href).searchParams.get('lang');
  if(requested==='en'||requested==='ru')return requested;
  if(location.hash)return /[а-яё]/i.test(sectionId(location.hash))?'ru':'en';
  return fallback;
}

if('scrollRestoration' in history)history.scrollRestoration='manual';
window.addEventListener('popstate',()=>{
  const next=languageFromUrl(initialLanguage);
  if(next!==language)show(next);
  else restoreSection();
});

buttons.en.addEventListener('click',()=>switchLanguage('en'));buttons.ru.addEventListener('click',()=>switchLanguage('ru'));menu.addEventListener('click',toggleMenu);backdrop.addEventListener('click',closeMenu);search.addEventListener('input',filter);search.addEventListener('keydown',e=>{if(e.key==='Enter')nav.querySelector('.navlink:not([hidden])')?.click();if(e.key==='Escape'){search.value='';filter();if(!document.body.classList.contains('nav-open'))search.blur()}});window.addEventListener('scroll',updateNav,{passive:true});window.addEventListener('scrollend',()=>{if(!navigationTargetId)return;const target=document.getElementById(navigationTargetId);const headerHeight=document.querySelector('header').getBoundingClientRect().height;if(target&&(Math.abs(target.getBoundingClientRect().top-headerHeight-12)<=14||innerHeight+scrollY>=document.documentElement.scrollHeight-2)){navigationTargetId=null;updateNav()}});const cancelNavigation=()=>{if(navigationTargetId){navigationTargetId=null;updateNav()}};window.addEventListener('wheel',cancelNavigation,{passive:true});window.addEventListener('touchstart',cancelNavigation,{passive:true});window.addEventListener('resize',()=>{if(innerWidth>880)closeMenu()});document.addEventListener('keydown',e=>{if(['ArrowDown','ArrowUp','PageDown','PageUp','Home','End',' '].includes(e.key))cancelNavigation();if(e.key==='Escape')closeMenu()});let preferred='en';try{preferred=localStorage.getItem(preferencesKey+'language')||'en'}catch(e){}initialLanguage=languageFromUrl(preferred==='ru'?'ru':'en');
if(location.hash){
  pendingInitialAnchor=location.hash;
  const initialUrl=new URL(location.href);initialUrl.hash='';
  history.replaceState(null,'',initialUrl);
}
show(initialLanguage);

const appearance = document.documentElement.dataset;
const themeButton = document.querySelector('#preview-theme');
const accentButton = document.querySelector('#preview-accent');
const accents=['blue','sage','lavender'];
const options = new URLSearchParams(location.search);
function readAppearance(key, allowed, fallback) {
  const requested = options.get(key);
  if (allowed.includes(requested)) return requested;
  try {
    const stored = localStorage.getItem(preferencesKey+key);
    if (allowed.includes(stored)) return stored;
  } catch {}
  return fallback;
}
function remember(key, value) {
  try { localStorage.setItem(preferencesKey+key, value); } catch {}
}
appearance.theme = readAppearance('theme',['dark','light'],'dark');
appearance.accent = readAppearance('accent',['blue','sage','lavender'],'blue');

const strings = {
  ru:{light:'Включить светлую тему',dark:'Включить тёмную тему',accent:'Цветовой акцент',colors:['Голубой','Шалфейный','Лавандовый']},
  en:{light:'Use light theme',dark:'Use dark theme',accent:'Accent color',colors:['Blue','Sage','Lavender']}
};
function syncLabels() {
  const copy = strings[document.documentElement.lang];
  const action = copy[appearance.theme==='dark'?'light':'dark'];
  themeButton.setAttribute('aria-label',action);
  themeButton.title=action;
  const current=accents.indexOf(appearance.accent);
  const next=(current+1)%accents.length;
  const label=copy.accent+' · '+copy.colors[current]+' → '+copy.colors[next];
  accentButton.setAttribute('aria-label',label);
  accentButton.title=label;
}
themeButton.addEventListener('click',()=>{
  appearance.theme=appearance.theme==='dark'?'light':'dark';
  remember('theme',appearance.theme);
  syncLabels();
});
function advanceAccent(){
  appearance.accent=accents[(accents.indexOf(appearance.accent)+1)%accents.length];
  remember('accent',appearance.accent);
  syncLabels();
}
function spinFlower(){
  if(accentButton.getAttribute('aria-disabled')==='true')return;
  if(matchMedia('(prefers-reduced-motion: reduce)').matches){
    advanceAccent();
    return;
  }
  accentButton.setAttribute('aria-disabled','true');
  const animation=accentButton.querySelector('.flower').animate([
    {transform:'rotate(0deg)',filter:'blur(0px)',offset:0,easing:'cubic-bezier(.5,0,.8,.7)'},
    {transform:'rotate(108deg)',filter:'blur(.20px)',offset:.22,easing:'linear'},
    {transform:'rotate(585deg)',filter:'blur(.5px)',offset:.70,easing:'cubic-bezier(.15,.7,.28,1)'},
    {transform:'rotate(720deg)',filter:'blur(0px)',offset:1}
  ],{duration:540});
  let changed=false;
  function applyOnFastFrame(){
    if(changed||animation.playState==='idle')return;
    if(animation.currentTime>=235){
      advanceAccent();
      changed=true;
    }else if(animation.playState==='running'){
      requestAnimationFrame(applyOnFastFrame);
    }
  }
  requestAnimationFrame(applyOnFastFrame);
  animation.finished.then(()=>{
    if(!changed){
      changed=true;
      advanceAccent();
    }
    accentButton.removeAttribute('aria-disabled');
  },()=>{
    accentButton.removeAttribute('aria-disabled');
  });
}
accentButton.addEventListener('click',spinFlower);
new MutationObserver(syncLabels).observe(document.documentElement,{attributes:true,attributeFilter:['lang']});
syncLabels();
const rabbit = document.querySelector('.site-rabbit');
const rabbitSprite = rabbit?.querySelector('.rabbit');
const motion = matchMedia('(prefers-reduced-motion: reduce)');
let animation=0, level=0, previous=0, pressedAt=-Infinity, hovering=false, focused=false;
function drawRabbit(now) {
  const age=now-pressedAt;
  const target=hovering||focused||age<225?1:0;
  const elapsed=Math.min(40,now-previous);
  previous=now;
  level=motion.matches?target:Math.max(0,Math.min(1,level+(target?elapsed/280:-elapsed/240)));
  const frame=age>=0&&age<215?24+Math.round(11*Math.sin(Math.PI*age/215)):Math.round(level*24);
  rabbitSprite.style.backgroundPosition=(frame%6)*20+'% '+Math.floor(frame/6)*20+'%';
  animation=level!==target||age<225?requestAnimationFrame(drawRabbit):0;
}
function wakeRabbit() {
  if (!animation) {
    previous=performance.now();
    animation=requestAnimationFrame(drawRabbit);
  }
}
rabbit.addEventListener('pointerenter',event=>{if(event.pointerType!=='touch'){hovering=true;wakeRabbit()}});
rabbit.addEventListener('pointerleave',()=>{hovering=false;wakeRabbit()});
rabbit.addEventListener('focus',()=>{focused=rabbit.matches(':focus-visible');wakeRabbit()});
rabbit.addEventListener('blur',()=>{focused=false;wakeRabbit()});
rabbit.addEventListener('click',event=>{
  if(event.ctrlKey||event.metaKey||event.shiftKey||event.altKey||motion.matches||event.defaultPrevented)return;
  event.preventDefault();
  if(pressedAt>-Infinity)return;
  const rise=(1-level)*280;
  pressedAt=performance.now()+rise;
  wakeRabbit();
  setTimeout(()=>location.assign(rabbit.href),rise+225);
});
