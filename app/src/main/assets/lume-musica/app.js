// Gerado de tools/musica/player.js. Edite o original.
'use strict';

function _regenerator() { /*! regenerator-runtime -- Copyright (c) 2014-present, Facebook, Inc. -- license (MIT): https://github.com/babel/babel/blob/main/packages/babel-helpers/LICENSE */ var e, t, r = "function" == typeof Symbol ? Symbol : {}, n = r.iterator || "@@iterator", o = r.toStringTag || "@@toStringTag"; function i(r, n, o, i) { var c = n && n.prototype instanceof Generator ? n : Generator, u = Object.create(c.prototype); return _regeneratorDefine2(u, "_invoke", function (r, n, o) { var i, c, u, f = 0, p = o || [], y = !1, G = { p: 0, n: 0, v: e, a: d, f: d.bind(e, 4), d: function d(t, r) { return i = t, c = 0, u = e, G.n = r, a; } }; function d(r, n) { for (c = r, u = n, t = 0; !y && f && !o && t < p.length; t++) { var o, i = p[t], d = G.p, l = i[2]; r > 3 ? (o = l === n) && (u = i[(c = i[4]) ? 5 : (c = 3, 3)], i[4] = i[5] = e) : i[0] <= d && ((o = r < 2 && d < i[1]) ? (c = 0, G.v = n, G.n = i[1]) : d < l && (o = r < 3 || i[0] > n || n > l) && (i[4] = r, i[5] = n, G.n = l, c = 0)); } if (o || r > 1) return a; throw y = !0, n; } return function (o, p, l) { if (f > 1) throw TypeError("Generator is already running"); for (y && 1 === p && d(p, l), c = p, u = l; (t = c < 2 ? e : u) || !y;) { i || (c ? (c > 1 && (G.n = c < 3 ? -1 : u), d(c, u)) : G.v = u); try { if (f = 2, i) { if (c || (o = "next"), t = i[o]) { if (!(t = t.call(i, u))) throw TypeError("iterator result is not an object"); if (!t.done) return t; u = t.value, c < 2 && (c = 0); } else 1 === c && (t = i.return) && t.call(i), c < 2 && (u = TypeError("The iterator does not provide a '" + o + "' method"), c = 1); i = e; } else if ((t = (y = G.n < 0) ? u : r.call(n, G)) !== a) break; } catch (t) { i = e, c = 1, u = t; } finally { f = 1; } } return { value: t, done: y }; }; }(r, o, i), !0), u; } var a = {}; function Generator() {} function GeneratorFunction() {} function GeneratorFunctionPrototype() {} t = Object.getPrototypeOf; var c = [][n] ? t(t([][n]())) : (_regeneratorDefine2(t = {}, n, function () { return this; }), t), u = GeneratorFunctionPrototype.prototype = Generator.prototype = Object.create(c); function f(e) { return Object.setPrototypeOf ? Object.setPrototypeOf(e, GeneratorFunctionPrototype) : (e.__proto__ = GeneratorFunctionPrototype, _regeneratorDefine2(e, o, "GeneratorFunction")), e.prototype = Object.create(u), e; } return GeneratorFunction.prototype = GeneratorFunctionPrototype, _regeneratorDefine2(u, "constructor", GeneratorFunctionPrototype), _regeneratorDefine2(GeneratorFunctionPrototype, "constructor", GeneratorFunction), GeneratorFunction.displayName = "GeneratorFunction", _regeneratorDefine2(GeneratorFunctionPrototype, o, "GeneratorFunction"), _regeneratorDefine2(u), _regeneratorDefine2(u, o, "Generator"), _regeneratorDefine2(u, n, function () { return this; }), _regeneratorDefine2(u, "toString", function () { return "[object Generator]"; }), (_regenerator = function _regenerator() { return { w: i, m: f }; })(); }
function _regeneratorDefine2(e, r, n, t) { var i = Object.defineProperty; try { i({}, "", {}); } catch (e) { i = 0; } _regeneratorDefine2 = function _regeneratorDefine(e, r, n, t) { function o(r, n) { _regeneratorDefine2(e, r, function (e) { return this._invoke(r, n, e); }); } r ? i ? i(e, r, { value: n, enumerable: !t, configurable: !t, writable: !t }) : e[r] = n : (o("next", 0), o("throw", 1), o("return", 2)); }, _regeneratorDefine2(e, r, n, t); }
function _extends() { return _extends = Object.assign ? Object.assign.bind() : function (n) { for (var e = 1; e < arguments.length; e++) { var t = arguments[e]; for (var r in t) ({}).hasOwnProperty.call(t, r) && (n[r] = t[r]); } return n; }, _extends.apply(null, arguments); }
function _createForOfIteratorHelperLoose(r, e) { var t = "undefined" != typeof Symbol && r[Symbol.iterator] || r["@@iterator"]; if (t) return (t = t.call(r)).next.bind(t); if (Array.isArray(r) || (t = _unsupportedIterableToArray(r)) || e && r && "number" == typeof r.length) { t && (r = t); var o = 0; return function () { return o >= r.length ? { done: !0 } : { done: !1, value: r[o++] }; }; } throw new TypeError("Invalid attempt to iterate non-iterable instance.\nIn order to be iterable, non-array objects must have a [Symbol.iterator]() method."); }
function _unsupportedIterableToArray(r, a) { if (r) { if ("string" == typeof r) return _arrayLikeToArray(r, a); var t = {}.toString.call(r).slice(8, -1); return "Object" === t && r.constructor && (t = r.constructor.name), "Map" === t || "Set" === t ? Array.from(r) : "Arguments" === t || /^(?:Ui|I)nt(?:8|16|32)(?:Clamped)?Array$/.test(t) ? _arrayLikeToArray(r, a) : void 0; } }
function _arrayLikeToArray(r, a) { (null == a || a > r.length) && (a = r.length); for (var e = 0, n = Array(a); e < a; e++) n[e] = r[e]; return n; }
function asyncGeneratorStep(n, t, e, r, o, a, c) { try { var i = n[a](c), u = i.value; } catch (n) { return void e(n); } i.done ? t(u) : Promise.resolve(u).then(r, o); }
function _asyncToGenerator(n) { return function () { var t = this, e = arguments; return new Promise(function (r, o) { var a = n.apply(t, e); function _next(n) { asyncGeneratorStep(a, r, o, _next, _throw, "next", n); } function _throw(n) { asyncGeneratorStep(a, r, o, _next, _throw, "throw", n); } _next(void 0); }); }; }
var $ = function $(s, root) {
  if (root === void 0) {
    root = document;
  }
  return root.querySelector(s);
};
var $$ = function $$(s, root) {
  if (root === void 0) {
    root = document;
  }
  return Array.from(root.querySelectorAll(s));
};
var app = $('#app'),
  modal = $('#popup'),
  view = $('#view'),
  audio = $('#audio');
var showing = true,
  dirtySong = false;
var paths = {
  lume: 'M9 18V6l11-2v12M9 9l11-2M9 18a3 3 0 1 1-6 0 3 3 0 1 1 6 0M20 16a3 3 0 1 1-6 0 3 3 0 1 1 6 0',
  file: 'M4 5.5a2 2 0 0 1 2-2h4l2.6 3H20a2 2 0 0 1 2 2v10a2 2 0 0 1-2 2H4a2 2 0 0 1-2-2v-11a2 2 0 0 1 2-2ZM9 13.5h6m-3-3v6',
  moon: 'M21.3 14.5A9.5 9.5 0 0 1 9.5 2.7 9.5 9.5 0 1 0 21.3 14.5Z',
  timer: 'M3.4 13.6a8.6 8.6 0 1 1 17.2 0 8.6 8.6 0 0 1-17.2 0ZM12 5V2M9 2h6m-3 11.5 3-4',
  equalizer: 'M3 9v6m4-9v12m5-15v18m5-14v10m4-8v6',
  home: 'M3 9.6 11 3a1.6 1.6 0 0 1 2 0l8 6.6v10.1c0 .8-.6 1.3-1.4 1.3H15v-6.4h-6V21H4.4c-.8 0-1.4-.5-1.4-1.3Z',
  search: 'M18.6 10.6a8 8 0 1 1-16 0 8 8 0 1 1 16 0ZM16.5 16.5l5 5',
  library: 'M3 3v18M8 3v18M13.5 4l6 17',
  more: 'M5 12h.02M12 12h.02M19 12h.02',
  back: 'M20 12H4m7 7-7-7 7-7',
  plus: 'M12 4v16M4 12h16',
  check: 'M4 12.5 9.4 18 20 6.5',
  close: 'M5 5l14 14M19 5 5 19',
  left: 'm14.8 5.5-6.5 6.5 6.5 6.5',
  right: 'm9.2 5.5 6.5 6.5-6.5 6.5',
  play: 'M5.5 4.2c0-1.35 1.4-2.1 2.6-1.42l13.1 7.8c1.1.67 1.1 2.17 0 2.84l-13.1 7.8c-1.2.68-2.6-.07-2.6-1.42Z',
  pause: 'M5 4a1 1 0 0 1 1-1h3a1 1 0 0 1 1 1v16a1 1 0 0 1-1 1H6a1 1 0 0 1-1-1Zm9 0a1 1 0 0 1 1-1h3a1 1 0 0 1 1 1v16a1 1 0 0 1-1 1h-3a1 1 0 0 1-1-1Z',
  heart: 'M20.8 5.8a5.6 5.6 0 0 0-8 0l-.8.9-.8-.9a5.6 5.6 0 0 0-8 7.9L12 22l8.8-8.3a5.6 5.6 0 0 0 0-7.9Z',
  next: 'M4 4.5c0-1.1.93-1.6 1.85-1.03L18 10.78V4.16c0-.7.45-1.12 1.08-1.12h.84c.63 0 1.08.42 1.08 1.12v15.68c0 .7-.45 1.12-1.08 1.12h-.84c-.63 0-1.08-.42-1.08-1.12v-6.62L5.85 20.53c-.92.57-1.85.07-1.85-1.03Z',
  shuffle: 'M2 6h2.8c4.5 0 5.3 12 12 12H22m-3.4-3.3L22 18l-3.4 3.3M2 18h2.8c1.7 0 3.3-2 4.1-3.4M14 8.9c1.3-2 2-2.9 4.2-2.9H22m-3.4-3.3L22 6l-3.4 3.3',
  repeat: 'M3 11V9a4 4 0 0 1 4-4h13l-3-3m3 3-3 3M21 13v2a4 4 0 0 1-4 4H4l3 3M4 19l3-3',
  volume: 'M3 9v6h4l5 4.5v-15L7 9Zm13-.5a5.3 5.3 0 0 1 0 7m3-10.3a9.75 9.75 0 0 1 0 13.6',
  mute: 'M3 9v6h4l5 4.5v-15L7 9Zm13 1 5 5m0-5-5 5',
  queue: 'M3 4h18v5H3zM3 14.5h18M3 20h13',
  expand: 'M4 9V4h5M15 4h5v5M20 15v5h-5M9 20H4v-5',
  shrink: 'M4 9h5V4M15 4v5h5M20 15h-5v5M9 20v-5H4',
  clock: 'M21.5 12a9.5 9.5 0 1 1-19 0 9.5 9.5 0 0 1 19 0ZM12 6v6l4 2',
  listAdd: 'M3 5h15M3 11h9M3 17h7m7-5v9m-4.5-4.5h9',
  keyboard: 'M2 5h20v14H2zM6 9h.1M10 9h.1M14 9h.1M18 9h.1M7 14.5h10',
  erase: 'M8 5h14v14H8l-6-7ZM12 10l4 4m0-4-4 4',
  edit: 'M4 20l5-1L21 7l-4-4L5 15ZM14 6l4 4',
  motion: 'M2 6h10M3 12h8m-6 6h7m-3-6a6.5 6.5 0 1 0 13 0 6.5 6.5 0 1 0-13 0'
};
function ico(name, solid) {
  if (solid === void 0) {
    solid = false;
  }
  var reverse = name === 'previous';
  if (reverse) name = 'next';
  var filled = solid || ['play', 'pause', 'next'].includes(name);
  return '<svg aria-hidden="true" viewBox="0 0 24 24" fill="' + (filled ? 'currentColor' : 'none') + '" stroke="' + (filled ? 'none' : 'currentColor') + '" stroke-width="' + (name === 'more' ? 3.8 : name === 'library' ? 2.55 : 2) + '" stroke-linecap="round" stroke-linejoin="round"><path ' + (reverse ? 'transform="translate(24 0) scale(-1 1)"' : '') + ' d="' + paths[name] + '"/></svg>';
}
$$('[data-icon]').forEach(function (el) {
  return el.outerHTML = ico(el.dataset.icon, el.dataset.icon === 'home');
});
var songs = [{
  name: 'Horizonte',
  by: 'Kairo',
  genre: 'R&B',
  len: 24,
  color: '38 130 159',
  bg: '#080f17',
  pos: '88%'
}, {
  name: 'Teu Sinal',
  by: 'Lia Rosa',
  genre: 'Pop',
  len: 24,
  color: '196 36 91',
  bg: '#160911',
  pos: '77%'
}, {
  name: 'Na Laje',
  by: 'Nilo',
  genre: 'Trap',
  len: 24,
  color: '152 147 142',
  bg: '#111214',
  pos: '50%'
}, {
  name: 'Maré Mansa',
  by: 'Duo Sal',
  genre: 'MPB',
  len: 26,
  color: '215 103 33',
  bg: '#170e0a',
  pos: '81%'
}, {
  name: 'Orbital',
  by: 'Vértice',
  genre: 'Eletrônica',
  len: 25,
  color: '73 76 225',
  bg: '#080d1c',
  pos: '86%'
}, {
  name: 'Luzes Lilás',
  by: 'Nuvem 7',
  genre: 'Lo-fi',
  len: 24,
  color: '145 74 186',
  bg: '#12091c',
  pos: '75%'
}];
var albums = [['Daily Mix 1', [0, 1, 2, 4]], ['Pop Brasil', [1, 0, 3]], ['Trap BR', [2, 0, 5]], ['Vibra Leve', [3, 5, 0]], ['Eletro', [4, 1, 2]], ['Chill Hits', [5, 0, 3]], ['No Repeat', [0, 4, 1, 2, 5]], ['Café & Som', [3, 5, 1]], ['Radar', [4, 2, 1, 5, 0, 3]]].map(function (pair) {
  return {
    name: pair[0],
    ids: pair[1]
  };
});
var features = [0, 1, 4, 3];
var all = songs.map(function (_, i) {
  return i;
});
var trendingIds = [],
  online = false;
