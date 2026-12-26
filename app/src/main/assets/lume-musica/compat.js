// Inicializado antes do player para mostrar inclusive erros de sintaxe no WebView antigo.
(function () {
  'use strict';
  var shown = false;
  function notify(message) {
    if (shown) return;
    shown = true;
    if (window.LumeMusic && window.LumeMusic.error) {
      window.LumeMusic.error(String(message).slice(0, 360));
    } else {
      var box = document.createElement('div');
      box.setAttribute('style','position:fixed;left:6%;right:6%;top:12%;background:#183050;padding:24px;z-index:500;color:white;font:20px sans-serif');
      box.textContent = message;
      document.body.appendChild(box);
    }
    setTimeout(function () { shown=false; }, 4000);
  }
  window.onerror=function(msg,src,line,col,err) {
    if (!line && window.LumeMusic) { setTimeout(function(){notify("ScriptError • WebView não informou a linha.");},300); return; }
    notify((err && err.name ? err.name+' • ' : '') + msg + ' (linha '+line+')');
  };
  window.addEventListener('unhandledrejection',function(e) {
    if (e.reason && e.reason.name !== 'AbortError') notify(String(e.reason));
  });
  if (!Object.assign) Object.assign=function(dst) {
    for(var i=1;i<arguments.length;i++) {
      var src=arguments[i];
      if(src) for(var k in src) if(Object.prototype.hasOwnProperty.call(src,k)) dst[k]=src[k];
    }
    return dst;
  };
  if (!Array.from) Array.from=function(src,fn) {
    var out=[];
    for(var i=0;i<src.length;i++) out.push(fn?fn(src[i],i):src[i]);
    return out;
  };
  if (!Array.prototype.includes) Array.prototype.includes=function(v){return this.indexOf(v)!==-1;};
  if (!String.prototype.includes) String.prototype.includes=function(v){return this.indexOf(v)!==-1;};
  if (!String.prototype.startsWith) String.prototype.startsWith=function(v){return this.indexOf(v)===0;};
  if (!Number.isFinite) Number.isFinite=function(n){return typeof n==='number' && isFinite(n);};
  if (!Element.prototype.matches) Element.prototype.matches=Element.prototype.webkitMatchesSelector;
  if (!Element.prototype.closest) Element.prototype.closest=function(selector){
    var node=this;
    while(node&&node.nodeType===1) {
      if(node.matches(selector)) return node;
      node=node.parentElement;
    }
    return null;
  };
  if (!window.CSS || !CSS.supports || !CSS.supports('color','var(--c)')) {
    document.documentElement.classList.add('old-vars');
  }
  var box=document.createElement('div');
  box.style.cssText='position:absolute;display:flex;flex-direction:column;row-gap:1px;visibility:hidden';
  box.appendChild(document.createElement('div'));box.appendChild(document.createElement('div'));
  document.body.appendChild(box);
  if (box.scrollHeight!==1) document.documentElement.classList.add('old-gap');
  document.body.removeChild(box);
})();