var heroArt = function heroArt(i) {
    return 'media/destaque' + i + '.webp';
  },
  mixArt = function mixArt(i) {
    return 'media/mix' + i + '.webp';
  };
var localIds = [],
  demos = all.slice();
var artBig = function artBig(i) {
  return songs[i].cover || ([0, 1, 4, 3].includes(i) ? heroArt(i) : mixArt(i));
};
var artSmall = function artSmall(i) {
  return songs[i].coverSmall || artBig(i);
};
var art = artBig;
var imageObserver = window.IntersectionObserver ? new IntersectionObserver(function (entries) {
  entries.forEach(function (entry) {
    if (entry.intersectionRatio > 0) {
      var img = entry.target;
      img.src = img.dataset.src;
      imageObserver.unobserve(img);
    }
  });
}, {
  rootMargin: '100px'
}) : null;
function watchImages() {
  if (!imageObserver) return;
  imageObserver.disconnect();
  $$('img[data-src]').forEach(function (img) {
    if (!img.getAttribute('src')) imageObserver.observe(img);
  });
}
function imgUrl(src, lazy) {
  if (lazy === void 0) {
    lazy = false;
  }
  return (lazy && imageObserver ? 'data-src' : 'src') + '="' + esc(src) + '"';
}
var pic = function pic(i, cls) {
  if (cls === void 0) {
    cls = '';
  }
  return '<img class="' + cls + '" alt="" ' + imgUrl(artSmall(i)) + ' style="object-position:' + (songs[i].pos || '50%') + ' center">';
};
var cover = function cover(i, big, lazy) {
  if (lazy === void 0) {
    lazy = false;
  }
  return '<span class="cover"><img alt="" decoding="async" ' + imgUrl(big ? artBig(i) : artSmall(i), lazy) + ' style="object-position:' + (songs[i].pos || '50%') + ' center"></span>';
};
var meta = function meta(i) {
  return '<span class="trackText"><strong>' + esc(songs[i].name) + '</strong><small>' + esc(songs[i].by) + '</small></span>';
};
var key = 'liquid:tv:1';
var prefs = {
  likes: [1, 3],
  lists: [0, 5],
  listNames: null,
  likedOnline: [],
  visual: true,
  fadeControls: true,
  clock: true,
  reduced: false,
  volume: 72
};
try {
  Object.assign(prefs, JSON.parse(localStorage.getItem(key) || '{}'));
} catch (e) {}
if (!Array.isArray(prefs.listNames)) prefs.listNames = (prefs.lists || []).map(function (i) {
  return albums[i] && albums[i].name;
}).filter(Boolean);
if (!Array.isArray(prefs.likedOnline)) prefs.likedOnline = [];
var store = function store() {
  try {
    localStorage.setItem(key, JSON.stringify(Object.assign({}, prefs, {
      likes: prefs.likes.filter(function (i) {
        return demos.includes(i);
      }),
      likedOnline: prefs.likes.filter(function (i) {
        return songs[i] && songs[i].extId;
      }).map(function (i) {
        return serializeSong(songs[i]);
      })
    })));
  } catch (e) {}
};
var hero = 0,
  current = 0,
  queue = [].concat(all),
  cursor = 0,
  random = false,
  _repeat = 0,
  page = 'home',
  prevPage = 'home',
  filter = 'all',
  query = '',
  timer,
  popup = '',
  listId = 0,
  restoreFocus = null,
  returnFocus = null,
  seq = 0,
  lastVolume = prefs.volume || 72;
var playing = function playing() {
  return !audio.paused && !audio.ended;
};
var fmt = function fmt(n) {
  return Math.floor(n / 60) + ':' + ('0' + Math.floor(n % 60)).slice(-2);
};
var esc = function esc(s) {
  return String(s).replace(/&/g, '&amp;').replace(/</g, '&lt;').replace(/>/g, '&gt;').replace(/"/g, '&quot;');
};
function toast(s) {
  if (!visiblePage()) {
    if (window.LumeMusic && LumeMusic.notice) LumeMusic.notice(String(s));
    return;
  }
  var e = $('#toast');
  clearTimeout(timer);
  e.textContent = s;
  e.classList.add('show');
  timer = setTimeout(function () {
    return e.classList.remove('show');
  }, 1900);
}
function setButton(el, text, html, on) {
  el.setAttribute('aria-label', text);
  if (el._html !== html) {
    el.innerHTML = html;
    el._html = html;
  }
  if (on != null) el.setAttribute('aria-pressed', String(on));
}
function time() {
  var d = new Date();
  $('#clock').textContent = ('0' + d.getHours()).slice(-2) + ':' + ('0' + d.getMinutes()).slice(-2);
  $('#clock').hidden = !prefs.clock;
}
function moveLens() {
  var n = $('nav [aria-current]'),
    l = $('.lens');
  l.style.width = n.offsetWidth + 'px';
  l.style.transform = 'translateX(' + (n.offsetLeft - l.offsetLeft) + 'px)';
}
// Uma amostra da capa por troca de faixa substitui o desfoque animado de tela inteira.
function sampleCover(img) {
  var c = $('#wash').getContext('2d');
  if (!c) return;
  c.clearRect(0, 0, 24, 14);
  c.globalAlpha = .42;
  for (var i = -1; i <= 1; i++) for (var j = -1; j <= 1; j++) c.drawImage(img, i - 1, j - 1, 26, 16);
}
function sceneFor(i) {
  var root = $('#scenery'),
    current = $('.current', root);
  if (current && +current.dataset.song === i) {
    $$('.scene', root).forEach(function (old) {
      if (old !== current) root.removeChild(old);
    });
    return;
  }
  var img = new Image();
  img.className = 'scene';
  img.alt = '';
  img.dataset.song = i;
  img.onload = function () {
    if (img.parentNode !== root) return;
    sampleCover(img);
    if (current) current.classList.remove('current');
    img.classList.add('current');
    clearTimeout(sceneTimer);
    sceneTimer = setTimeout(function () {
      if (current && current.parentNode === root) root.removeChild(current);
    }, 820);
  };
  img.onerror = function () {
    if (img.parentNode === root) root.removeChild(img);
  };
  $$('.scene', root).forEach(function (old) {
    if (old !== current) root.removeChild(old);
  });
  root.appendChild(img);
  img.src = artBig(i);
}
var sceneTimer;
function tint(s) {
  app.style.setProperty('--halo', s.color.split(' ').join(','));
  app.style.setProperty('--fade', s.bg);
}
function goHero(i) {
  hero = i;
  if (page !== 'player') sceneFor(i);
  $$('#pages button').forEach(function (el) {
    if (+el.dataset.hero === i) el.setAttribute('aria-current', 'true');else el.removeAttribute('aria-current');
  });
  var s = songs[i];
  if (page !== 'player') tint(s);
  var d = $('#details');
  d.classList.remove('enter');
  d.innerHTML = '<h1>' + esc(s.name) + '</h1><div class="meta">' + pic(i) + '<strong>' + esc(s.by) + '</strong><i class="sep"></i>' + '<span class="genre">' + esc(s.genre || 'Single') + '</span><i class="sep"></i><span class="kind">' + (s.preview ? 'Prévia 30s' : s.source ? 'Completa' : 'Local') + '</span>' + '</div>';
  void d.offsetWidth;
  d.classList.add('enter');
  sync();
}
function tile(i) {
  return '<button class="art" data-mix="' + i + '" aria-label="Abrir playlist ' + esc(albums[i].name) + '"><img decoding="async" ' + imgUrl(albums[i].cover || mixArt(i), i > 5) + ' alt="">' + ico('lume') + '<span class="peek">' + ico('library') + '</span></button>';
}
function slide(dir) {
  var row = $('#strip');
  if (row.children.length < 2) return;
  var step = row.children[1].offsetLeft - row.children[0].offsetLeft,
    max = row.scrollWidth - row.clientWidth;
  var x = dir > 0 && row.scrollLeft >= max - 3 ? 0 : dir < 0 && row.scrollLeft < 3 ? max : row.scrollLeft + dir * step * 3;
  if (row.scrollTo) row.scrollTo({
    left: x,
    behavior: prefs.reduced ? 'instant' : 'smooth'
  });else row.scrollLeft = x;
}
function nextLabel() {
  var label = $('#leanNext');
  if (!label) return;
  var next = queue[cursor + 1] != null ? queue[cursor + 1] : _repeat === 1 ? queue[0] : undefined;
  label.textContent = sleepUntil === -1 ? 'Pausa no fim da faixa' : _repeat === 2 ? 'Repetir faixa' : next != null ? 'A seguir · ' + songs[next].name : '';
}
function sync() {
  if (!visiblePage()) return;
  nextLabel();
  app.classList.toggle('onair', playing());
  var run = playing(),
    active = current === hero && run;
  setButton($('#heroPlay'), active ? 'Pausar' : 'Ouvir agora', ico(active ? 'pause' : 'play') + (active ? 'Pausar' : 'Ouvir agora'));
  setButton($('#play'), run ? 'Pausar música' : 'Reproduzir música', ico(run ? 'pause' : 'play'));
  var liked = prefs.likes.includes(current),
    kept = prefs.likes.includes(hero);
  if ($('#bigHeart')) setButton($('#bigHeart'), liked ? 'Remover das curtidas' : 'Adicionar às curtidas', ico('heart', liked), liked);
  setButton($('#saveHero'), kept ? 'Remover dos favoritos' : 'Salvar na biblioteca', ico(kept ? 'check' : 'plus'), kept);
  setButton($('#saveSong'), liked ? 'Remover dos favoritos' : 'Curtir música', ico('heart', liked), liked);
  $('#shuffle').setAttribute('aria-pressed', String(random));
  setButton($('#repeat'), ['Ativar repetição', 'Repetir uma música', 'Desativar repetição'][_repeat], ico('repeat') + (_repeat === 2 ? '<b>1</b>' : ''), !!_repeat);
  $$('[data-index]').forEach(function (el) {
    var isCurrent = el.dataset.context === 'queue' ? +el.dataset.position === cursor : +el.dataset.index === current;
    el.classList.toggle('current', isCurrent);
    var flag = isCurrent && run;
    if (el._playing !== flag) {
      $('.rowStatus', el).innerHTML = ico(flag ? 'pause' : 'play');
      el._playing = flag;
    }
  });
  $$('[data-like]').forEach(function (el) {
    var on = prefs.likes.includes(+el.dataset.like);
    setButton(el, on ? 'Descurtir ' + songs[+el.dataset.like].name : 'Curtir ' + songs[+el.dataset.like].name, ico('heart', on), on);
  });
  if ($('#albumPlay')) {
    var running = run && queueName === albums[listId].name;
    $('#albumPlay').innerHTML = ico(running ? 'pause' : 'play') + (running ? 'Pausar' : 'Ouvir');
  }
}
var queueName = 'Destaques',
  originalQueue = [].concat(all);
var timeKey = '';
var timeBar = $('#progress'),
  elapsed = $('#elapsed'),
  durationLabel = $('#duration');
function updateTime() {
  if (!visiblePage()) return;
  var duration = Number.isFinite(audio.duration) && audio.duration > 0 ? audio.duration : songs[current].len || 1,
    n = audio.currentTime || 0;
  var progress = 100 * n / duration + '%';
  var lean = $('#leanProgress');
  if (lean) {
    if (document.documentElement.classList.contains('old-vars')) lean.style.background = 'linear-gradient(90deg,white ' + progress + ',rgba(255,255,255,.25) ' + progress + ')';else lean.style.setProperty('--time', progress);
  }
  if (+timeBar.max !== duration) timeBar.max = duration;
  timeBar.value = n;
  timeBar.style.setProperty('--pct', progress);
  var stamp = Math.floor(n) + '/' + Math.round(duration) + '/' + current;
  if (stamp === timeKey) return;
  timeKey = stamp;
  var left = fmt(n),
    right = fmt(Math.round(duration));
  if (lean) $('#leanTime').textContent = left + ' / ' + right;
  timeBar.setAttribute('aria-valuetext', left + ' de ' + right);
  elapsed.textContent = left;
  durationLabel.textContent = right;
}
function setVolume(n) {
  prefs.volume = n;
  if (n > 0) lastVolume = n;
  audio.volume = n / 100;
  audio.muted = !n;
  $('#volume').value = n;
  $('#volume').style.setProperty('--pct', n + '%');
  setButton($('#speaker'), n ? 'Silenciar' : 'Ativar som', ico(n ? 'volume' : 'mute'));
  store();
}
function start() {
  var t = ++seq;
  userStarted = true;
  if (page === 'player') enableMeter();
  var failed = function failed(e) {
    if (t === seq && e.name !== 'AbortError') toast('Reprodução • ' + e.name + '. Tente novamente.');
  };
  try {
    var play = audio.play();
    if (play && play.catch) play.catch(failed);
  } catch (e) {
    failed(e);
  }
}
function toggle() {
  if (playing()) {
    ++seq;
    audio.pause();
  } else start();
}
function paintSong() {
  dirtySong = false;
  var s = songs[current];
  setButton($('#now'), page === 'player' ? 'Recolher player' : 'Ver reprodução de ' + s.name, cover(current) + meta(current));
  timeKey = '';
  if (page === 'player') {
    var command = view.contains(document.activeElement) ? document.activeElement.dataset.do : null;
    playerView();
    if (command) focusOn($('[data-do="' + command + '"]', view));
  } else {
    updateTime();
    sync();
  }
  if (popup === 'queue') showQueue(false);
}
function loadSong(pos, auto) {
  if (auto === void 0) {
    auto = true;
  }
  if (pos < 0 || pos >= queue.length || !songs[queue[pos]]) return;
  ++seq;
  cursor = pos;
  current = queue[pos];
  var s = songs[current],
    src = s.file || audioPath(current);
  if (/^https:/.test(src)) audio.crossOrigin = 'anonymous';else audio.removeAttribute('crossorigin');
  audio.src = src;
  if (auto) start();
  if (visiblePage()) paintSong();else dirtySong = true;
  if ('mediaSession' in navigator && window.MediaMetadata) {
    try {
      navigator.mediaSession.metadata = new MediaMetadata({
        title: s.name,
        artist: s.by,
        album: s.album || queueName,
        artwork: s.source ? [{
          src: artSmall(current)
        }] : []
      });
    } catch (e) {
      console.warn('MediaMetadata', e.name);
    }
  }
}
function shuffled(ids) {
  var a = ids.slice();
  for (var j = a.length - 1; j > 0; j--) {
    var i = Math.floor(Math.random() * (j + 1));
    var _ref = [a[j], a[i]];
    a[i] = _ref[0];
    a[j] = _ref[1];
  }
  return a;
}
function startList(ids, pos, name) {
  if (pos === void 0) {
    pos = 0;
  }
  if (name === void 0) {
    name = 'Destaques';
  }
  if (!ids.length) return;
  originalQueue = ids.slice();
  queueName = name;
  if (random) {
    queue = [ids[pos]].concat(shuffled(ids.filter(function (_, n) {
      return n !== pos;
    })));
    pos = 0;
  } else queue = ids.slice();
  loadSong(pos);
}
function advance(delta, ended) {
  if (ended === void 0) {
    ended = false;
  }
  if (ended && sleepUntil === -1) {
    sleepNow();
    return;
  }
  if (ended && _repeat === 2) {
    audio.currentTime = 0;
    start();
    return;
  }
  if (ended && cursor === queue.length - 1 && !_repeat) {
    loadSong(0, false);
    return;
  }
  loadSong((cursor + delta + queue.length) % queue.length);
}
function flipShuffle() {
  random = !random;
  if (random) {
    queue = [current].concat(shuffled(queue.filter(function (_, i) {
      return i !== cursor;
    })));
    cursor = 0;
  } else {
    queue = originalQueue.slice();
    cursor = queue.indexOf(current);
  }
  sync();
  if (popup === 'queue') showQueue(false);
  toast(random ? 'Ordem aleatória ativada' : 'Ordem original');
}
function addToQueue(id) {
  queue.splice(cursor + 1, 0, id);
  originalQueue.splice(originalQueue.indexOf(current) + 1, 0, id);
  dismiss();
  nextLabel();
  toast('“' + songs[id].name + '” vai tocar a seguir');
}
function like(i) {
  var liked = prefs.likes.includes(i);
  prefs.likes = liked ? prefs.likes.filter(function (x) {
    return x !== i;
  }) : [i].concat(prefs.likes);
  store();
  toast(liked ? 'Removida das curtidas' : 'Salva em Músicas Curtidas');
  if (page === 'library') renderLibrary();
  sync();
}
function saveList(i) {
  var name = albums[i].name,
    kept = prefs.listNames.includes(name);
  prefs.listNames = kept ? prefs.listNames.filter(function (n) {
    return n !== name;
  }) : [name].concat(prefs.listNames);
  prefs.lists = albums.map(function (a, n) {
    return n;
  }).filter(function (n) {
    return prefs.listNames.includes(albums[n].name);
  });
  store();
  if (page === 'library') renderLibrary();
  albumButtons();
  toast(kept ? 'Playlist removida' : 'Playlist salva na biblioteca');
}
function trackRow(id, n, context) {
  var s = songs[id];
  var badge = s.preview ? '<span class="badge preview">Prévia 30s</span>' : s.source === 'audius' ? '<span class="badge full">Completa</span>' : '';
  return '<div class="row"><button class="trackRow" data-context="' + context + '" data-position="' + n + '" data-index="' + id + '" aria-label="' + esc(s.name) + ', ' + esc(s.by) + (s.preview ? ', prévia de 30 segundos' : '') + '">' + cover(id, false, true) + meta(id) + badge + '<span class="length">' + (s.len ? fmt(s.len) : '') + '</span><span class="rowStatus">' + ico('play') + '</span></button><button class="ctrl" data-like="' + id + '"></button></div>';
}
function trackRows(ids, context, offset) {
  return '<div class="rows">' + ids.map(function (id, n) {
    return trackRow(id, n + (offset || 0), context);
  }).join('') + '</div>';
}
function matches(s, q) {
  var normal = function normal(x) {
    return (x.normalize ? x.normalize('NFD') : x).replace(/[\u0300-\u036f]/g, '').toLowerCase().trim();
  };
  return normal(s).includes(normal(q));
}
function searchIds() {
  return all.filter(function (i) {
    return matches([songs[i].name, songs[i].by, songs[i].genre].join(' '), query);
  });
}
function grid(ids) {
  return '<div class="grid">' + ids.map(tile).join('') + '</div>';
}
function showResults() {
  var q = query.trim();
  cancelSearch();
  $('#clear').hidden = !query.length;
  if (!q) {
    var tracks = trendingIds.length ? trendingIds.slice(0, 12) : searchIds();
    searchOnlineIds = tracks.slice();
    var html = '<h3>' + (trendingIds.length ? 'Em alta no Audius · músicas completas' : 'Sugestões para você') + '</h3>' + trackRows(tracks, 'search');
    var lists = albums.map(function (_, i) {
      return i;
    });
    if (lists.length) html += '<h3>Playlists</h3>' + grid(lists);
    $('#results').innerHTML = html;
    watchImages();
    sync();
    return;
  }
  if (searchCache[q]) {
    searchSections = searchCache[q];
    lastQueryDone = q;
    renderSearchResults();
    return;
  }
  if (q !== lastQueryDone) {
    scheduleSearch(q);
    $('#results').innerHTML = '<div class="loadingNote"><span class="spin"></span>Buscando “' + esc(q) + '” no Audius e no iTunes…</div>';
    sync();
    return;
  }
  renderSearchResults();
}
function renderSearchResults() {
  var a = searchSections.audius,
    it = searchSections.itunes,
    lo = searchSections.local;
  searchOnlineIds = a.concat(it, lo);
  var html = '',
    off = 0;
  if (searchSections.detail) html += '<p class="srcNote">' + esc(searchSections.detail) + '</p>';else if (searchSections.partial) html += '<p class="srcNote">' + searchSections.partial + ' indisponível. Mostrando as outras fontes.</p>';else if (searchSections.error) html += '<p class="srcNote">Sem internet ou busca indisponível agora — mostrando só o que está neste aparelho.</p>';
  if (a.length) {
    html += '<h3>Músicas completas · Audius</h3>' + trackRows(a, 'search', off);
    off += a.length;
  }
  if (it.length) {
    html += '<h3>Famosas · iTunes (prévia de 30s)</h3>' + trackRows(it, 'search', off);
    off += it.length;
  }
  if (lo.length) {
    html += '<h3>Neste aparelho</h3>' + trackRows(lo, 'search', off);
    off += lo.length;
  }
  var lists = albums.map(function (_, i) {
    return i;
  }).filter(function (i) {
    return matches(albums[i].name, query);
  });
  if (lists.length) html += '<h3>Playlists</h3>' + grid(lists);
  $('#results').innerHTML = html || '<div class="empty"><h3>Nenhum resultado</h3><p>Tente outro nome de música ou artista.</p></div>';
  watchImages();
  sync();
}
function renderSearch() {
  view.innerHTML = '<div class="viewHead"><h2>Buscar</h2><div class="field glass">' + ico('search') + '<input id="query" type="search" autocomplete="off" placeholder="Músicas, artistas ou playlists" aria-label="Buscar músicas, artistas ou playlists" maxlength="60" value="' + esc(query) + '"><button class="ctrl" id="clear" data-do="clear" aria-label="Limpar busca">' + ico('close') + '</button><button class="ctrl" aria-label="Teclado na tela" data-do="keyboard">' + ico('keyboard') + '</button></div></div><div id="keyboard" hidden></div><div id="results"></div>';
  $('#query').oninput = function (e) {
    query = e.target.value;
    showResults();
  };
  showResults();
}
function keyboard() {
  var kb = $('#keyboard');
  kb.hidden = !kb.hidden;
  if (kb.hidden) {
    focusOn($('#query'));
    return;
  }
  kb.innerHTML = Array.from('ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789').map(function (c) {
    return '<button class="soft" data-key="' + c + '">' + c + '</button>';
  }).join('') + '<button class="soft wide" data-key=" ">Espaço</button><button class="soft wide" data-key="delete" aria-label="Apagar">' + ico('erase') + '</button><button class="soft wide" data-do="ok">OK</button>';
  focusOn($('button', kb));
}
function renderLibrary() {
  var savedAlbums = albums.map(function (a, i) {
    return i;
  }).filter(function (i) {
    return prefs.listNames.includes(albums[i].name);
  });
  var old = document.activeElement,
    liked = old && old.dataset ? old.dataset.like : undefined;
  var filters = ['Tudo', 'Músicas Curtidas', 'Playlists', 'Neste aparelho'];
  view.innerHTML = '<div class="viewHead"><h2>Sua Biblioteca</h2><div class="filters">' + filters.map(function (name, n) {
    return '<button class="filter" data-filter="' + ['all', 'likes', 'lists', 'local'][n] + '" aria-pressed="' + (filter === ['all', 'likes', 'lists', 'local'][n]) + '">' + name + '</button>';
  }).join('') + '</div></div>' + (filter === 'all' || filter === 'local' ? localSection() : '') + (filter !== 'local' && filter !== 'lists' ? '<h3>Músicas Curtidas</h3>' + (prefs.likes.length ? trackRows(prefs.likes, 'likes') : '<p>Use o coração no player para salvar suas músicas aqui.</p>') : '') + (filter !== 'local' && filter !== 'likes' ? '<h3>Playlists</h3>' + (savedAlbums.length ? grid(savedAlbums) : '<p>Abra uma playlist e escolha “Salvar” para encontrá-la aqui.</p>') : '');
  watchImages();
  sync();
  if (liked != null) focusOn($('[data-like="' + liked + '"]', view) || $('[data-like]', view) || $('[data-filter]', view));
}
function audioPath(id) {
  return 'media/faixa' + id + '.mp3';
}
var fadeTimer,
  sleepTimer,
  sleepUntil = 0,
  ctx,
  meter,
  spectrum,
  raf,
  lastFrame = 0;
var still = matchMedia('(prefers-reduced-motion:reduce)');
var artShades = ['#ff9a56', '#ff555e', '#e65232', '#ffb159', '#846cff', '#ff9ba8'];
var shade = function shade(id) {
  return songs[id].tint || artShades[id % artShades.length];
};
function playerView() {
  var t = songs[current];
  var size = t.name.length > 23 ? 'long' : t.name.length > 11 ? 'medium' : '';
  view.innerHTML = "<div class=\"bigPlayer\">\n  <div class=\"jacket\">\n   <div class=\"disc\" aria-hidden=\"true\"><div class=\"vinyl\"></div></div>\n   " + cover(current, true) + "\n  </div>\n  <div class=\"bigInfo\">\n   <div class=\"kicker\"><i class=\"signal\"><b></b><b></b><b></b><b></b><b></b></i>" + esc(queueName) + "</div>\n   <h1 class=\"" + size + "\" title=\"" + esc(t.name) + "\">" + esc(t.name) + "</h1>\n   <h3>" + esc(t.by) + "</h3>\n   " + (t.preview ? '<p class="srcNote">Prévia 30s · iTunes</p>' : t.source === 'audius' ? '<p class="srcNote">Completa · Audius</p>' : '') + "\n   <canvas id=\"spectrum\" width=\"512\" height=\"72\" aria-hidden=\"true\"></canvas>\n   <div class=\"bigCommands\">\n    <div class=\"actions\">\n     <button class=\"glass circle\" aria-label=\"Recolher\" data-do=\"expand\">" + ico('shrink') + "</button>\n     <button class=\"glass circle\" id=\"bigHeart\" data-do=\"saveSong\"></button>\n     <button class=\"glass circle\" aria-label=\"Fila\" data-do=\"queue\">" + ico('queue') + "</button>\n     <button class=\"glass circle\" aria-label=\"Temporizador\" data-do=\"sleep\">" + ico('moon') + "</button>\n    </div>\n    <span id=\"sleepLabel\"></span>\n   </div>\n   <div class=\"passive\" aria-hidden=\"true\"><div id=\"leanProgress\"></div><div class=\"leanLine\"><span id=\"leanTime\"></span><span id=\"leanNext\"></span></div></div>\n  </div>\n </div>";
  tint(t);
  app.style.setProperty('--glow', shade(current));
  sceneFor(current);
  timeKey = '';
  if (playing()) enableMeter();
  planSleepLabel();
  updateTime();
  sync();
  updateSleep();
  refreshMeter();
}
function wake() {
  clearTimeout(fadeTimer);
  if (!visiblePage()) return false;
  var hidden = app.classList.contains('quiet');
  app.classList.remove('quiet');
  if (page === 'player' && prefs.fadeControls && playing() && !modal.open) {
    fadeTimer = setTimeout(function () {
      if (page === 'player' && prefs.fadeControls && playing() && !modal.open) app.classList.add('quiet');
    }, 5500);
  }
  return hidden;
}
document.addEventListener('pointermove', function () {
  if (page === 'player') wake();
}, {
  passive: true
});
document.addEventListener('pointerdown', function () {
  if (page === 'player') wake();
}, {
  passive: true
});
document.addEventListener('keydown', function (e) {
  if (page !== 'player') return;
  if (wake() && (e.key === 'Enter' || (e.key || '').startsWith('Arrow'))) {
    e.stopImmediatePropagation();
    e.preventDefault();
    document.body.classList.add('keys');
    focusOn($('#play'));
  }
}, true);
audio.addEventListener('playing', function () {
  wake();
  refreshMeter();
});
audio.addEventListener('pause', function () {
  wake();
  refreshMeter();
});
function sleepMenu() {
  var options = [-1, 5, 10, 15, 30, 45, 60];
  var lines = options.map(function (n) {
    return '<button class="menuLine" data-sleep="' + n + '">' + ico(n === -1 ? 'moon' : 'clock') + '<span>' + (n === -1 ? 'No fim da música' : n + ' minutos') + '</span></button>';
  }).join('');
  if (sleepUntil) lines = menuLine('cancelSleep', 'close', 'Desativar temporizador') + lines;
  openModal('sleep', 'Pausar a música', lines, sleepUntil ? '[data-do="cancelSleep"]' : '[data-sleep="-1"]');
}
function updateSleep() {
  nextLabel();
  var el = $('#sleepLabel');
  if (!el) return;
  var b = $('[data-do="sleep"]');
  b.setAttribute('aria-pressed', String(!!sleepUntil));
  el.textContent = sleepUntil === -1 ? 'Fim da faixa' : sleepUntil > 0 ? fmt(Math.max(0, Math.ceil((sleepUntil - Date.now()) / 1000))) : '';
}
function sleepNow() {
  clearTimeout(sleepTimer);
  clearTimeout(sleepLabelTimer);
  sleepUntil = 0;
  audio.pause();
  updateSleep();
  wake();
  toast('Reprodução pausada pelo temporizador');
}
function scheduleSleep(minutes) {
  clearTimeout(sleepTimer);
  sleepUntil = minutes > 0 ? Date.now() + minutes * 60000 : minutes;
  if (minutes > 0) sleepTimer = setTimeout(sleepNow, minutes * 60000);
  dismiss();
  updateSleep();
  planSleepLabel();
  toast(minutes === 0 ? 'Temporizador desativado' : minutes === -1 ? 'Pausa no fim da música' : 'Pausa em ' + minutes + ' minutos');
}
var clockTimer = 0,
  sleepLabelTimer = 0;
function visiblePage() {
  return showing && !document.hidden;
}
function planClock() {
  clearTimeout(clockTimer);
  if (!visiblePage()) return;
  time();
  if (prefs.clock) clockTimer = setTimeout(planClock, 60050 - Date.now() % 60000);
}
function planSleepLabel() {
  clearTimeout(sleepLabelTimer);
  if (!visiblePage() || page !== 'player' || sleepUntil <= 0) return;
  updateSleep();
  sleepLabelTimer = setTimeout(planSleepLabel, 1000);
}
// As seis faixas incluídas têm medidas reais calculadas na compilação.
// A WebView antiga não precisa abrir o Web Audio para reproduzi-las.
var demoLevels = '',
  levelsFor = -1;
function recordedBands() {
  return window.lumeBands && current < demos.length && window.lumeBands[current];
}
function enableMeter() {
  if (!prefs.visual || prefs.reduced || still.matches || !visiblePage() || recordedBands()) return;
  try {
    if (!ctx) {
      var Context = window.AudioContext || window.webkitAudioContext;
      if (!Context) return;
      ctx = new Context();
      meter = ctx.createAnalyser();
      meter.fftSize = 1024;
      meter.minDecibels = -88;
      meter.maxDecibels = -14;
      meter.smoothingTimeConstant = .76;
      spectrum = new Uint8Array(meter.frequencyBinCount);
      var input = ctx.createMediaElementSource(audio);
      input.connect(ctx.destination);
      input.connect(meter);
      var bins = Math.min(spectrum.length, Math.floor(17500 / ctx.sampleRate * meter.fftSize));
      for (var i = 0; i <= 68; i++) bands[i] = Math.floor(1 + (bins - 2) * Math.pow(i / 68, 2.3));
    }
    if (ctx.state === 'suspended' && ctx.resume) {
      var promise = ctx.resume();
      if (promise && promise.catch) promise.catch(function () {
        return toast('Visualizador indisponível neste WebView.');
      });
    }
  } catch (e) {
    meter = null;
    toast('Visualizador • ' + e.name);
  }
}
var bands = new Uint16Array(69);
var screenCanvas = null,
  lastLight = -100,
  lastLevel = 0;
function drawSpectrum() {
  var canvas = screenCanvas;
  if (!canvas || canvas.hidden) return 0;
  var c = canvas._c || (canvas._c = canvas.getContext('2d')),
    count = 68;
  if (!c) return 0;
  c.clearRect(0, 0, canvas.width, canvas.height);
  if (!canvas._g) {
    var g = c.createLinearGradient(0, 0, canvas.width, 0);
    g.addColorStop(0, '#ffffff');
    g.addColorStop(.52, 'rgba(255,255,255,.87)');
    g.addColorStop(1, shade(current));
    canvas._g = g;
  }
  c.strokeStyle = canvas._g;
  c.lineCap = 'round';
  c.lineWidth = 4;
  var recorded = recordedBands();
  var running = playing() && (recorded || meter && ctx.state !== 'suspended');
  var frameA = 0,
    frameB = 0,
    blend = 0,
    bass = 0;
  if (running && recorded) {
    if (levelsFor !== current) {
      demoLevels = atob(recorded);
      levelsFor = current;
    }
    var t = (audio.currentTime || 0) * 20;
    frameA = Math.min(Math.floor(t) * count, demoLevels.length - count);
    frameB = Math.min(frameA + count, demoLevels.length - count);
    blend = t - Math.floor(t);
  } else if (running) meter.getByteFrequencyData(spectrum);
  c.beginPath();
  for (var i = 0; i < count; i++) {
    var level = void 0;
    if (running && recorded) {
      level = (demoLevels.charCodeAt(frameA + i) * (1 - blend) + demoLevels.charCodeAt(frameB + i) * blend) / 255;
    } else if (running) {
      var power = 0;
      for (var k = bands[i]; k < Math.max(bands[i] + 1, bands[i + 1]); k++) power = Math.max(power, spectrum[k]);
      level = Math.min(1, Math.pow(power / 255, 1.75) * (1 + i / count * .75));
    } else level = .045 + .03 * Math.sin(i * .53);
    if (i < 12) bass += level;
    var h = level * 31 + 1,
      x = 3 + i * 506 / (count - 1);
    c.moveTo(x, 36 - h);
    c.lineTo(x, 36 + h);
  }
  c.stroke();
  return running ? bass / 12 : 0;
}
var mist = $('#mist');
function drawLight(sec, level) {
  var c = mist._c || (mist._c = mist.getContext('2d'));
  if (!c) return;
  c.setTransform(2 / 3, 0, 0, 2 / 3, 0, 0);
  c.clearRect(0, 0, 720, 360);
  if (mist._gFor !== current) {
    var g = c.createLinearGradient(0, 0, 720, 0);
    g.addColorStop(0, 'rgb(' + songs[current].color.split(' ').join(',') + ')');
    g.addColorStop(.67, shade(current));
    g.addColorStop(1, '#fff');
    mist._g = g;
    mist._gFor = current;
  }
  c.strokeStyle = mist._g;
  c.lineWidth = .9;
  for (var j = 0; j < 32; j++) {
    var f = j / 32,
      w = Math.sin(sec * .34 + 2 * f) * 55;
    c.globalAlpha = .04 + .075 * (1 - f) * (1 - f) + .018 * level;
    c.beginPath();
    c.moveTo(-7, 200 + w + f * 97);
    c.bezierCurveTo(160, 93 + f * 40 - w, 340, 413 + w * .85 - f * 43, 530, 260 + f * 73 + w * .23);
    c.bezierCurveTo(643, 169 + f * 110 + w, 670, 228 - w - f * 60, 727, 120 + f * 56 - w);
    c.stroke();
  }
}
function frame(ms) {
  raf = 0;
  if (!visiblePage() || page !== 'player' || !playing() || modal.open) return;
  if (ms - lastFrame >= 32) {
    lastLevel = drawSpectrum();
    lastFrame = ms;
  }
  if (ms - lastLight >= 80) {
    drawLight(ms / 1000, lastLevel);
    lastLight = ms;
  }
  raf = requestAnimationFrame(frame);
}
function refreshMeter() {
  cancelAnimationFrame(raf);
  raf = 0;
  if (page !== 'player' || !visiblePage() || modal.open) return;
  screenCanvas = $('#spectrum');
  if (!screenCanvas) return;
  var quietMotion = still.matches || prefs.reduced;
  screenCanvas.hidden = !prefs.visual || quietMotion || !meter && !recordedBands();
  drawLight(lastLight / 1000, 0);
  drawSpectrum();
  if (playing() && !quietMotion) raf = requestAnimationFrame(frame);
}
function visibilityChanged() {
  clearTimeout(fadeTimer);
  planClock();
  planSleepLabel();
  document.documentElement.classList.toggle('lume-hidden', !visiblePage());
  if (!visiblePage()) {
    cancelAnimationFrame(raf);
    raf = 0;
    return;
  }
  if (dirtySong) paintSong();
  if (playing() && page === 'player') enableMeter();
  sync();
  updateTime();
  wake();
  refreshMeter();
  moveLens();
}
document.addEventListener('visibilitychange', visibilityChanged);
if (still.addEventListener) still.addEventListener('change', refreshMeter);else if (still.addListener) still.addListener(refreshMeter);
function localSection() {
  var count = localIds.length;
  return "<section class=\"device\">\n <div class=\"importRow glass\">\n   <div class=\"deviceInfo\"><div class=\"fileIcon\">" + ico('file') + "</div>\n    <div><strong>" + (count ? count === 1 ? '1 música do aparelho' : count + ' músicas do aparelho' : 'Ouça suas músicas') + "</strong>\n    <p>Os arquivos ficam s\xF3 neste aparelho at\xE9 voc\xEA fechar ou recarregar a p\xE1gina.</p></div></div>\n   <div class=\"localActions\">\n    " + (count ? '<button class="primary" data-do="playFiles">' + ico('play') + 'Ouvir</button>' : '') + "\n    <button class=\"soft\" data-do=\"chooseFiles\">" + ico('plus') + (count ? 'Adicionar mais' : 'Adicionar músicas') + "</button>\n   </div>\n </div>\n " + (count ? trackRows(localIds, 'local') : '') + "\n </section>";
}
function filePicture(i) {
  var a = shade(i % 6),
    b = 'rgb(' + songs[i % 6].color.split(' ').join(',') + ')';
  return 'data:image/svg+xml;charset=utf-8,' + encodeURIComponent("<svg xmlns=\"http://www.w3.org/2000/svg\" viewBox=\"0 0 400 400\"><defs><linearGradient id=\"a\" x2=\"1\" y2=\"1\"><stop stop-color=\"" + a + "\"/><stop offset=\"1\" stop-color=\"" + b + "\"/></linearGradient></defs><path fill=\"url(#a)\" d=\"M0 0H400V400H0Z\"/><g stroke=\"white\" fill=\"none\" opacity=\".42\" stroke-width=\"2\">" + Array.from({
    length: 36
  }, function (_, j) {
    return '<ellipse cx="200" cy="200" rx="' + (95 + j * 4) + '" ry="' + (150 - j) + '" transform="rotate(' + (j * 3 + i * 24) + ' 200 200)"/>';
  }).join('') + "</g><g fill=\"white\"><circle cx=\"152\" cy=\"254\" r=\"27\"/><circle cx=\"235\" cy=\"237\" r=\"27\"/><path d=\"M160 254V139l102-23v123h-19v-90l-64 15v90z\"/></g></svg>");
}
function probeFile(file) {
  return new Promise(function (resolve) {
    var src = URL.createObjectURL(file),
      test = new Audio();
    var done = false;
    var timer = setTimeout(function () {
      return finish(0);
    }, 10000);
    function finish(duration) {
      if (done) return;
      done = true;
      clearTimeout(timer);
      test.onloadedmetadata = test.onerror = null;
      test.removeAttribute('src');
      test.load();
      if (!Number.isFinite(duration) || duration <= 0) {
        URL.revokeObjectURL(src);
        resolve(null);
        return;
      }
      resolve({
        file: src,
        len: Math.max(1, Math.round(duration))
      });
    }
    test.preload = 'metadata';
    test.onloadedmetadata = function () {
      return finish(test.duration);
    };
    test.onerror = function () {
      return finish(0);
    };
    test.src = src;
  });
}
var seen = Object.create(null);
var importing = false;
function importFiles(_x) {
  return _importFiles.apply(this, arguments);
}
function _importFiles() {
  _importFiles = _asyncToGenerator(/*#__PURE__*/_regenerator().m(function _callee(files) {
    var added, invalid, duplicates, _iterator2, _step2, file, signature, data, raw, parts, by, _name, id, palette, result, miss, dup;
    return _regenerator().w(function (_context) {
      while (1) switch (_context.p = _context.n) {
        case 0:
          if (!(importing || !files.length)) {
            _context.n = 1;
            break;
          }
          return _context.a(2);
        case 1:
          importing = true;
          added = 0, invalid = 0, duplicates = 0;
          toast('Lendo ' + (files.length === 1 ? 'uma música…' : files.length + ' músicas…'));
          _context.p = 2;
          _iterator2 = _createForOfIteratorHelperLoose(files);
        case 3:
          if ((_step2 = _iterator2()).done) {
            _context.n = 9;
            break;
          }
          file = _step2.value;
          signature = JSON.stringify([file.name, file.size, file.lastModified]);
          if (!seen[signature]) {
            _context.n = 4;
            break;
          }
          duplicates++;
          return _context.a(3, 8);
        case 4:
          if (!(!file.type.startsWith('audio/') && !/\.(mp3|wav|m4a|ogg|flac|aac|opus)$/i.test(file.name))) {
            _context.n = 5;
            break;
          }
          invalid++;
          return _context.a(3, 8);
        case 5:
          _context.n = 6;
          return probeFile(file);
        case 6:
          data = _context.v;
          if (data) {
            _context.n = 7;
            break;
          }
          invalid++;
          return _context.a(3, 8);
        case 7:
          seen[signature] = true;
          raw = file.name.replace(/\.[^.]+$/, '').replace(/_/g, ' ').trim();
          parts = raw.split(/\s+[–—-]\s+/);
          by = parts.length > 1 ? parts.shift() : 'Neste aparelho', _name = parts.join(' – ') || 'Faixa sem título';
          id = songs.length, palette = localIds.length % 6;
          songs.push(_extends({}, data, {
            name: _name,
            by: by,
            genre: 'Local',
            cover: filePicture(palette),
            pos: '50%',
            color: songs[palette].color,
            bg: songs[palette].bg,
            tint: shade(palette)
          }));
          localIds.push(id);
          all.push(id);
          added++;
        case 8:
          _context.n = 3;
          break;
        case 9:
          if (page === 'library' && added) {
            filter = 'local';
            renderLibrary();
            view.scrollTop = 0;
            if (!modal.open) focusOn($('[data-do="playFiles"]'));
          }
          if (page === 'search') showResults();
          result = added ? added === 1 ? '1 música adicionada' : added + ' músicas adicionadas' : '';
          miss = invalid ? invalid === 1 ? '1 arquivo incompatível' : invalid + ' arquivos incompatíveis' : '';
          dup = duplicates ? duplicates === 1 ? '1 repetida' : duplicates + ' repetidas' : '';
          toast([result, miss, dup].filter(Boolean).join(' · '));
        case 10:
          _context.p = 10;
          importing = false;
          return _context.f(10);
        case 11:
          return _context.a(2);
      }
    }, _callee, null, [[2,, 10, 11]]);
  }));
  return _importFiles.apply(this, arguments);
}
$('#localFiles').addEventListener('change', function (e) {
  var files = Array.from(e.target.files);
  e.target.value = '';
  importFiles(files);
});
function go(where, focusContent) {
  if (focusContent === void 0) {
    focusContent = false;
  }
  if (modal.open) dismiss();
  if (page === 'search' && where !== 'search') cancelSearch();
  clearTimeout(sleepLabelTimer);
  screenCanvas = null;
  clearTimeout(fadeTimer);
  app.classList.remove('quiet');
  if (page !== 'player' && where === 'player') {
    prevPage = page;
    returnFocus = document.activeElement;
  }
  page = where;
  app.dataset.page = where;
  var home = page === 'home';
  $('#home').hidden = !home;
  view.hidden = home;
  $$('nav button').forEach(function (el) {
    var active = el.dataset.go === (page === 'player' ? prevPage : page);
    if (active) el.setAttribute('aria-current', 'page');else el.removeAttribute('aria-current');
    if (el.dataset.go === 'home') $('svg', el).outerHTML = ico('home', active);
  });
  moveLens();
  view.scrollTop = 0;
  cancelAnimationFrame(raf);
  if (where === 'player') {
    playerView();
    wake();
  } else {
    tint(songs[hero]);
    sceneFor(hero);
    if (home) view.innerHTML = '';
    if (where === 'search') renderSearch();
    if (where === 'library') renderLibrary();
  }
  setButton($('#expand'), page === 'player' ? 'Recolher player' : 'Expandir player', ico(page === 'player' ? 'shrink' : 'expand'));
  setButton($('#now'), (page === 'player' ? 'Recolher ' : 'Ver reprodução de ') + songs[current].name, cover(current) + meta(current));
  if (focusContent) {
    var target = home ? $('#heroPlay') : page === 'player' ? $('#play') : page === 'search' ? $('#query') : $('[data-filter][aria-pressed=true]');
    if (document.body.classList.contains('keys') || where === 'search') focusOn(target);
  }
}
function expand() {
  if (page === 'player') {
    go(prevPage);
    if (returnFocus && document.contains(returnFocus)) focusOn(returnFocus);
  } else go('player', true);
}
function openModal(type, title, body, focusSelector, reset) {
  if (reset === void 0) {
    reset = true;
  }
  wake();
  var opened = modal.open;
  if (!opened) restoreFocus = document.activeElement;
  popup = type;
  modal.dataset.type = type;
  modal.innerHTML = '<div class="modalHead"><h2 id="modalTitle">' + title + '</h2><button class="ctrl" data-do="close" aria-label="Fechar">' + ico('close') + '</button></div>' + body;
  if (!opened) modal.showModal();
  watchImages();
  refreshMeter();
  if (reset) modal.scrollTop = 0;
  focusOn($(focusSelector, modal) || $('button', modal));
  sync();
}
function dismiss() {
  if (!modal.open) return;
  modal.close();
  popup = '';
  modal.innerHTML = '';
  watchImages();
  wake();
  refreshMeter();
  if (restoreFocus && document.contains(restoreFocus)) focusOn(restoreFocus);else if (page === 'library') focusOn($('[data-filter][aria-pressed=true]'));
}
function albumButtons() {
  var el = $('#keepList');
  if (!el) return;
  var saved = prefs.listNames.includes(albums[listId].name);
  setButton(el, saved ? 'Remover playlist da biblioteca' : 'Salvar playlist', ico(saved ? 'check' : 'plus') + (saved ? 'Salva' : 'Salvar'), saved);
}
function showAlbum(id) {
  listId = id;
  var a = albums[id];
  openModal('playlist', esc(a.name), '<div class="albumBody"><img class="bigArt" ' + imgUrl(a.full || a.cover || mixArt(id)) + ' alt=""><div><p>Playlist · ' + a.ids.length + ' músicas' + (a.note ? ' · ' + esc(a.note) : '') + '</p><div class="actions"><button id="albumPlay" data-do="albumPlay" class="primary"></button><button id="keepList" class="soft" data-do="keepList"></button></div></div></div>' + trackRows(a.ids, 'playlist'), '#albumPlay');
  albumButtons();
}
function showQueue(reset) {
  if (reset === void 0) {
    reset = true;
  }
  openModal('queue', 'Fila de reprodução', '<p>' + esc(queueName) + ' · ' + (cursor + 1) + ' de ' + queue.length + '</p>' + trackRows(queue, 'queue'), '[data-position="' + cursor + '"]', reset);
  $$('[data-position]', modal).forEach(function (el, n) {
    return el.classList.toggle('current', n === cursor);
  });
}
function menuLine(action, icon, label, after) {
  if (after === void 0) {
    after = '';
  }
  return '<button class="menuLine" data-do="' + action + '">' + ico(icon) + '<span>' + label + '</span>' + after + '</button>';
}
function showMore() {
  var ai = albumOf(hero);
  openModal('more', esc(songs[hero].name), menuLine('enqueue', 'listAdd', 'Tocar a seguir') + (ai >= 0 ? menuLine('openMix', 'library', 'Abrir ' + esc(albums[ai].name)) : '') + menuLine('saveHero', 'heart', prefs.likes.includes(hero) ? 'Remover das curtidas' : 'Adicionar às curtidas'), '[data-do="enqueue"]');
}
function _profile(choose) {
  if (choose === void 0) {
    choose = 'clock';
  }
  var mark = function mark(on) {
    return '<span class="switch ' + (on ? 'on' : '') + '"></span>';
  };
  var fs = document.fullscreenEnabled || document.webkitFullscreenEnabled;
  openModal('profile', 'Miguel', '<p>Preferências desta TV</p>' + menuLine('clock', 'clock', 'Mostrar relógio', mark(prefs.clock)) + menuLine('visual', 'equalizer', 'Visualizador de áudio', mark(prefs.visual)) + menuLine('fadeControls', 'timer', 'Ocultar controles no player', mark(prefs.fadeControls)) + menuLine('motion', 'motion', 'Reduzir movimento', mark(prefs.reduced)) + (fs ? menuLine('full', 'expand', document.fullscreenElement || document.webkitFullscreenElement ? 'Sair da tela cheia' : 'Tela cheia') : '') + '<p class="about">Músicas completas de artistas independentes pelo Audius e prévias de 30s de músicas famosas pelo iTunes, sem conta. Sem internet, tocam as seis prévias do aparelho.</p>', '[data-do="' + choose + '"]');
  ['clock', 'motion', 'visual', 'fadeControls'].forEach(function (k) {
    return $('[data-do="' + k + '"]', modal).setAttribute('aria-pressed', String(k === 'motion' ? prefs.reduced : prefs[k]));
  });
}
function fullscreen() {
  return _fullscreen.apply(this, arguments);
}
function _fullscreen() {
  _fullscreen = _asyncToGenerator(/*#__PURE__*/_regenerator().m(function _callee2() {
    var _t;
    return _regenerator().w(function (_context2) {
      while (1) switch (_context2.p = _context2.n) {
        case 0:
          dismiss();
          _context2.p = 1;
          if (!(document.fullscreenElement || document.webkitFullscreenElement)) {
            _context2.n = 3;
            break;
          }
          _context2.n = 2;
          return (document.exitFullscreen || document.webkitExitFullscreen).call(document);
        case 2:
          _context2.n = 4;
          break;
        case 3:
          _context2.n = 4;
          return (app.parentElement.requestFullscreen || app.parentElement.webkitRequestFullscreen).call(app.parentElement);
        case 4:
          _context2.n = 6;
          break;
        case 5:
          _context2.p = 5;
          _t = _context2.v;
          toast('Tela cheia indisponível neste navegador.');
        case 6:
          return _context2.a(2);
      }
    }, _callee2, null, [[1, 5]]);
  }));
  return _fullscreen.apply(this, arguments);
}
function chooseTrack(el) {
  var context = el.dataset.context,
    n = +el.dataset.position;
  if (context === 'queue') {
    if (n === cursor) toggle();else loadSong(n);
    return;
  }
  var pair = context === 'local' ? [localIds, 'Neste aparelho'] : context === 'playlist' ? [albums[listId].ids, albums[listId].name] : context === 'likes' ? [prefs.likes, 'Músicas Curtidas'] : [searchOnlineIds.length ? searchOnlineIds : searchIds(), 'Busca'];
  var ids = pair[0],
    name = pair[1];
  if (current === ids[n] && playing()) toggle();else {
    startList(ids, n, name);
    if (context === 'local') go('player', true);
  }
}
function goBack() {
  if (modal.open) dismiss();else if (page === 'search' && !$('#keyboard').hidden) keyboard();else if (page === 'player') expand();else if (page !== 'home') go('home', true);else focusOn($('nav [aria-current]'));
}
var actions = {
  profile: function profile() {
    return _profile();
  },
  earlier: function earlier() {
    return slide(-1);
  },
  later: function later() {
    return slide(1);
  },
  heroPlay: function heroPlay() {
    if (current === hero && playing()) return toggle();
    if (current === hero && audio.src) start();else {
      var ids = trendingIds.length ? trendingIds : demos;
      startList(ids, Math.max(0, ids.indexOf(hero)), trendingIds.length ? 'Em destaque no Audius' : 'Destaques');
    }
    go('player', true);
  },
  chooseFiles: function chooseFiles() {
    return $('#localFiles').click();
  },
  sleep: function sleep() {
    return sleepMenu();
  },
  cancelSleep: function cancelSleep() {
    return scheduleSleep(0);
  },
  playFiles: function playFiles() {
    startList(localIds, 0, 'Neste aparelho');
    go('player', true);
  },
  saveHero: function saveHero() {
    like(hero);
    if (popup === 'more') dismiss();
  },
  saveSong: function saveSong() {
    return like(current);
  },
  more: showMore,
  close: dismiss,
  expand: expand,
  queue: function queue() {
    return showQueue();
  },
  previous: function previous() {
    return advance(-1);
  },
  next: function next() {
    return advance(1);
  },
  toggle: toggle,
  shuffle: flipShuffle,
  repeat: function repeat() {
    _repeat = (_repeat + 1) % 3;
    sync();
    toast(['Repetição desativada', 'Repetir fila', 'Repetir música'][_repeat]);
  },
  mute: function mute() {
    return setVolume(prefs.volume ? 0 : lastVolume);
  },
  albumPlay: function albumPlay() {
    return queueName === albums[listId].name ? toggle() : startList(albums[listId].ids, 0, albums[listId].name);
  },
  keepList: function keepList() {
    return saveList(listId);
  },
  enqueue: function enqueue() {
    return addToQueue(hero);
  },
  openMix: function openMix() {
    var ai = albumOf(hero);
    if (ai >= 0) showAlbum(ai);
  },
  clear: function clear() {
    query = $('#query').value = '';
    showResults();
    focusOn($('#query'));
  },
  keyboard: keyboard,
  ok: function ok() {
    $('#keyboard').hidden = true;
    focusOn($('#results button') || $('#query'));
  },
  clock: function clock() {
    prefs.clock = !prefs.clock;
    planClock();
    store();
    _profile('clock');
  },
  visual: function visual() {
    prefs.visual = !prefs.visual;
    store();
    if (prefs.visual && playing()) enableMeter();
    refreshMeter();
    _profile('visual');
  },
  fadeControls: function fadeControls() {
    prefs.fadeControls = !prefs.fadeControls;
    store();
    _profile('fadeControls');
  },
  motion: function motion() {
    prefs.reduced = !prefs.reduced;
    document.documentElement.classList.toggle('reduce', prefs.reduced);
    store();
    if (playing()) enableMeter();
    refreshMeter();
    _profile('motion');
  },
  full: fullscreen
};
document.addEventListener('click', function (e) {
  if (e.target === modal && modal.open) {
    var b = modal.getBoundingClientRect();
    if (e.clientX < b.left || e.clientX > b.right || e.clientY < b.top || e.clientY > b.bottom) dismiss();
  }
  var el = e.target.closest('button');
  if (!el) return;
  var d = el.dataset;
  if (d.sleep != null) scheduleSleep(+d.sleep);else if (d.go) go(d.go, true);else if (d.hero != null) goHero(+d.hero);else if (d.mix != null) showAlbum(+d.mix);else if (d.like != null) like(+d.like);else if (d.filter) {
    filter = d.filter;
    renderLibrary();
    focusOn($('[data-filter="' + filter + '"]'));
  } else if (d.context) chooseTrack(el);else if (d.key) {
    query = d.key === 'delete' ? query.slice(0, -1) : (query + d.key).slice(0, 60);
    $('#query').value = query;
    showResults();
  } else if (d.do && actions[d.do]) actions[d.do]();
});
modal.addEventListener('cancel', function (e) {
  e.preventDefault();
  dismiss();
});
$('#progress').oninput = function (e) {
  if (audio.readyState > 0) audio.currentTime = +e.target.value;
  updateTime();
};
$('#volume').oninput = function (e) {
  return setVolume(+e.target.value);
};
audio.onloadedmetadata = updateTime;
audio.ontimeupdate = function () {
  if (songs[current].preview && audio.currentTime >= 30 && !audio.paused && !audio.ended) {
    audio.pause();
    advance(1, true);
    return;
  }
  updateTime();
};
audio.onplay = audio.onpause = sync;
audio.onended = function () {
  return advance(1, true);
};
function focusOn(el) {
  if (!el) return;
  el.focus({
    preventScroll: true
  });
  var strip = el.closest('#strip');
  if (strip) {
    var pad = parseFloat(getComputedStyle(strip).paddingLeft),
      pos = el.getBoundingClientRect().left - strip.getBoundingClientRect().left;
    if (pos < pad - 2) strip.scrollLeft += pos - pad;else if (pos + el.offsetWidth > strip.clientWidth - pad + 2) strip.scrollLeft += pos + el.offsetWidth - strip.clientWidth + pad;
  } else {
    var box = el.closest('.scroll,dialog');
    if (box) {
      var r = el.getBoundingClientRect(),
        b = box.getBoundingClientRect();
      if (r.top < b.top + 12) box.scrollTop += r.top - b.top - 20;else if (r.bottom > b.bottom - 12) box.scrollTop += r.bottom - b.bottom + 20;
    }
  }
}
function moveFocus(direction) {
  var src = document.activeElement;
  if (!src || !['BUTTON', 'INPUT'].includes(src.tagName)) return focusOn(modal.open ? $('button', modal) : page === 'player' ? $('#play') : page === 'home' && direction !== 'Up' ? $('#heroPlay') : $('nav [aria-current]'));
  var horizontal = direction === 'Left' || direction === 'Right',
    sign = ['Right', 'Down'].includes(direction) ? 1 : -1;
  if (page === 'player' && src.closest('.transport') && direction === 'Up') return focusOn($('#bigHeart'));
  if (src.closest('.bigCommands') && !horizontal) return focusOn(direction === 'Up' ? $('nav [aria-current]') : $('#play'));
  if (src.closest('nav') && page === 'player' && direction === 'Down') return focusOn($('#bigHeart'));
  if (src.id === 'volume') {
    if (horizontal) return focusOn(sign === 1 ? $('#expand') : $('#speaker'));
    setVolume(Math.max(0, Math.min(100, prefs.volume - sign * 5)));
    return;
  }
  if (src.id === 'progress' && horizontal) {
    src.value = +src.value + sign;
    src.dispatchEvent(new Event('input'));
    return;
  }
  if (src.closest('#strip') && horizontal) {
    var adjacent = sign > 0 ? src.nextElementSibling : src.previousElementSibling;
    return focusOn(adjacent || (sign > 0 ? $('#strip').firstElementChild : $('#strip').lastElementChild));
  }
  if (src.closest('#pages') && horizontal) {
    var i = (features.indexOf(+src.dataset.hero) + sign + features.length) % features.length;
    focusOn($$('#pages button')[i]);
    goHero(features[i]);
    return;
  }
  if (src.closest('.actions') && page === 'home' && !modal.open && direction === 'Down') return focusOn(visibleTiles()[0]);
  if (src.closest('#strip') && direction === 'Up') {
    var r = src.getBoundingClientRect(),
      x = r.left + r.width / 2;
    return focusOn(x < innerWidth * .4 ? $('#heroPlay') : x > innerWidth * .77 ? $('.buttons button:last-child') : $('#pages [aria-current]'));
  }
  if (src.closest('nav') && direction === 'Down' && page === 'home') return focusOn($('#heroPlay'));
  if (src.closest('.actions') && page === 'home' && !modal.open && direction === 'Up') return focusOn($('nav [aria-current]'));
  if (src.closest('#pages') && direction === 'Up') return focusOn($('#heroPlay'));
  if (src.matches('[data-do="more"]') && direction === 'Right') return focusOn($('#pages [aria-current]'));
  if (src.id === 'progress' && direction === 'Up') return focusOn($('#play'));
  if (src.closest('.transport') && direction === 'Down') return focusOn($('#progress'));
  if (horizontal && (src.closest('.player') || src.closest('header'))) {
    var row = $$('button,input', src.closest('header,footer')).filter(function (e) {
      return e.id !== 'progress' && e.getClientRects().length;
    });
    return focusOn(row[row.indexOf(src) + sign]);
  }
  if (src.closest('nav') && direction === 'Down' && page === 'search') return focusOn($('#query'));
  if (src.closest('nav') && direction === 'Down' && page === 'library') return focusOn($('[data-filter][aria-pressed=true]'));
  if (src.closest('.field,.filters') && direction === 'Up') return focusOn($('nav [aria-current]'));
  if (src.closest('.buttons') && direction === 'Left' && src === $('.buttons button')) return focusOn($('#pages [aria-current]'));
  if (src.closest('#strip') && direction === 'Down') return focusOn($('#play'));
  if (src.closest('.player') && direction === 'Up' && page === 'home' && src.id !== 'progress') {
    var sr = src.getBoundingClientRect(),
      _cx = sr.left + sr.width / 2;
    return focusOn(visibleTiles().sort(function (a, b) {
      return Math.abs(a.getBoundingClientRect().left + a.clientWidth / 2 - _cx) - Math.abs(b.getBoundingClientRect().left + b.clientWidth / 2 - _cx);
    })[0]);
  }
  var area = modal.open ? modal : app;
  var bounds = src.getBoundingClientRect(),
    cx = bounds.left + bounds.width / 2,
    cy = bounds.top + bounds.height / 2;
  var best = Infinity,
    choice = null;
  for (var _iterator = _createForOfIteratorHelperLoose($$('button,input', area)), _step; !(_step = _iterator()).done;) {
    var item = _step.value;
    if (src === item || item.disabled || !item.getClientRects().length) continue;
    var b = item.getBoundingClientRect(),
      _x2 = b.left + b.width / 2,
      y = b.top + b.height / 2;
    if (item.closest('#strip') && (_x2 < innerWidth * .04 || _x2 > innerWidth * .96)) continue;
    if (item.closest('#view') && !src.closest('#view')) {
      var v = view.getBoundingClientRect();
      if (y < v.top || y > v.bottom) continue;
    }
    var dist = (horizontal ? _x2 - cx : y - cy) * sign;
    if (dist <= Math.max(3, (horizontal ? bounds.width : bounds.height) * .33)) continue;
    var offset = horizontal ? Math.abs(y - cy) : Math.abs(_x2 - cx);
    var gap = horizontal ? Math.max(0, Math.max(b.top, bounds.top) - Math.min(b.bottom, bounds.bottom)) : Math.max(0, Math.max(b.left, bounds.left) - Math.min(b.right, bounds.right));
    var score = dist + offset * .58 + gap * 3;
    if (score < best) {
      choice = item;
      best = score;
    }
  }
  if (choice) focusOn(choice);
}
function visibleTiles() {
  var s = $('#strip').getBoundingClientRect();
  return $$('#strip button').filter(function (e) {
    var b = e.getBoundingClientRect();
    return b.left >= s.left - 2 && b.right <= s.right + 2;
  });
}
document.addEventListener('pointerdown', function () {
  return document.body.classList.remove('keys');
});
document.addEventListener('keydown', function (e) {
  var k = e.key || {
      13: 'Enter',
      37: 'ArrowLeft',
      38: 'ArrowUp',
      39: 'ArrowRight',
      40: 'ArrowDown'
    }[e.keyCode] || '',
    el = document.activeElement,
    input = !!el && el.id === 'query';
  if (k === 'Tab' || k.startsWith('Arrow') || k === 'Enter') document.body.classList.add('keys');
  if (k === 'Escape' || k === 'GoBack' || k === 'BrowserBack' || e.keyCode === 461 || e.keyCode === 10009 || !input && k === 'Backspace') {
    e.preventDefault();
    goBack();
    return;
  }
  if (input && k === 'Enter') {
    e.preventDefault();
    if (!$('#keyboard').hidden || query) actions.ok();else keyboard();
    return;
  }
  if (input && k === 'ArrowRight' && el.selectionStart === el.value.length && el.selectionEnd === el.value.length) {
    e.preventDefault();
    focusOn(query ? $('#clear') : $('[data-do="keyboard"]'));
    return;
  }
  if (input && !(k === 'ArrowDown' || k === 'ArrowUp')) return;
  if (k.startsWith('Arrow')) {
    e.preventDefault();
    moveFocus(k.slice(5));
    return;
  }
  if (k === 'Enter' && el === document.body) {
    e.preventDefault();
    focusOn(page === 'home' ? $('#heroPlay') : $('nav [aria-current]'));
    if (page === 'home') actions.heroPlay();
    return;
  }
  if (k === 'Enter' && el.id === 'volume') {
    e.preventDefault();
    actions.mute();
    return;
  }
  if (k === 'Enter' && el.id === 'progress') {
    e.preventDefault();
    focusOn($('#play'));
    return;
  }
  if (k === 'Enter' && el.closest('#pages')) {
    e.preventDefault();
    goHero(+el.dataset.hero);
    focusOn($('#heroPlay'));
    return;
  }
  if (k === ' ' || k === 'MediaPlayPause') {
    e.preventDefault();
    if (!e.repeat) toggle();
  }
  if (k === 'MediaTrackNext') advance(1);
  if (k === 'MediaTrackPrevious') advance(-1);
  if (k === 'MediaPlay') start();
  if (k === 'MediaPause') audio.pause();
});
if ('mediaSession' in navigator && Object.entries) for (var _i = 0, _Object$entries = Object.entries({
    play: start,
    pause: function pause() {
      return audio.pause();
    },
    nexttrack: function nexttrack() {
      return advance(1);
    },
    previoustrack: function previoustrack() {
      return advance(-1);
    }
  }); _i < _Object$entries.length; _i++) {
  var _Object$entries$_i = _Object$entries[_i],
    name = _Object$entries$_i[0],
    fn = _Object$entries$_i[1];
  try {
    navigator.mediaSession.setActionHandler(name, fn);
  } catch (e) {}
}
var touch;
$('.feature').parentNode.addEventListener('touchstart', function (e) {
  touch = e.target.closest('.shelf') ? null : e.touches[0];
}, {
  passive: true
});
$('#home').addEventListener('touchend', function (e) {
  if (!touch) return;
  var t = e.changedTouches[0],
    x = t.clientX - touch.clientX;
  if (Math.abs(x) > 50 && Math.abs(x) > Math.abs(touch.clientY - t.clientY) * 1.5) goHero(features[(features.indexOf(hero) + (x < 0 ? 1 : -1) + features.length) % features.length]);
  touch = null;
}, {
  passive: true
});
window.addEventListener('resize', moveLens);
if (document.fonts && document.fonts.ready && typeof document.fonts.ready.then === 'function') document.fonts.ready.then(moveLens);
document.documentElement.classList.toggle('reduce', prefs.reduced);
// ---------- Músicas reais: Audius (completas) + iTunes (prévia 30s) ----------
// Sem conta e sem app externo: busca e toca dentro desta interface.
// Audius = artistas independentes, faixa completa. iTunes = famosas, só 30s.
var localAlbums = albums;
var searchOnlineIds = [],
  searchSections = {
    audius: [],
    itunes: [],
    local: [],
    error: false
  };
var lastQueryDone = '',
  searchSeq = 0,
  searchTimer = null;
var searchCache = Object.create(null),
  extIndex = Object.create(null),
  cacheKeys = [],
  freeSlots = [];
var searches = [],
  trendingRequest = null;
function cancelSearch() {
  ++searchSeq;
  clearTimeout(searchTimer);
  searches.forEach(function (request) {
    if (request && request.abort) request.abort();
  });
  searches = [];
}
function pruneTracks() {
  // Reutiliza índices apenas quando saem de todas as referências vivas.
  var live = Object.create(null);
  function keep(ids) {
    ids.forEach(function (id) {
      live[id] = true;
    });
  }
  keep(queue);
  keep(originalQueue);
  keep(prefs.likes);
  keep(trendingIds);
  keep(searchOnlineIds);
  keep(searchSections.audius);
  keep(searchSections.itunes);
  keep([current, hero]);
  albums.forEach(function (a) {
    return keep(a.ids);
  });
  cacheKeys.forEach(function (q) {
    keep(searchCache[q].audius);
    keep(searchCache[q].itunes);
  });
  Object.keys(extIndex).forEach(function (key) {
    var id = extIndex[key];
    if (!live[id]) {
      delete extIndex[key];
      songs[id] = null;
      freeSlots.push(id);
    }
  });
}
var userStarted = false,
  audioErrors = 0;
var palettes = [['38 130 159', '#080f17', '#ff9a56'], ['196 36 91', '#160911', '#ff555e'], ['215 103 33', '#170e0a', '#ffb159'], ['73 76 225', '#080d1c', '#846cff'], ['145 74 186', '#12091c', '#ff9ba8'], ['29 185 84', '#07160d', '#1ed760'], ['225 73 73', '#1a0808', '#e65232'], ['46 170 190', '#07161a', '#56ccf2']];
function paletteFor(text) {
  var h = 0;
  var s = String(text || '');
  for (var i = 0; i < s.length; i++) h = h * 31 + s.charCodeAt(i) >>> 0;
  return palettes[h % palettes.length];
}
function serializeSong(s) {
  return {
    extId: s.extId,
    name: s.name,
    by: s.by,
    genre: s.genre,
    len: s.len,
    file: s.file,
    cover: s.cover,
    coverSmall: s.coverSmall,
    source: s.source,
    preview: !!s.preview,
    album: s.album || ''
  };
}
function registerTrack(data) {
  if (!data || !data.extId || !/^https:\/\//i.test(data.file || '')) return -1;
  if (!/^https:\/\//i.test(data.cover || '')) data.cover = '';
  if (!/^https:\/\//i.test(data.coverSmall || '')) data.coverSmall = '';
  if (extIndex[data.extId] != null) return extIndex[data.extId];
  if (!data.cover) data.cover = 'media/mix' + data.extId.length % 9 + '.webp';
  if (!data.coverSmall) data.coverSmall = data.cover;
  var pal = paletteFor((data.genre || '') + data.name);
  var id = freeSlots.length ? freeSlots.pop() : songs.length;
  songs[id] = Object.assign({}, data, {
    pos: '50%',
    color: pal[0],
    bg: pal[1],
    tint: pal[2]
  });
  extIndex[data.extId] = id;
  return id;
}
function audiusTrack(t) {
  if (!t || !t.id || !t.title || t.is_streamable === false || t.is_stream_gated || t.is_unlisted) return null;
  var art = t.artwork || {};
  return {
    extId: 'audius:' + t.id,
    name: t.title,
    by: t.user && t.user.name || 'Artista do Audius',
    genre: t.genre || 'Audius',
    len: Math.round(t.duration || 0),
    file: 'https://api.audius.co/v1/tracks/' + encodeURIComponent(t.id) + '/stream?app_name=LumeTV',
    cover: art['480x480'] || art['150x150'] || '',
    coverSmall: art['150x150'] || art['480x480'] || '',
    source: 'audius',
    preview: false,
    album: t.genre || 'Audius'
  };
}
function itunesTrack(t) {
  if (!t || !t.trackId || !t.previewUrl) return null;
  var small = t.artworkUrl100 || '';
  return {
    extId: 'itunes:' + t.trackId,
    name: t.trackName || 'Sem título',
    by: t.artistName || '',
    genre: t.primaryGenreName || 'iTunes',
    len: 30,
    file: t.previewUrl,
    cover: small.replace('100x100', '400x400'),
    coverSmall: small,
    source: 'itunes',
    preview: true,
    album: t.collectionName || ''
  };
}
// Em uma WebView file://, o catálogo nativo evita depender de CORS para metadados.
// O acesso direto permanece para a prévia web e testes em navegador.
var requestId = 0;
var callbacks = Object.create(null);
window.LumeData = function (id, json, error) {
  var receive = callbacks[id];
  if (!receive) return;
  delete callbacks[id];
  var value = null;
  if (json) try {
    value = JSON.parse(json);
  } catch (e) {
    error = e.name;
  }
  receive(value, error);
};
function getJSON(url, cb) {
  if (window.LumeMusic && LumeMusic.lookup) {
    var id = ++requestId;
    var src = url.indexOf('itunes.apple.com') !== -1 ? 'itunes' : url.indexOf('/trending?') !== -1 ? 'home' : 'audius';
    var value = /[?&](?:query|term)=([^&]*)/.exec(url);
    var limit = setTimeout(function () {
      LumeMusic.cancel(id);
      LumeData(id, null, 'TimeoutException');
    }, 13500);
    callbacks[id] = function (json, error) {
      clearTimeout(limit);
      cb(json, error);
    };
    LumeMusic.lookup(id, src, value ? decodeURIComponent(value[1]) : '');
    return {
      abort: function abort() {
        if (callbacks[id]) {
          clearTimeout(limit);
          delete callbacks[id];
          LumeMusic.cancel(id);
        }
      }
    };
  }
  var done = false;
  var finish = function finish(data) {
    if (!done) {
      done = true;
      cb(data);
    }
  };
  try {
    var xhr = new XMLHttpRequest();
    xhr.open('GET', url, true);
    xhr.timeout = 9000;
    xhr.onreadystatechange = function () {
      if (xhr.readyState !== 4) return;
      if (xhr.status >= 200 && xhr.status < 300) {
        var data = null;
        try {
          data = JSON.parse(xhr.responseText);
        } catch (e) {
          console.warn(e.name);
        }
        finish(data);
      } else finish(null);
    };
    xhr.onerror = function () {
      finish(null);
    };
    xhr.ontimeout = function () {
      finish(null);
    };
    xhr.send();
    return xhr;
  } catch (e) {
    finish(null);
  }
}
function setStatus(html, retry) {
  var el = $('#netStatus');
  if (!el) return;
  if (!html) {
    el.hidden = true;
    el.innerHTML = '';
    return;
  }
  el.hidden = false;
  el.innerHTML = html + (retry ? ' <button type="button" id="retryNet">Reconectar</button>' : '');
}
document.addEventListener('click', function (e) {
  if (e.target && e.target.id === 'retryNet') loadTrending();
});
function rebuildHome() {
  $('#pages').innerHTML = features.map(function (id) {
    return '<button data-hero="' + id + '" aria-label="Destaque ' + esc(songs[id].name) + '"></button>';
  }).join('');
  $('#strip').innerHTML = albums.map(function (_, id) {
    return tile(id);
  }).join('');
  watchImages();
  $('#shelfHeading').textContent = trendingIds.length ? 'Em alta no Audius' : 'Feito para você';
  goHero(features.indexOf(hero) >= 0 ? hero : features[0]);
}
function buildAlbums(ids) {
  var out = [{
    name: 'Em alta agora',
    ids: ids.slice(),
    cover: artSmall(ids[0]),
    full: artBig(ids[0]),
    note: 'Músicas completas · Audius'
  }];
  var byGenre = Object.create(null);
  ids.forEach(function (id) {
    var g = songs[id].genre || 'Audius';
    (byGenre[g] = byGenre[g] || []).push(id);
  });
  Object.keys(byGenre).filter(function (g) {
    return byGenre[g].length >= 2;
  }).sort(function (a, b) {
    return byGenre[b].length - byGenre[a].length;
  }).slice(0, 6).forEach(function (g) {
    out.push({
      name: g,
      ids: byGenre[g],
      cover: artSmall(byGenre[g][0]),
      full: artBig(byGenre[g][0]),
      note: 'Músicas completas · Audius'
    });
  });
  if (ids.length > 10) out.push({
    name: 'Subindo nas paradas',
    ids: ids.slice(10),
    cover: artSmall(ids[10]),
    full: artBig(ids[10]),
    note: 'Músicas completas · Audius'
  });
  out.push({
    name: 'Para descobrir',
    ids: ids.slice().reverse().slice(0, 12),
    cover: artSmall(ids[ids.length - 1]),
    full: artBig(ids[ids.length - 1]),
    note: 'Músicas completas · Audius'
  });
  return out;
}
function applyTrending(ids) {
  trendingIds = ids.slice();
  online = true;
  features = ids.slice(0, 4);
  albums = buildAlbums(ids);
  rebuildHome();
  setStatus('');
  if (!userStarted) {
    queue = ids.slice();
    originalQueue = ids.slice();
    queueName = 'Em destaque no Audius';
    loadSong(0, false);
  }
  if (page === 'search' && !query.trim()) showResults();
}
function offlineMode(reason) {
  var repaint = trendingIds.length > 0 || !$('#pages').children.length;
  online = false;
  trendingIds = [];
  features = [0, 1, 4, 3];
  albums = localAlbums;
  if (repaint) rebuildHome();
  setStatus('Faixas locais' + (reason ? ' · ' + esc(reason) : ''), true);
  if (!userStarted && (repaint || !audio.getAttribute('src'))) {
    queue = demos.slice();
    originalQueue = demos.slice();
    queueName = 'Destaques';
    loadSong(0, false);
  }
  if (page === 'search' && !query.trim()) showResults();
}
function loadTrending() {
  if (trendingRequest) return;
  setStatus('<span class="spin"></span>' + (trendingIds.length ? 'Atualizando destaques…' : 'Conectando ao Audius…'));
  trendingRequest = getJSON('https://api.audius.co/v1/tracks/trending?app_name=LumeTV&limit=32', function (data, reason) {
    trendingRequest = null;
    var list = data && Array.isArray(data.data) ? data.data : [];
    var tracks = list.map(audiusTrack).filter(Boolean).filter(function (t) {
      return t.len >= 45 && t.len <= 720 && t.cover;
    });
    if (tracks.length < 4) tracks = list.map(audiusTrack).filter(function (t) {
      return t && t.cover;
    });
    var ids = tracks.slice(0, 20).map(registerTrack).filter(function (id) {
      return id >= 0;
    });
    if (ids.length >= 4) {
      try {
        localStorage.setItem('lume:trending:1', JSON.stringify({
          at: Date.now(),
          tracks: ids.map(function (id) {
            return serializeSong(songs[id]);
          })
        }));
      } catch (e) {}
      applyTrending(ids);
    } else if (trendingIds.length && userStarted) setStatus('');else offlineMode(reason);
  });
}
function scheduleSearch(q) {
  clearTimeout(searchTimer);
  searchTimer = setTimeout(function () {
    runSearch(q);
  }, 450);
}
function runSearch(q) {
  var seq = ++searchSeq;
  var pending = 2,
    audius = null,
    itunes = null;
  var errors = [];
  var done = function done() {
    if (--pending > 0 || seq !== searchSeq || page !== 'search' || query.trim() !== q) return;
    var aIds = (audius || []).map(registerTrack).filter(function (id) {
      return id >= 0;
    });
    var iIds = (itunes || []).map(registerTrack).filter(function (id) {
      return id >= 0;
    });
    searchSections = {
      audius: aIds,
      itunes: iIds,
      local: searchIds(),
      error: !audius && !itunes
    };
    if (audius && itunes) {
      if (!searchCache[q]) cacheKeys.push(q);
      searchCache[q] = searchSections;
      while (cacheKeys.length > 6) delete searchCache[cacheKeys.shift()];
    }
    searchSections.detail = errors.join(' · ');
    searchSections.partial = !audius && itunes ? 'Audius' : audius && !itunes ? 'iTunes' : '';
    pruneTracks();
    lastQueryDone = audius && itunes ? q : '';
    if (page === 'search' && query.trim() === q) renderSearchResults();
  };
  searches.push(getJSON('https://api.audius.co/v1/tracks/search?query=' + encodeURIComponent(q) + '&app_name=LumeTV&limit=16', function (data, error) {
    if (error) errors.push('Audius • ' + error);
    audius = data && Array.isArray(data.data) ? data.data.map(audiusTrack).filter(function (t) {
      return t && t.len <= 1200;
    }).slice(0, 15) : null;
    done();
  }));
  searches.push(getJSON('https://itunes.apple.com/search?term=' + encodeURIComponent(q) + '&media=music&entity=song&limit=12&country=BR', function (data, error) {
    if (error) errors.push('iTunes • ' + error);
    itunes = data && Array.isArray(data.results) ? data.results.map(itunesTrack).filter(Boolean) : null;
    done();
  }));
}
function albumOf(id) {
  for (var i = 0; i < albums.length; i++) if (albums[i].ids.indexOf(id) >= 0) return i;
  return -1;
}
audio.addEventListener('playing', function () {
  userStarted = true;
  audioErrors = 0;
});
audio.addEventListener('error', function () {
  var code = audio.error && audio.error.code;
  if (!userStarted || code === 1) return; // 1 = troca de faixa abortada
  if (++audioErrors >= 3) {
    toast('Não foi possível tocar agora. Confira a internet e tente de novo.');
    return;
  }
  toast('MediaError ' + code + (queue.length > 1 ? ' • Tentando a próxima…' : ' • Não foi possível tocar.'));
  if (queue.length > 1) advance(1);
});
window.addEventListener('online', function () {
  if (!online) loadTrending();
});
window.addEventListener('offline', function () {
  toast('Sem internet, tocando prévias do aparelho.');
});
(function initOnline() {
  // Curtidas online salvas voltam para a biblioteca.
  (prefs.likedOnline || []).forEach(function (data) {
    var id = registerTrack(data);
    if (id >= 0 && prefs.likes.indexOf(id) < 0) prefs.likes.push(id);
  });
  // Destaques salvos pintam a home na hora; a busca real confirma em seguida.
  try {
    var cache = JSON.parse(localStorage.getItem('lume:trending:1') || 'null');
    if (cache && Array.isArray(cache.tracks) && Date.now() - cache.at < 86400000) {
      var ids = cache.tracks.map(registerTrack).filter(function (id) {
        return id >= 0;
      });
      if (ids.length >= 4) applyTrending(ids);
    }
  } catch (e) {}
  loadTrending();
})();
if (!$('#pages').children.length) rebuildHome();
planClock();
moveLens();
setVolume(prefs.volume);
if (!userStarted && !audio.getAttribute('src')) loadSong(0, false);

// Um único caminho de entrada para o D-pad da Activity e para o menu nativo.
function remoteKey(cmd) {
  document.body.classList.add('keys');
  var asleep = wake();
  if (asleep) focusOn($('#play'));
  var el = document.activeElement;
  if (cmd !== 'OK') {
    if (el && el.id === 'query' && cmd === 'Right') return focusOn(query ? $('#clear') : $('[data-do="keyboard"]'));
    moveFocus(cmd);
    return;
  }
  if (!el || el === document.body) {
    if (modal.open) return focusOn($('button', modal));
    if (page === 'home') {
      focusOn($('#heroPlay'));
      return actions.heroPlay();
    }
    return focusOn(page === 'player' ? $('#play') : $('nav [aria-current]'));
  }
  if (el.id === 'query') return keyboard();
  if (el.id === 'volume') return actions.mute();
  if (el.id === 'progress') return focusOn($('#play'));
  if (el.closest('#pages')) {
    goHero(+el.dataset.hero);
    focusOn($('#heroPlay'));
    return;
  }
  if (el.tagName === 'BUTTON') el.click();
}
(function () {
  var lastReport = '';
  function report() {
    if (!window.LumeMusic || !userStarted) return;
    var t = songs[current],
      pos = audio.currentTime || 0;
    var dur = Number.isFinite(audio.duration) && audio.duration > 0 ? audio.duration : t.len || 0;
    var stamp = [current, playing(), Math.floor(pos), Math.round(dur)].join('|');
    if (stamp === lastReport) return;
    lastReport = stamp;
    var badge = t.preview ? 'Prévia 30s' : t.source === 'audius' ? 'Completa' : '';
    var image = artSmall(current);
    LumeMusic.state(t.name, t.by, t.album || queueName || '', playing(), pos, dur, current, image.indexOf('data:') === 0 ? '' : image, badge, parseFloat(t.pos || '50') / 100);
  }
  ['timeupdate', 'playing', 'pause', 'play', 'seeked', 'loadedmetadata', 'durationchange', 'ended', 'error'].forEach(function (name) {
    return audio.addEventListener(name, report);
  });
  window.LumeCmd = function (cmd) {
    if (cmd === 'toggle') toggle();else if (cmd === 'next') advance(1);else if (cmd === 'prev') advance(-1);else if (cmd === 'play') start();else if (cmd === 'stop' || cmd === 'pause') audio.pause();else if (cmd === 'open') {
      document.body.classList.add('keys');
      if (modal.open) dismiss();
      if (page !== 'player') go('player', true);
      wake();
      focusOn($('#play'));
    } else remoteKey(cmd);
    report();
  };
  window.LumeVisible = function (on) {
    showing = !!on;
    visibilityChanged();
    report();
  };
  if (window.LumeMusic && LumeMusic.ready) {
    document.body.classList.add('keys');
    focusOn($('#heroPlay'));
    LumeMusic.ready();
  }
})();
