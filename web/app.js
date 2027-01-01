/* Shafin CW184 — web front end.
 * Every calculation is done by the C engine (engine.js / WebAssembly).
 * This file only draws the screen, handles the keys and passes text to C. */
'use strict';

/* ================================================================ engine */
const E = {};
let M = null;

function bindEngine(mod) {
  M = mod;
  const w = (name, ret, args) => mod.cwrap(name, ret, args);
  const J = (f) => (...a) => JSON.parse(f(...a));
  E.calc      = J(w('cw_calc', 'string', ['string', 'number']));
  E.quiet     = J(w('cw_eval_quiet', 'string', ['string']));
  E.format    = J(w('cw_format_ans', 'string', ['number']));
  E.set       = w('cw_set', null, ['number', 'number']);
  E.setVar    = w('cw_set_var', null, ['number', 'number', 'number']);
  E.storeAns  = w('cw_store_ans', null, ['number']);
  E.vars      = J(w('cw_get_vars', 'string', []));
  E.usedVars  = J(w('cw_used_vars', 'string', ['string']));
  E.solve     = J(w('cw_solve', 'string', ['string', 'number', 'number']));
  E.linear    = J(w('cw_linear', 'string', ['number']));
  E.poly      = J(w('cw_poly', 'string', ['number']));
  E.stats     = J(w('cw_stats', 'string', ['number', 'number', 'number']));
  E.estimate  = J(w('cw_stat_estimate', 'string', ['number', 'number']));
  E.matSet    = w('cw_matrix_set', null, ['number', 'number', 'number']);
  E.matGet    = J(w('cw_matrix_get', 'string', ['number']));
  E.vecSet    = w('cw_vector_set', null, ['number', 'number']);
  E.vecGet    = J(w('cw_vector_get', 'string', ['number']));
  E.dist      = J(w('cw_dist', 'string', ['number', 'number', 'number', 'number', 'number']));
  E.ineq      = J(w('cw_ineq', 'string', ['number', 'number']));
  E.ratio     = J(w('cw_ratio', 'string', ['number', 'number', 'number', 'number']));
  E.table     = J(w('cw_table', 'string', ['string', 'string', 'number', 'number', 'number']));
  E.ssSet     = J(w('cw_ss_set', 'string', ['number', 'number', 'string']));
  E.ssFill    = J(w('cw_ss_fill', 'string', ['string', 'number', 'number', 'number', 'number']));
  E.ssCopy    = J(w('cw_ss_copy', 'string', ['number', 'number', 'number', 'number', 'number']));
  E.ssRecalc  = w('cw_ss_recalc', null, []);
  E.ssClear   = w('cw_ss_clear', null, []);
  E.ssGet     = J(w('cw_ss_get', 'string', []));
  E.units     = J(w('cw_units_list', 'string', []));
  E.multi     = J(w('cw_stats_multi', 'string', ['number', 'number']));
  E.multiPred = J(w('cw_stats_multi_predict', 'string', []));
  E.history   = J(w('cw_history', 'string', []));
  E.histClear = w('cw_history_clear', null, []);
  E.constants = J(w('cw_constants', 'string', []));
  E.reset     = w('cw_clear_all', null, []);
  const buf = w('cw_buffer', 'number', [])();
  E.put = (values, offset = 0) => values.forEach((v, i) => mod.setValue(buf + 8 * (i + offset), v, 'double'));
}

/* ================================================================ tokens */
const T = (d, e, k) => ({ d, e: e === undefined ? d : e, k: k || '' });
const FN = (d, e) => T(d, e === undefined ? d : e, 'fn');
const CONST = (d, e) => T(d, e === undefined ? d : e, 'const');

const INS = {
  add: T('+'), sub: T('−', '-'), mul: T('×'), div: T('÷'), frac: T('/'),
  lp: T('('), rp: T(')'), comma: T(','), eq: T('='), pow: T('^'),
  sq: T('²'), cube: T('³'), inv: T('⁻¹'), fact: T('!'), pct: T('%'), deg: T('°'),
  pi: CONST('π'), e: CONST('e'), i: CONST('i'), angle: T('∠'), exp10: T('ᴇ'),
  sqrt: FN('√('), cbrt: FN('∛('), root: FN('root('),
  log: FN('log('), logab: FN('logₐb(', 'log('), tenx: FN('10^('), ln: FN('ln('), ex: FN('e^('),
  sin: FN('sin('), cos: FN('cos('), tan: FN('tan('),
  asin: FN('sin⁻¹('), acos: FN('cos⁻¹('), atan: FN('tan⁻¹('),
  sinh: FN('sinh('), cosh: FN('cosh('), tanh: FN('tanh('),
  asinh: FN('sinh⁻¹('), acosh: FN('cosh⁻¹('), atanh: FN('tanh⁻¹('),
  x: T('x'), y: T('y'), z: T('z'), ans: CONST('Ans'), ran: CONST('Ran#'),
  npr: FN('P', 'nPr'), ncr: FN('C', 'nCr'), abs: FN('Abs('),
  integ: FN('∫('), deriv: FN('d/dx('), sum: FN('Σ('),
  pol: FN('Pol('), rec: FN('Rec('), int: FN('Int('), intg: FN('Intg('), rnd: FN('Rnd('),
  gcd: FN('GCD('), lcm: FN('LCM('), ranint: FN('RanInt('),
  det: FN('det('), trn: FN('trn('), ident: FN('Identity('),
  ref: FN('Ref('), rref: FN('Rref('), rank: FN('Rank('), trace: FN('Trace('),
  dot: T('•'), vangle: FN('Angle('), unitv: FN('UnitV('),
  conj: FN('Conj('), arg: FN('Arg('), rep: FN('ReP('), imp: FN('ImP('),
  and: FN(' and '), or: FN(' or '), xor: FN(' xor '), xnor: FN(' xnor '),
  not: FN('Not('), neg: FN('Neg('),
  ssum: FN('Sum('), smin: FN('Min('), smax: FN('Max('), smean: FN('Mean('),
  colon: T(':'), dollar: T('$'),
};
for (const d of '0123456789.') INS[d] = T(d);
for (const v of 'ABCDEFGHIJ') INS['v' + v] = T(v);
['A', 'B', 'C', 'D'].forEach((m) => { INS['mat' + m] = CONST('Mat' + m); INS['vct' + m] = CONST('Vct' + m); });
INS.matAns = CONST('MatAns');
INS.vctAns = CONST('VctAns');

const ENG_SYMBOLS = [
  ['k', 'kilo', 3], ['M', 'mega', 6], ['G', 'giga', 9], ['T', 'tera', 12], ['P', 'peta', 15], ['E', 'exa', 18],
  ['m', 'milli', -3], ['µ', 'micro', -6], ['n', 'nano', -9], ['p', 'pico', -12], ['f', 'femto', -15],
];

/* ================================================================ apps and keys */
const APPS = [
  { id: 'calc',    name: 'Calculate',    ico: '1+2',  engine: 0 },
  { id: 'stat',    name: 'Statistics',   ico: 'x̄σ',   engine: 0 },
  { id: 'dist',    name: 'Distribution', ico: 'P(X)', engine: 0 },
  { id: 'sheet',   name: 'Spreadsheet',  ico: 'A1:J', engine: 0 },
  { id: 'table',   name: 'Table',        ico: 'f(x)', engine: 0 },
  { id: 'eq',      name: 'Equation',     ico: 'x=?',  engine: 0 },
  { id: 'ineq',    name: 'Inequality',   ico: 'x>0',  engine: 0 },
  { id: 'cplx',    name: 'Complex',      ico: 'a+bi', engine: 1 },
  { id: 'basen',   name: 'Base-N',       ico: '0x1F', engine: 2 },
  { id: 'matrix',  name: 'Matrix',       ico: '[ ]',  engine: 3 },
  { id: 'vector',  name: 'Vector',       ico: '→v',   engine: 4 },
  { id: 'ratio',   name: 'Ratio',        ico: 'a:b',  engine: 0 },
  { id: 'mathbox', name: 'Math Box',     ico: '⚂',    engine: 0 },
];
const HOME_COLS = 4;

/* [key id, label, shift id, shift label, class] */
const FN_KEYS = [
  ['shift', 'SHIFT', null, '', 'k-shift k-small'], ['var', 'VARIABLE', 'sto', 'STO', 'k-small'],
  ['func', 'FUNCTION', null, '', 'k-small'], ['cat', 'CATALOG', null, '', 'k-small'],
  ['fmt', 'FORMAT', 'sd', 'S⇔D', 'k-small'], ['inv', 'x⁻¹', 'fact', 'x!', ''],
  ['x', 'x', 'y', 'y', ''], ['frac', 'a/b', 'z', 'z', ''], ['sqrt', '√', 'cbrt', '∛', ''],
  ['sq', 'x²', 'cube', 'x³', ''], ['pow', 'xʸ', 'root', 'ˣ√', ''], ['log', 'log', 'tenx', '10ˣ', ''],
  ['ln', 'ln', 'ex', 'eˣ', ''], ['sin', 'sin', 'asin', 'sin⁻¹', ''], ['cos', 'cos', 'acos', 'cos⁻¹', ''],
  ['tan', 'tan', 'atan', 'tan⁻¹', ''], ['lp', '(', 'comma', ',', ''], ['rp', ')', 'eq', '=', ''],
];
const NUM_KEYS = [
  ['7', '7', 'pi', 'π', ''], ['8', '8', 'e', 'e', ''], ['9', '9', 'i', 'i', ''],
  ['del', 'DEL', null, '', 'k-del'], ['ac', 'AC', null, '', 'k-ac'],
  ['4', '4', 'logab', 'logₐb', ''], ['5', '5', 'npr', 'nPr', ''], ['6', '6', 'ncr', 'nCr', ''],
  ['mul', '×', 'pct', '%', 'k-op'], ['div', '÷', 'deg', '°', 'k-op'],
  ['1', '1', 'abs', 'Abs', ''], ['2', '2', 'angle', '∠', ''], ['3', '3', 'ran', 'Ran#', ''],
  ['add', '+', 'pol', 'Pol', 'k-op'], ['sub', '−', 'rec', 'Rec', 'k-op'],
  ['0', '0', 'integ', '∫', ''], ['.', '.', 'deriv', 'd/dx', ''], ['exp10', '×10ˣ', 'sum', 'Σ', 'k-small'],
  ['ans', 'Ans', null, '', 'k-small'], ['exe', 'EXE', 'approx', '≈', 'k-exe'],
];

/* In Base-N some keys type hex digits and logic operators instead */
const BASEN_KEYS = {
  x: ['vA', 'A'], frac: ['vB', 'B'], sqrt: ['vC', 'C'], sq: ['vD', 'D'], pow: ['vE', 'E'], log: ['vF', 'F'],
  ln: ['and', 'and'], sin: ['or', 'or'], cos: ['xor', 'xor'], tan: ['xnor', 'xnor'], inv: ['not', 'Not'],
};
const BASEN_OFF = new Set(['.', 'exp10', 'pi', 'e', 'i', 'fact', 'npr', 'ncr', 'pct', 'deg', 'abs', 'angle',
  'ran', 'pol', 'rec', 'integ', 'deriv', 'sum', 'y', 'z', 'cbrt', 'cube', 'root', 'tenx', 'ex', 'asin', 'acos',
  'atan', 'eq', 'sd', 'approx']);


/* ================================================================ state */
const S = {
  ready: false,
  app: 'calc',
  shift: false,
  screen: 'home',
  homeSel: 0,
  homeTop: 0,
  menus: [],                 // stack of open menus
  ed: newEd(),               // the expression being typed
  mode: 'edit',              // edit | result | error | hist
  result: null,
  resultFmt: 0,
  err: null,
  histSel: 0,
  settings: { angle: 0, numfmt: 0, digits: 0, mixed: 0, polar: 0, base: 10, eng: 0, comma: 0, sep: 0, buzz: 1 },
  table: null,               // every grid editor: equation, statistics, matrix, vector, forms, sheet
  list: null,                // result list screen
  prompt: null,              // one-line input: CALC, SOLVE, f(x) ...
  stat: { two: 0, multi: 0, reg: 0, freq: false, rows: [], computed: false },
  eqs: {},
  ineq: { n: 2, type: 0, coef: {} },
  dist: { type: 0, list: false, vals: {}, xs: [] },
  tbl: { f: 'x²', g: '', start: 1, end: 5, step: 1, type: 1 },
  ratio: { type: 0, vals: { A: 1, B: 1, C: 1, D: 1 } },
  mbox: { kind: 'dice', count: 1, tries: 10, same: 0, view: 0, last: null },
  sheet: { r: 0, c: 0, top: 0, left: 0, auto: true, showFormula: false, clip: null, cells: new Map() },
};
const appInfo = () => APPS.find((a) => a.id === S.app);

function newEd(tokens) { return { t: tokens ? tokens.slice() : [], c: tokens ? tokens.length : 0 }; }
function edStr(ed) { return ed.t.map((x) => x.e).join(''); }
function edInsert(ed, tok) { ed.t.splice(ed.c, 0, tok); ed.c++; }
function edDel(ed) { if (ed.c > 0) { ed.t.splice(ed.c - 1, 1); ed.c--; } }

/* ================================================================ helpers */
const esc = (s) => String(s).replace(/[&<>"]/g, (c) => ({ '&': '&amp;', '<': '&lt;', '>': '&gt;', '"': '&quot;' }[c]));
/* x̄ and x̂ have no single character in the fonts: draw the bar / hat with CSS */
const h = (s) => esc(s).replace(/x\u0304/g, '<span class="ovl">x</span>').replace(/x\u0302/g, '<span class="hat">x</span>');
const $ = (id) => document.getElementById(id);
const SUB = (n) => String(n).split('').map((d) => '₀₁₂₃₄₅₆₇₈₉'[+d]).join('');
const SUP = (n) => String(n).split('').map((d) => '⁰¹²³⁴⁵⁶⁷⁸⁹'[+d]).join('');
const clamp = (v, lo, hi) => Math.max(lo, Math.min(hi, v));

function save(key, value) { try { localStorage.setItem('cw184-' + key, JSON.stringify(value)); } catch (e) { /* private mode */ } }
function load(key) { try { return JSON.parse(localStorage.getItem('cw184-' + key) || 'null'); } catch (e) { return null; } }

/* Decimal mark and digit separator settings only change how numbers look */
function dispNum(text) {
  const s = S.settings;
  if (!s.comma && !s.sep) return text;
  return String(text).replace(/\d+(\.\d+)?/g, (m) => {
    let [a, b] = m.split('.');
    if (s.sep && a.length > 3) a = a.replace(/\B(?=(\d{3})+(?!\d))/g, s.comma ? '.' : ',');
    if (b === undefined) return a;
    return a + (s.comma ? ',' : '.') + b;
  });
}

function edHTML(ed, cursor, errAt) {
  let out = '';
  ed.t.forEach((tok, i) => {
    if (cursor && i === ed.c) out += '<span class="cursor"></span>';
    const cls = [tok.k, i === errAt ? 'err-mark' : ''].filter(Boolean).join(' ');
    out += cls ? `<span class="${cls}">${h(tok.d)}</span>` : h(tok.d);
  });
  if (cursor && ed.c === ed.t.length) out += '<span class="cursor"></span>';
  return out || (cursor ? '' : '&nbsp;');
}

/* show a result text nicely: fractions stacked, matrices as a grid */
function valueHTML(text) {
  if (text === null || text === undefined) return '';
  let m = /^(-?\d+) (\d+)\/(\d+)$/.exec(text);
  if (m) return `<span class="whole">${dispNum(m[1])}</span><span class="frac"><span>${dispNum(m[2])}</span><span>${dispNum(m[3])}</span></span>`;
  m = /^(-?)(\d+)\/(\d+)$/.exec(text);
  if (m) return `${m[1] ? '−' : ''}<span class="frac"><span>${dispNum(m[2])}</span><span>${dispNum(m[3])}</span></span>`;
  return h(dispNum(String(text).replace(/^-/, '−')));
}

function resultHTML(r) {
  if (!r) return '';
  if (r.kind === 'mat' || r.kind === 'vec') {
    if (r.cols > 4 || r.rows > 3) {
      return `<span class="mat-big">${r.kind === 'vec' ? 'VctAns' : 'MatAns'} ${r.kind === 'vec' ? r.cols : r.rows + '×' + r.cols}<small>OK to view</small></span>`;
    }
    const cells = r.cells.flat().map((c) => `<span>${valueHTML(c)}</span>`).join('');
    return `<span class="mat ${r.kind === 'vec' ? 'vec' : ''}" style="grid-template-columns:repeat(${r.cols},auto)">${cells}</span>`;
  }
  if (r.kind === 'pair') {
    return `<span class="pair"><span>${r.pairNames[0]}=${valueHTML(r.pair[0])}</span><span>${r.pairNames[1]}=${valueHTML(r.pair[1])}</span></span>`;
  }
  return valueHTML(r.text);
}

function byteLen(s) { return new TextEncoder().encode(s).length; }

/* engine error position (bytes) -> token index */
function tokenAt(ed, pos) {
  let n = 0;
  for (let i = 0; i < ed.t.length; i++) {
    n += byteLen(ed.t[i].e);
    if (n > pos) return i;
  }
  return ed.t.length;
}

/* engine text -> tokens (for History, editing a cell again, f(x) ...) */
function tokensFrom(expr) {
  const names = Object.values(INS).filter((t) => t.e.length > 1).sort((a, b) => b.e.length - a.e.length);
  const toks = [];
  let i = 0;
  while (i < expr.length) {
    const hit = names.find((t) => expr.startsWith(t.e, i));
    if (hit) { toks.push(hit); i += hit.e.length; continue; }
    if (expr[i] === '{') {
      const j = expr.indexOf('}', i);
      const code = expr.slice(i + 1, j);
      toks.push(constTok(code));
      i = j + 1; continue;
    }
    const conv = /^([^\s▶]+?)▶(\S+?)(?=$|[+\-×÷)^,]|▶)/.exec(expr.slice(i));
    if (conv && unitCodes().has(conv[1]) && unitCodes().has(conv[2])) {
      toks.push(T(conv[0], conv[0], 'fn')); i += conv[0].length; continue;
    }
    const ch = String.fromCodePoint(expr.codePointAt(i));
    toks.push(ch === '-' ? INS.sub : T(ch));
    i += ch.length;
  }
  return toks;
}
let unitCache = null;
function unitCodes() { if (!unitCache) unitCache = new Set(E.units().map((u) => u.code)); return unitCache; }

function applySettings() {
  const s = S.settings;
  E.set(0, s.angle); E.set(1, s.numfmt); E.set(2, s.digits);
  E.set(3, s.mixed); E.set(4, s.polar); E.set(5, s.base); E.set(6, s.eng);
  save('settings', s);
}

/* how many rows and columns fit on the screen right now (the LCD is taller on a phone) */
function lcdRows(rowPx, reserve) {
  const el = $('screen');
  const hgt = el ? el.clientHeight : 180;
  return Math.max(3, Math.floor((hgt - reserve) / rowPx));
}
function lcdCols(colPx, reserve) {
  const el = $('screen');
  const w = el ? el.clientWidth : 340;
  return Math.max(2, Math.floor((w - reserve) / colPx));
}

/* ================================================================ menus */
function openMenu(title, items, opts = {}) {
  S.menus.push({ title, items, sel: opts.sel || 0, top: 0 });
}
function closeMenus() { S.menus = []; }

function menuKey(k) {
  const m = S.menus[S.menus.length - 1];
  const n = m.items.length;
  if (k === 'up') m.sel = (m.sel - 1 + n) % n;
  else if (k === 'down') m.sel = (m.sel + 1) % n;
  else if (k === 'back' || k === 'left') S.menus.pop();
  else if (k === 'ac') closeMenus();
  else if (k === 'ok' || k === 'exe' || k === 'right') choose(m.sel);
  else if (/^[1-9]$/.test(k) && +k <= n) choose(+k - 1);
  else return false;
  return true;

  function choose(i) {
    const it = m.items[i];
    if (!it) return;
    if (it.sub) { openMenu(it.title || it.label, it.sub()); return; }
    closeMenus();
    if (it.act) it.act();
  }
}

function insertTokens(...toks) {
  const ed = activeEditor();
  if (!ed) return;
  beginTyping(toks[0]);
  toks.forEach((t) => edInsert(activeEditor(), t));
}
const ins = (label, ...toks) => ({ label, act: () => insertTokens(...toks) });

function functionMenu() {
  if (S.app === 'basen') {
    const base = (label, b) => ({ label, tick: S.settings.base === b, act: () => { S.settings.base = b; applySettings(); } });
    return [
      base('Decimal', 10), base('Hexadecimal', 16), base('Binary', 2), base('Octal', 8),
      ins('and', INS.and), ins('or', INS.or), ins('xor', INS.xor), ins('xnor', INS.xnor),
      ins('Not(', INS.not), ins('Neg(', INS.neg),
    ];
  }
  const items = [
    ins('∫ definite integral', INS.integ), ins('d/dx derivative at a point', INS.deriv),
    ins('Σ sum', INS.sum), ins('logₐb', INS.logab),
    { label: 'Hyperbolic', sub: () => [ins('sinh', INS.sinh), ins('cosh', INS.cosh), ins('tanh', INS.tanh),
      ins('sinh⁻¹', INS.asinh), ins('cosh⁻¹', INS.acosh), ins('tanh⁻¹', INS.atanh)] },
    { label: 'Probability', sub: () => [ins('x!', INS.fact), ins('nPr', INS.npr), ins('nCr', INS.ncr),
      ins('%', INS.pct), ins('Ran#', INS.ran), ins('RanInt', INS.ranint)] },
    { label: 'Numeric', sub: () => [ins('Abs', INS.abs), ins('Rnd', INS.rnd), ins('Int', INS.int),
      ins('Intg', INS.intg), ins('GCD', INS.gcd), ins('LCM', INS.lcm)] },
    { label: 'Angle and coordinates', sub: () => [ins('°  degree mark', INS.deg), ins('Pol(x,y)', INS.pol), ins('Rec(r,θ)', INS.rec)] },
  ];
  if (S.app === 'cplx') {
    items.unshift(ins('i', INS.i), ins('∠ polar form', INS.angle), ins('Conj  conjugate', INS.conj),
      ins('Arg  argument', INS.arg), ins('ReP  real part', INS.rep), ins('ImP  imaginary part', INS.imp));
  }
  if (S.app === 'matrix') {
    items.unshift(ins('det  determinant', INS.det), ins('trn  transpose', INS.trn),
      ins('⁻¹  inverse', INS.inv), ins('²  squared', INS.sq), ins('³  cubed', INS.cube),
      ins('Identity(n)', INS.ident), ins('Abs  each cell', INS.abs),
      ins('Ref  row echelon form', INS.ref), ins('Rref  reduced row echelon', INS.rref),
      ins('Rank', INS.rank), ins('Trace', INS.trace));
  }
  if (S.app === 'vector') {
    items.unshift(ins('•  dot product', INS.dot), ins('×  cross product', INS.mul),
      ins('Angle(a,b)', INS.vangle), ins('UnitV  unit vector', INS.unitv), ins('Abs  length', INS.abs));
  }
  if (S.app === 'sheet') {
    const letters = 'ABCDEFGHIJ'.split('');
    items.unshift(
      ins('Sum(  e.g. Sum(A1:A5)', INS.ssum), ins('Mean(', INS.smean), ins('Min(', INS.smin), ins('Max(', INS.smax),
      { label: 'Column letter A–J', sub: () => letters.map((l) => ins(l, INS['v' + l])) },
      ins(':  range', INS.colon), ins('$  fixed reference', INS.dollar), ins('=  start a formula', INS.eq),
    );
  }
  return items;
}

/* how a constant looks on the screen: {sigma} is shown as σ */
const CONST_SYM = {
  hbar: 'ħ', eps0: 'ε₀', mu0: 'μ₀', Z0: 'Z₀', lP: 'lₚ', tP: 'tₚ', muN: 'μN', muB: 'μB', Phi0: 'Φ₀', G0: 'G₀',
  KJ: 'KJ', RK: 'RK', mp: 'mp', mn: 'mn', me: 'me', mmu: 'mμ', a0: 'a₀', alpha: 'α', re: 're', lc: 'λc',
  gp: 'γp', lcp: 'λcp', lcn: 'λcn', Rinf: 'R∞', mup: 'μp', mue: 'μe', mun: 'μn', mumu: 'μμ', mtau: 'mτ',
  NA: 'NA', Vm: 'Vm', c1: 'c₁', c2: 'c₂', sigma: 'σ', RK90: 'RK-90', KJ90: 'KJ-90', c: 'c₀', q: 'e',
};
const constTok = (code) => CONST(CONST_SYM[code] || code, '{' + code + '}');

const CONST_GROUPS = [['Universal', 0, 9], ['Electromagnetic', 9, 16], ['Atomic & nuclear', 16, 33],
  ['Physico-chemical', 33, 42], ['Adopted values', 42, 46], ['Other', 46, 47]];

function catalogMenu() {
  const consts = E.constants();
  const units = E.units();
  const groups = [...new Set(units.map((u) => u.group))];
  return [
    { label: 'Scientific constants', val: String(consts.length), sub: () => CONST_GROUPS.map(([name, a, b]) => ({
      label: name, sub: () => consts.slice(a, b).map((c) => ({
        label: CONST_SYM[c.code] || c.code, val: c.label, act: () => insertTokens(constTok(c.code)),
      })),
    })) },
    { label: 'Unit conversions', val: String(units.length), sub: () => groups.map((g) => ({
      label: g, sub: () => units.filter((u) => u.group === g).map((from) => ({
        label: from.code, val: from.name, title: `${from.code} ▶ ?`,
        sub: () => units.filter((u) => u.group === g && u.code !== from.code).map((to) => ({
          label: `${from.code}▶${to.code}`, val: to.name,
          act: () => insertTokens(T(`${from.code}▶${to.code}`, `${from.code}▶${to.code}`, 'fn')),
        })),
      })),
    })) },
    { label: 'Engineering symbols', sub: () => ENG_SYMBOLS.map(([sym, name, e]) => ({
      label: sym, val: `${name}  ×10${e < 0 ? '⁻' : ''}${SUP(Math.abs(e))}`,
      act: () => insertTokens(T(sym, 'ᴇ' + (e < 0 ? '-' : '') + Math.abs(e), 'const')),
    })) },
    { label: 'All functions', sub: () => functionMenu().flatMap((it) => (it.sub ? it.sub() : [it])).filter((it) => it.act) },
  ];
}

function variableMenu(store) {
  if (S.app === 'matrix' && !store) {
    return [0, 1, 2, 3, 4].map((id) => {
      const m = E.matGet(id), name = id === 4 ? 'MatAns' : 'Mat' + 'ABCD'[id];
      return { label: name, val: m.rows ? `${m.rows}×${m.cols}` : 'empty', act: () => insertTokens(INS[id === 4 ? 'matAns' : 'mat' + 'ABCD'[id]]) };
    });
  }
  if (S.app === 'vector' && !store) {
    return [0, 1, 2, 3, 4].map((id) => {
      const v = E.vecGet(id), name = id === 4 ? 'VctAns' : 'Vct' + 'ABCD'[id];
      return { label: name, val: v.size ? `${v.size} numbers` : 'empty', act: () => insertTokens(INS[id === 4 ? 'vctAns' : 'vct' + 'ABCD'[id]]) };
    });
  }
  return E.vars().map((v, i) => ({
    label: v.name, val: v.text,
    act: () => {
      if (store) { E.storeAns(i); flash(`Ans stored in ${v.name}`); }
      else insertTokens(T(v.name));
    },
  }));
}

function formatMenu() {
  const f = (label, kind) => ({ label, act: () => showFormat(kind) });
  const items = [f('Standard', 0), f('Decimal', 1), f('Improper fraction', 2), f('Mixed fraction', 3),
    f('Engineering', 4), f('Prime factors', 5), f('Degrees minutes seconds', 6)];
  if (S.app === 'cplx') items.push(f('Rectangular a+bi', 7), f('Polar r∠θ', 8));
  return items;
}

function settingsMenu() {
  const s = S.settings;
  const set = (key, v, extra) => () => { s[key] = v; Object.assign(s, extra || {}); applySettings(); render(); };
  const onOff = (key, labels) => [
    { label: labels[0], tick: !s[key], act: set(key, 0) },
    { label: labels[1], tick: !!s[key], act: set(key, 1) }];
  const angle = ['Degree', 'Radian', 'Gradian'];
  const fmt = s.numfmt === 1 ? `Fix ${s.digits}` : s.numfmt === 2 ? `Sci ${s.digits}` : s.numfmt === 3 ? 'Norm 2' : 'Norm 1';
  return [
    { label: 'Angle unit', val: angle[s.angle], sub: () => angle.map((a, i) => ({ label: a, tick: s.angle === i, act: set('angle', i) })) },
    { label: 'Number format', val: fmt, sub: () => [
      { label: 'Norm 1  (0.01 → 1×10⁻²)', tick: s.numfmt === 0, act: set('numfmt', 0, { digits: 0 }) },
      { label: 'Norm 2  (0.01 stays)', tick: s.numfmt === 3, act: set('numfmt', 3, { digits: 0 }) },
      { label: 'Fix: decimal places', sub: () => [...Array(10).keys()].map((d) => ({ label: `Fix ${d}`, tick: s.numfmt === 1 && s.digits === d, act: set('numfmt', 1, { digits: d }) })) },
      { label: 'Sci: significant digits', sub: () => [...Array(10).keys()].map((d) => ({ label: `Sci ${d + 1}`, tick: s.numfmt === 2 && s.digits === d + 1, act: set('numfmt', 2, { digits: d + 1 }) })) },
    ] },
    { label: 'Engineering symbols', val: s.eng ? 'on' : 'off', sub: () => onOff('eng', ['Off  12.5×10³', 'On  12.5k']) },
    { label: 'Fraction result', val: s.mixed ? 'mixed' : 'improper', sub: () => onOff('mixed', ['Improper  7/2', 'Mixed  3 1/2']) },
    { label: 'Complex result', val: s.polar ? 'r∠θ' : 'a+bi', sub: () => onOff('polar', ['a+bi', 'r∠θ']) },
    { label: 'Decimal mark', val: s.comma ? 'comma' : 'dot', sub: () => onOff('comma', ['Dot  1.5', 'Comma  1,5']) },
    { label: 'Digit separator', val: s.sep ? 'on' : 'off', sub: () => onOff('sep', ['Off  1234567', 'On  1,234,567']) },
    { label: 'Key vibration', val: s.buzz ? 'on' : 'off', sub: () => onOff('buzz', ['Off', 'On (phones)']) },
    { label: 'Reset', sub: () => [
      { label: 'Variables, matrices, vectors, history', act: () => {
        E.reset(); S.stat.rows = []; save('mats', null); save('vcts', null); refreshTape(); flash('Memory cleared');
      } },
      { label: 'Spreadsheet', act: () => { E.ssClear(); saveSheet(); flash('Spreadsheet cleared'); } },
      { label: 'Settings', act: () => { Object.assign(s, { angle: 0, numfmt: 0, digits: 0, mixed: 0, polar: 0, base: 10, eng: 0, comma: 0, sep: 0 }); applySettings(); flash('Settings reset'); } },
    ] },
    { label: 'About', act: () => { S.list = { title: 'Shafin CW184', items: aboutItems(), sel: 0, back: S.screen === 'list' ? 'home' : S.screen }; S.screen = 'list'; } },
  ];
}

function aboutItems() {
  return [['Engine', 'C99 → WebAssembly'], ['Apps', String(APPS.length)], ['Matrix', 'up to 10×10'],
    ['Vector', 'up to 10'], ['Spreadsheet', 'A–J × 100'], ['Equations', '10 unknowns'], ['Polynomials', 'degree 6'],
    ['Table', '200 rows'], ['Constants', '47'], ['Made by', 'Shafin Ahmed']];
}

function toolsMenu() {
  const t = S.table;
  if (S.screen === 'table') {
    if (t.kind === 'stat') return statTools();
    if (t.kind === 'eq') return [{ label: 'Solve', act: computeTable }, { label: 'Clear all coefficients', act: () => clearTable() }];
    if (t.kind === 'ineq') return [{ label: 'Solve', act: computeTable }, { label: 'Clear all coefficients', act: () => clearTable() }];
    if (t.kind === 'mat') return [{ label: 'Use in a calculation', act: computeTable }, { label: 'Clear this matrix', act: () => clearTable() }];
    if (t.kind === 'vec') return [{ label: 'Use in a calculation', act: computeTable }, { label: 'Clear this vector', act: () => clearTable() }];
    if (t.kind === 'sheet') return sheetTools();
    if (t.kind === 'dlist') return [{ label: 'Next: parameters', act: computeTable }, { label: 'Delete this row', act: deleteListRow }, { label: 'Clear the list', act: () => { S.dist.xs = []; openDistList(); } }];
    if (t.kind === 'form') return [{ label: t.okLabel || 'Calculate', act: computeTable }];
    if (t.kind === 'view' && t.tools) return t.tools();
    return [];
  }
  if (S.screen === 'list' && S.list.tools) return S.list.tools();
  const items = [
    { label: 'CALC  enter values for the variables', act: startCalc },
    { label: 'SOLVE  find x', act: startSolve },
    { label: 'History', act: () => { if (pastList().length) { S.mode = 'hist'; S.histSel = 0; } } },
    { label: 'Clear history', act: () => { E.histClear(); refreshTape(); } },
  ];
  if (S.app === 'matrix') items.unshift({ label: 'Define or edit a matrix', act: matrixMenuOpen });
  if (S.app === 'vector') items.unshift({ label: 'Define or edit a vector', act: vectorMenuOpen });
  if (S.app === 'basen' || S.app === 'matrix' || S.app === 'vector') return items.filter((i) => !/CALC|SOLVE/.test(i.label));
  return items;
}

/* ================================================================ screens */
function goHome() { closeMenus(); S.screen = 'home'; renderKeys(); }

const APP_MENUS = {
  eq: () => eqMenu(), stat: () => statMenu(), dist: () => distMenu(), table: () => tableMenu(),
  ineq: () => ineqMenu(), ratio: () => ratioMenu(), mathbox: () => mboxMenu(),
};

function openApp(id) {
  S.app = id;
  closeMenus();
  S.prompt = null; S.list = null;
  if (APP_MENUS[id]) { S.screen = 'blank'; openMenu(appInfo().name, APP_MENUS[id]()); }
  else if (id === 'matrix') { S.screen = 'calc'; S.ed = newEd(); S.mode = 'edit'; matrixMenuOpen(); }
  else if (id === 'vector') { S.screen = 'calc'; S.ed = newEd(); S.mode = 'edit'; vectorMenuOpen(); }
  else if (id === 'sheet') openSheet();
  else { S.screen = 'calc'; S.ed = newEd(); S.mode = 'edit'; S.result = null; }
  renderKeys();
}

function activeEditor() {
  if (S.menus.length) return null;
  if (S.screen === 'prompt') return S.prompt.ed;
  if (S.screen === 'table' && S.table.kind !== 'view') return S.table.ed;
  if (S.screen === 'calc') return S.ed;
  return null;
}

/* the first key after a result: an operator continues from Ans, anything else starts over */
function beginTyping(tok) {
  if (S.screen === 'table' && !S.table.editing) {
    S.table.editing = true;
    S.table.ed = newEd();
    return;
  }
  if (S.screen !== 'calc') return;
  if (S.mode === 'hist') S.mode = 'edit';
  if (S.mode === 'result' || S.mode === 'error') {
    const continues = ['+', '-', '×', '÷', '^', '²', '³', '⁻¹', '!', '%', '/', '•', ' and ', ' or ', ' xor ', ' xnor '].includes(tok.e)
      || /▶/.test(tok.e);
    const ansTok = S.app === 'matrix' ? INS.matAns : S.app === 'vector' ? INS.vctAns : INS.ans;
    S.ed = newEd(continues && S.mode === 'result' && S.result && S.result.kind !== 'pair' ? [ansTok] : []);
    S.mode = 'edit';
  }
}

function pastList() { return E.history(); }

/* ---------------------------------------------------------------- calculate */
function exe(approx) {
  const src = edStr(S.ed);
  if (!src.trim()) return;
  if (/(^|[^=<>])=([^=]|$)/.test(src) && S.app !== 'basen') { startSolve(); return; }
  const r = E.calc(src, appInfo().engine);
  if (!r.ok) { S.mode = 'error'; S.err = r; return; }
  S.result = r;
  S.resultFmt = 0;
  S.mode = 'result';
  if (approx && r.kind === 'num' && r.dec !== r.text) { S.result = E.format(1); S.resultFmt = 1; }
  refreshTape();
}

function showFormat(kind) {
  if (S.mode !== 'result' || !S.result || S.result.kind === 'mat' || S.result.kind === 'vec') return;
  const r = E.format(kind);
  if (!r.ok) { S.mode = 'error'; S.err = r; return; }
  S.result = r;
  S.resultFmt = kind;
}

/* a big matrix or vector answer opens in a grid you can scroll */
function viewAnswer(r) {
  const vals = r.cells.map((row) => row.map((c) => ({ text: c })));
  S.table = makeTable('view', r.kind === 'vec' ? `VctAns  ${r.cols}` : `MatAns  ${r.rows}×${r.cols}`,
    [...Array(r.cols).keys()].map((c) => String(c + 1)), r.rows, r.cols, null);
  S.table.cells = vals;
  S.table.back = () => { S.screen = 'calc'; };
  S.screen = 'table';
}

function calcKey(k) {
  if (S.mode === 'hist') {
    const past = pastList();
    if (k === 'up') S.histSel = Math.min(S.histSel + 1, past.length - 1);
    else if (k === 'down') { if (S.histSel === 0) S.mode = 'edit'; else S.histSel--; }
    else if (k === 'exe' || k === 'ok' || k === 'right' || k === 'left') { useExpression(past[S.histSel].expr); }
    else if (k === 'back' || k === 'ac') S.mode = 'edit';
    else return false;
    return true;
  }
  if (S.mode === 'error') {
    if (['back', 'left', 'right', 'del', 'ac', 'ok'].includes(k)) {
      S.mode = 'edit';
      if (k === 'ac') S.ed = newEd();
      else S.ed.c = Math.min(tokenAt(S.ed, S.err.pos < 0 ? 1e9 : S.err.pos), S.ed.t.length);
      return true;
    }
  }
  switch (k) {
    case 'exe': exe(false); return true;
    case 'approx': exe(true); return true;
    case 'ok':
      if (S.mode === 'result' && S.result && (S.result.kind === 'mat' || S.result.kind === 'vec')) { viewAnswer(S.result); return true; }
      exe(false); return true;
    case 'ac': S.ed = newEd(); S.mode = 'edit'; S.result = null; return true;
    case 'del':
      if (S.mode === 'result') S.mode = 'edit';
      edDel(S.ed); return true;
    case 'left':
      if (S.mode === 'result') { S.mode = 'edit'; S.ed.c = S.ed.t.length; return true; }
      S.ed.c = S.ed.c > 0 ? S.ed.c - 1 : S.ed.t.length; return true;
    case 'right':
      if (S.mode === 'result') { S.mode = 'edit'; S.ed.c = 0; return true; }
      S.ed.c = S.ed.c < S.ed.t.length ? S.ed.c + 1 : 0; return true;
    case 'up':
      if (pastList().length) { S.mode = 'hist'; S.histSel = 0; }
      return true;
    case 'down': return true;
    case 'fmt':
      if (S.mode === 'result' && S.result && S.result.kind !== 'mat' && S.result.kind !== 'vec' && S.app !== 'basen') openMenu('Format', formatMenu());
      return true;
    case 'sd':
      if (S.mode === 'result' && S.result && S.result.kind === 'num') showFormat(S.resultFmt === 1 ? 0 : 1);
      return true;
    case 'back':
      if (S.app === 'matrix') { matrixMenuOpen(); return true; }
      if (S.app === 'vector') { vectorMenuOpen(); return true; }
      if (S.mode === 'result') { S.mode = 'edit'; return true; }
      return true;
  }
  return false;
}

function useExpression(expr) {
  S.ed = newEd(tokensFrom(expr));
  S.mode = 'edit';
}

/* ---------------------------------------------------------------- CALC and SOLVE */
function startCalc() {
  if (S.screen !== 'calc') return;
  const src = edStr(S.ed);
  if (!src.trim()) { flash('Type an expression with variables first'); return; }
  const used = E.usedVars(src.replace(/=.*/, ''));
  if (!used.length) { exe(false); return; }
  const queue = used.slice();
  askNext();
  function askNext() {
    if (!queue.length) { S.screen = 'calc'; S.prompt = null; exe(false); return; }
    const v = queue.shift(), cur = E.vars()[v];
    S.prompt = {
      title: 'CALC', label: `${cur.name} =`, hint: `now ${cur.text} · EXE keeps it`, ed: newEd(), back: 'calc',
      done: (text) => {
        if (text.trim()) {
          const r = E.quiet(text);
          if (!r.ok) return r.err;
          E.setVar(v, r.re, r.im || 0);
        }
        askNext();
        return null;
      },
    };
    S.screen = 'prompt';
  }
}

function startSolve() {
  if (S.screen !== 'calc') return;
  const src = edStr(S.ed);
  if (!src.trim()) { flash('Type an equation, e.g. x²+x=6'); return; }
  const used = E.usedVars(src);
  if (!used.length) { S.mode = 'error'; S.err = { err: 'Variable ERROR', pos: -1 }; return; }
  const v = used.includes(6) ? 6 : used[0];
  const cur = E.vars()[v];
  S.prompt = {
    title: 'SOLVE', label: `start ${cur.name} =`, hint: `now ${cur.text} · EXE solves`, ed: newEd(), back: 'calc',
    done: (text) => {
      let guess = cur.re;
      if (text.trim()) { const g = E.quiet(text); if (!g.ok) return g.err; guess = g.re; }
      const r = E.solve(src, v, guess);
      S.screen = 'calc'; S.prompt = null;
      if (!r.ok) { S.mode = 'error'; S.err = r; return null; }
      S.mode = 'result';
      S.result = { kind: 'pair', pairNames: [r.var, 'L−R'], pair: [r.value, r.lr] };
      refreshTape();
      return null;
    },
  };
  S.screen = 'prompt';
}

function promptKey(k) {
  const p = S.prompt;
  if (k === 'exe' || k === 'ok') { const e = p.done(edStr(p.ed)); if (e) p.error = e; return true; }
  if (k === 'back') { if (typeof p.back === 'function') p.back(); else S.screen = p.back; S.prompt = null; return true; }
  if (k === 'ac') { p.ed = newEd(); p.error = null; return true; }
  if (k === 'del') { edDel(p.ed); p.error = null; return true; }
  if (k === 'left') { p.ed.c = Math.max(0, p.ed.c - 1); return true; }
  if (k === 'right') { p.ed.c = Math.min(p.ed.t.length, p.ed.c + 1); return true; }
  return false;
}

/* ---------------------------------------------------------------- grids
 * One editor for every grid: equation coefficients, statistics data, matrices,
 * vectors, the Distribution list, forms (named fields) and read-only views.
 * Big grids scroll: only the rows and columns that fit on the LCD are drawn. */
function makeTable(kind, title, headers, rows, cols, values, opts = {}) {
  const cells = [];
  for (let r = 0; r < rows; r++) {
    cells.push([]);
    for (let c = 0; c < cols; c++) {
      const v = values && values[r] && values[r][c] !== undefined ? values[r][c] : (opts.blank ? null : 0);
      cells[r].push(v === null ? null : { v, text: fmtNum(v) });
    }
  }
  return { kind, title, headers, cells, r: 0, c: 0, top: 0, left: 0, editing: false, ed: newEd(), ...opts };
}

function fmtNum(v) {
  if (v === null || v === undefined) return '';
  const r = E.quiet(String(v));
  return r.ok ? r.text : String(v);
}

/* a form: one value per named row, e.g. x, σ, µ for the normal distribution */
function makeForm(title, fields, onOk, opts = {}) {
  const t = makeTable('form', title, ['value'], fields.length, 1, fields.map((f) => [f.value]));
  t.rowLabels = fields.map((f) => f.label);
  t.keys = fields.map((f) => f.key);
  t.onOk = onOk;
  Object.assign(t, opts);
  return t;
}
function formValues(t) {
  const o = {};
  t.keys.forEach((k, i) => { o[k] = t.cells[i][0] ? t.cells[i][0].v : 0; });
  return o;
}

function tableKey(k) {
  const t = S.table;
  if (t.kind === 'sheet') return sheetKey(k);
  const rows = t.cells.length, cols = t.headers.length;
  if (t.editing) {
    if (k === 'exe' || k === 'ok') {
      const src = edStr(t.ed);
      if (src.trim()) {
        const r = E.quiet(src);
        if (!r.ok) { t.error = r.err; return true; }
        t.cells[t.r][t.c] = { v: r.re, text: r.text };
      }
      t.editing = false; t.error = null;
      advance();
      return true;
    }
    if (k === 'ac' || k === 'back') { t.editing = false; t.error = null; return true; }
    if (k === 'del') { edDel(t.ed); return true; }
    if (k === 'left') { t.ed.c = Math.max(0, t.ed.c - 1); return true; }
    if (k === 'right') { t.ed.c = Math.min(t.ed.t.length, t.ed.c + 1); return true; }
    return false;
  }
  switch (k) {
    case 'up': t.r = Math.max(0, t.r - 1); break;
    case 'down': t.r = Math.min(rows - 1, t.r + 1); break;
    case 'left': t.c = Math.max(0, t.c - 1); break;
    case 'right': t.c = Math.min(cols - 1, t.c + 1); break;
    case 'exe':
      if (t.kind === 'stat' || t.kind === 'dlist' || t.kind === 'view') t.r = Math.min(rows - 1, t.r + 1);
      else if (t.kind === 'form') { if (t.r < rows - 1) t.r++; else computeTable(); }
      else computeTable();
      break;
    case 'ok': computeTable(); break;
    case 'del':
      if (t.kind === 'view') break;
      if (t.kind === 'stat' || t.kind === 'dlist') { if (t.cells[t.r][t.c]) t.cells[t.r][t.c] = t.headers[t.c] === 'Freq' ? { v: 1, text: '1' } : null; }
      else t.cells[t.r][t.c] = { v: 0, text: '0' };
      saveTable();
      break;
    case 'back': tableBack(); break;
    case 'ac': break;
    default:
      if (t.kind === 'view') return true;        // nothing to type in a view
      return false;
  }
  return true;

  function advance() {
    if (t.kind === 'stat' || t.kind === 'dlist') {
      /* x then y (and x₁, x₂ … in Multi-Variable), then the next row */
      const dataCols = t.headers.filter((hd) => hd !== 'Freq').length;
      if (t.c < dataCols - 1 && (t.cells[t.r][t.c + 1] === null || S.stat.multi)) t.c++;
      else { t.c = 0; t.r++; }
      if (t.r >= t.cells.length) t.cells.push(t.headers.map((hd) => (hd === 'Freq' ? { v: 1, text: '1' } : null)));
      ensureStatRow();
    } else if (t.kind === 'form') { if (t.r < rows - 1) t.r++; }
    else if (t.c < cols - 1) t.c++;
    else if (t.r < rows - 1) { t.r++; t.c = 0; }
    saveTable();
  }
}

function ensureStatRow() {
  const t = S.table;
  const max = t.kind === 'dlist' ? 45 : S.stat.multi ? 100 : 160;
  const last = t.cells[t.cells.length - 1];
  if (t.cells.length < max && last.some((c, i) => c && t.headers[i] !== 'Freq')) t.cells.push(t.headers.map((hd) => (hd === 'Freq' ? { v: 1, text: '1' } : null)));
  if (t.cells.length > max) t.cells.length = max;
  t.r = Math.min(t.r, t.cells.length - 1);
  for (const row of t.cells) if (t.headers.includes('Freq') && !row[t.headers.indexOf('Freq')]) row[t.headers.indexOf('Freq')] = { v: 1, text: '1' };
}

function clearTable() {
  const t = S.table;
  if (t.kind === 'stat') { S.stat.rows = []; openStatEditor(); return; }
  t.cells = t.cells.map((row) => row.map(() => ({ v: 0, text: '0' })));
  saveTable();
}

function saveTable() {
  const t = S.table;
  if (t.kind === 'mat') {
    E.put(t.cells.flat().map((c) => (c ? c.v : 0)));
    E.matSet(t.id, t.cells.length, t.headers.length);
    saveMemory();
  } else if (t.kind === 'vec') {
    E.put(t.cells[0].map((c) => (c ? c.v : 0)));
    E.vecSet(t.id, t.headers.length);
    saveMemory();
  } else if (t.kind === 'eq') {
    S.eqs[t.key] = t.cells.map((row) => row.map((c) => c.v));
  } else if (t.kind === 'ineq') {
    S.ineq.coef[t.n] = t.cells[0].map((c) => c.v);
  } else if (t.kind === 'stat') {
    S.stat.rows = t.cells.map((row) => row.map((c) => (c ? c.v : null)));
  } else if (t.kind === 'dlist') {
    S.dist.xs = t.cells.map((row) => (row[0] ? row[0].v : null)).filter((v) => v !== null);
  } else if (t.kind === 'form' && t.store) {
    t.store(formValues(t));
  }
}

function tableBack() {
  const t = S.table;
  if (t.back) { t.back(); return; }
  if (t.kind === 'mat') { matrixMenuOpen(); return; }
  if (t.kind === 'vec') { vectorMenuOpen(); return; }
  S.screen = 'blank';
  openMenu(appInfo().name, APP_MENUS[S.app] ? APP_MENUS[S.app]() : []);
}

function computeTable() {
  const t = S.table;
  saveTable();
  if (t.kind === 'eq') solveEquation();
  else if (t.kind === 'ineq') solveInequality();
  else if (t.kind === 'stat') statResults();
  else if (t.kind === 'mat') { S.screen = 'calc'; S.ed = newEd([INS['mat' + 'ABCD'[t.id]]]); S.mode = 'edit'; }
  else if (t.kind === 'vec') { S.screen = 'calc'; S.ed = newEd([INS['vct' + 'ABCD'[t.id]]]); S.mode = 'edit'; }
  else if (t.kind === 'dlist') distParams();
  else if (t.kind === 'form') { const e = t.onOk(formValues(t)); if (e) t.error = e; }
  else if (t.kind === 'view' && t.onOk) t.onOk();
}

/* ---------------------------------------------------------------- Equation */
function eqMenu() {
  return [
    { label: 'Simultaneous equations', val: '2–10', sub: () => [2, 3, 4, 5, 6, 7, 8, 9, 10].map((n) => ({ label: `${n} unknowns`, act: () => openEq('lin', n) })) },
    { label: 'Polynomial', val: 'degree 2–6', sub: () => [2, 3, 4, 5, 6].map((n) => ({ label: `degree ${n}  ` + polyName(n), act: () => openEq('poly', n) })) },
    { label: 'Solver  f(x)=0 for any x', act: () => { openApp('calc'); flash('Type an equation with =, then EXE'); } },
  ];
}
function polyName(n) { return { 1: 'ax+b', 2: 'ax²+bx+c', 3: 'ax³+…+d', 4: 'ax⁴+…+e', 5: 'ax⁵+…+f', 6: 'ax⁶+…+g' }[n]; }
function unknownNames(n) { return n <= 4 ? ['x', 'y', 'z', 't'].slice(0, n) : [...Array(n).keys()].map((i) => 'x' + SUB(i + 1)); }
function polyHeaders(n) { return [...Array(n + 1).keys()].map((i) => { const p = n - i; return p === 0 ? '1' : p === 1 ? 'x' : 'x' + SUP(p); }); }

function openEq(kind, n) {
  const key = kind + n;
  const headers = kind === 'lin' ? [...unknownNames(n), '='] : polyHeaders(n);
  const rows = kind === 'lin' ? n : 1;
  const saved = S.eqs[key] || (kind === 'poly' ? [[1, ...Array(n).fill(0)]] : null);
  S.table = makeTable('eq', kind === 'lin' ? `${n} unknowns` : `degree ${n}  ${polyName(n)}`, headers, rows, headers.length, saved);
  S.table.eqKind = kind; S.table.n = n; S.table.key = key;
  S.table.back = () => { S.screen = 'blank'; openMenu('Equation', eqMenu()); };
  S.screen = 'table';
}

function solveEquation() {
  const t = S.table;
  const vals = t.cells.map((row) => row.map((c) => c.v));
  let r, items = [];
  if (t.eqKind === 'lin') {
    E.put(vals.flat());
    r = E.linear(t.n);
    if (r.ok && r.status) items = [[r.status, '']];
    else if (r.ok) items = r.x.map((v, i) => [unknownNames(t.n)[i], v]);
  } else {
    E.put(vals[0]);
    r = E.poly(t.n);
    if (r.ok) {
      items = r.roots.map((v, i) => [`x${SUB(i + 1)}`, v]);
      r.extrema.forEach((e) => {
        const word = e.kind === 'max' ? (t.n === 2 ? 'Maximum' : 'Local max') : (t.n === 2 ? 'Minimum' : 'Local min');
        items.push([`${word} x`, e.x], [`${word} y`, e.y]);
      });
      if (t.n === 3 && !r.extrema.length) items.push(['No local max/min', '']);
    }
  }
  if (!r.ok) { t.error = r.err; return; }
  S.list = { title: t.eqKind === 'lin' ? 'Solution' : 'Roots', items, sel: 0, back: 'table' };
  S.screen = 'list';
}

/* ---------------------------------------------------------------- Statistics */
const REGS = ['y=a+bx', 'y=a+bx+cx²', 'y=a+b·ln x', 'y=a·eᵇˣ', 'y=a·bˣ', 'y=a·xᵇ', 'y=a+b/x'];

function statMenu() {
  return [
    { label: '1-Variable', act: () => { Object.assign(S.stat, { two: 0, multi: 0, rows: [] }); openStatEditor(); } },
    { label: '2-Variable', sub: () => REGS.map((name, i) => ({ label: name, act: () => { Object.assign(S.stat, { two: 1, multi: 0, reg: i, rows: [] }); openStatEditor(); } })) },
    { label: 'Multi-Variable', val: '3–10', title: 'How many variables?', sub: () => [3, 4, 5, 6, 7, 8, 9, 10].map((k) => ({
      label: `${k} variables  ${multiNames(k).join(' ')}`,
      act: () => { Object.assign(S.stat, { two: 0, multi: k, freq: false, rows: [] }); openStatEditor(); },
    })) },
  ];
}

/* the last variable is y: the one the multiple regression predicts */
function multiNames(k) { return [...Array(k - 1).keys()].map((i) => 'x' + SUB(i + 1)).concat('y'); }

function openStatEditor() {
  const st = S.stat;
  const headers = st.multi ? multiNames(st.multi) : st.two ? ['x', 'y'] : ['x'];
  if (st.freq && !st.multi) headers.push('Freq');
  const rows = st.rows.length ? st.rows : [];
  const values = rows.map((r) => headers.map((hd, i) => (r[i] === undefined ? (hd === 'Freq' ? 1 : null) : r[i])));
  S.table = makeTable('stat', st.multi ? `${st.multi}-Variable` : st.two ? REGS[st.reg] : '1-Variable', headers, Math.max(values.length, 1), headers.length, values, { blank: true });
  ensureStatRow();
  S.table.c = 0;
  S.screen = 'table';
}

function statTools() {
  const st = S.stat;
  if (st.multi) {
    return [
      { label: 'Each variable  x̄ σ s min max', act: () => multiView('vars') },
      { label: 'Correlation matrix  r', act: () => multiView('corr') },
      { label: 'Regression  y = a + b₁x₁ + …', act: () => multiView('reg') },
      { label: 'Estimate ŷ', act: () => multiView('est') },
      { label: 'Delete this row', act: deleteListRow },
      { label: 'Clear all data', act: () => { st.rows = []; openStatEditor(); } },
    ];
  }
  const items = [
    { label: 'Results', act: statResults },
    { label: `Frequency column: ${st.freq ? 'on' : 'off'}`, act: () => { saveTable(); st.freq = !st.freq; st.rows = st.rows.map((r) => r.slice(0, st.two ? 2 : 1).concat(st.freq ? [1] : [])); openStatEditor(); } },
    { label: 'Delete this row', act: deleteListRow },
    { label: 'Clear all data', act: () => { st.rows = []; openStatEditor(); } },
  ];
  if (st.two) {
    items.splice(1, 0, { label: 'Regression type', val: REGS[st.reg], sub: () => REGS.map((n, i) => ({ label: n, tick: i === st.reg, act: () => { st.reg = i; S.table.title = n; } })) });
    items.splice(2, 0, { label: 'Estimate ŷ for an x', act: () => statEstimate(0) }, { label: 'Estimate x̂ for a y', act: () => statEstimate(1) });
  }
  return items;
}

function deleteListRow() {
  const t = S.table;
  t.cells.splice(t.r, 1);
  if (!t.cells.length) t.cells.push(t.headers.map(() => null));
  t.r = Math.min(t.r, t.cells.length - 1);
  ensureStatRow();
  saveTable();
}

function statData() {
  const st = S.stat, t = S.table;
  const fi = t.headers.indexOf('Freq');
  const rows = t.cells.filter((r) => r[0] && (!st.two || r[1]));
  return {
    n: rows.length,
    x: rows.map((r) => r[0].v),
    y: rows.map((r) => (st.two ? r[1].v : 0)),
    f: rows.map((r) => (fi >= 0 && r[fi] ? r[fi].v : 1)),
  };
}

/* ---- multi-variable results: every view works the numbers out again in C */
function multiCompute() {
  const t = S.table, k = S.stat.multi;
  const rows = t.cells.filter((r) => r.slice(0, k).every((c) => c));
  if (rows.length < 2) { t.error = 'Enter at least 2 full rows'; return null; }
  E.put(rows.flatMap((r) => r.slice(0, k).map((c) => c.v)));
  const r = E.multi(rows.length, k);
  if (!r.ok) { t.error = r.err; return null; }
  return r;
}

function multiView(which) {
  saveTable();
  const editor = S.table, r = multiCompute();
  if (!r) return;
  const names = multiNames(r.k);
  const back = () => { S.table = editor; S.screen = 'table'; };
  if (which === 'vars') {
    const heads = ['x̄', 'Σ', 'σ', 's', 'min', 'max'];
    S.table = makeTable('view', `${r.k} variables · n = ${r.n}`, heads, r.k, heads.length, null);
    S.table.cells = r.vars.map((v) => v.map((text) => ({ text })));
    S.table.rowLabels = names;
    S.table.lineName = (row, col) => `${heads[col]} of ${names[row]}`;
  } else if (which === 'corr') {
    S.table = makeTable('view', 'Correlation r', names, r.k, r.k, null);
    S.table.cells = r.corr.map((row) => row.map((text) => ({ text })));
    S.table.rowLabels = names;
    S.table.lineName = (row, col) => `r(${names[row]}, ${names[col]})`;
  } else if (which === 'reg') {
    if (!r.reg) { editor.error = 'No regression: need more rows than variables'; return; }
    const items = [['y = a + b₁x₁ + …', ''], ['a', r.reg.coef[0]],
      ...r.reg.coef.slice(1).map((c, i) => ['b' + SUB(i + 1), c]), ['R²', r.reg.r2]];
    S.list = { title: 'Multiple regression', items, sel: 1, back };
    S.screen = 'list';
    return;
  } else if (which === 'est') {
    if (!r.reg) { editor.error = 'No regression: need more rows than variables'; return; }
    const fields = names.slice(0, -1).map((nm, i) => ({ key: 'x' + i, label: nm, value: 0 }));
    S.table = makeForm('Estimate ŷ', fields, (v) => {
      E.put(fields.map((f) => v[f.key]));
      const e = E.multiPred();
      if (!e.ok) return e.err;
      S.list = { title: 'Estimate', items: [['ŷ', e.y]], sel: 0, back: () => { S.screen = 'table'; } };
      S.screen = 'list';
      return null;
    }, { okLabel: 'Estimate', back });
    S.screen = 'table';
    return;
  }
  S.table.back = back;
  S.screen = 'table';
}

function statResults() {
  if (S.stat.multi) { openMenu(`${S.stat.multi}-Variable results`, statTools().slice(0, 4)); return; }
  const d = statData();
  if (!d.n) { S.table.error = 'Enter some data first'; return; }
  E.put([...d.x, ...d.y, ...d.f]);
  const r = E.stats(d.n, S.stat.two, S.stat.reg);
  if (!r.ok) { S.table.error = r.err; return; }
  const items = r.items.slice();
  if (r.reg.length) items.push([REGS[S.stat.reg], ''], ...r.reg);
  S.list = { title: S.stat.two ? '2-Variable results' : '1-Variable results', items, sel: 0, back: 'table' };
  S.screen = 'list';
  S.stat.computed = true;
}

function statEstimate(which) {
  const d = statData();
  if (!d.n) { S.table.error = 'Enter some data first'; return; }
  E.put([...d.x, ...d.y, ...d.f]);
  const r = E.stats(d.n, 1, S.stat.reg);
  if (!r.ok) { S.table.error = r.err; return; }
  S.prompt = {
    title: which ? 'Estimate x̂' : 'Estimate ŷ', label: which ? 'y =' : 'x =', hint: REGS[S.stat.reg], ed: newEd(), back: 'table',
    done: (text) => {
      const v = E.quiet(text || '0');
      if (!v.ok) return v.err;
      const e = E.estimate(which, v.re);
      if (!e.ok) return e.err;
      const name = which ? 'x̂' : 'ŷ';
      S.list = { title: `${which ? 'y' : 'x'} = ${v.text}`, items: e.values.map((val, i) => [e.values.length > 1 ? name + '₁₂'[i] : name, val]), sel: 0, back: 'table' };
      S.screen = 'list';
      return null;
    },
  };
  S.screen = 'prompt';
}

/* ---------------------------------------------------------------- Matrix (up to 10 × 10) */
const SIZES = [1, 2, 3, 4, 5, 6, 7, 8, 9, 10];

function matrixMenuOpen() {
  closeMenus();
  S.screen = 'calc';
  const define = (id) => {
    const m = E.matGet(id);
    return {
      label: `Mat${'ABCD'[id]}`, val: m.rows ? `${m.rows}×${m.cols}  edit` : 'define',
      act: m.rows ? () => editMatrix(id, m.rows, m.cols) : null,
      sub: m.rows ? null : () => sizeMenu(id),
    };
  };
  const redefine = () => [0, 1, 2, 3].map((id) => ({ label: `Mat${'ABCD'[id]}`, title: `Mat${'ABCD'[id]}: rows?`, sub: () => sizeMenu(id) }));
  openMenu('Matrix', [
    { label: 'Matrix calculation', act: () => { S.screen = 'calc'; S.mode = 'edit'; } },
    define(0), define(1), define(2), define(3),
    { label: 'Define new size', sub: redefine },
  ]);
}

function sizeMenu(id) {
  return SIZES.map((r) => ({
    label: `${r} row${r > 1 ? 's' : ''}`, title: `Mat${'ABCD'[id]}: ${r} × ? columns`,
    sub: () => SIZES.map((c) => ({ label: `${r} × ${c}`, act: () => editMatrix(id, r, c) })),
  }));
}

function editMatrix(id, rows, cols) {
  const m = E.matGet(id);
  const vals = [];
  for (let r = 0; r < rows; r++) {
    vals.push([]);
    for (let c = 0; c < cols; c++) vals[r].push(m.rows > r && m.cols > c ? m.values[r * m.cols + c] : 0);
  }
  S.table = makeTable('mat', `Mat${'ABCD'[id]}  ${rows}×${cols}`, [...Array(cols).keys()].map((c) => String(c + 1)), rows, cols, vals);
  S.table.id = id;
  S.screen = 'table';
  saveTable();
}

/* ---------------------------------------------------------------- Vector (2 to 10 numbers) */
function vectorMenuOpen() {
  closeMenus();
  S.screen = 'calc';
  const define = (id) => {
    const v = E.vecGet(id);
    return {
      label: `Vct${'ABCD'[id]}`, val: v.size ? `${v.size} numbers  edit` : 'define',
      act: v.size ? () => editVector(id, v.size) : null,
      sub: v.size ? null : () => vecSizeMenu(id),
    };
  };
  openMenu('Vector', [
    { label: 'Vector calculation', act: () => { S.screen = 'calc'; S.mode = 'edit'; } },
    define(0), define(1), define(2), define(3),
    { label: 'Define new size', sub: () => [0, 1, 2, 3].map((id) => ({ label: `Vct${'ABCD'[id]}`, title: `Vct${'ABCD'[id]}: size?`, sub: () => vecSizeMenu(id) })) },
  ]);
}

function vecSizeMenu(id) {
  return SIZES.slice(1).map((n) => ({ label: `${n} numbers${n === 2 ? '  (2D)' : n === 3 ? '  (3D)' : ''}`, act: () => editVector(id, n) }));
}

function editVector(id, n) {
  const v = E.vecGet(id);
  const vals = [[...Array(n).keys()].map((i) => (i < v.size ? v.values[i] : 0))];
  S.table = makeTable('vec', `Vct${'ABCD'[id]}  ${n} numbers`, [...Array(n).keys()].map((c) => String(c + 1)), 1, n, vals);
  S.table.id = id;
  S.screen = 'table';
  saveTable();
}

function saveMemory() {
  const mats = [0, 1, 2, 3].map((id) => { const m = E.matGet(id); return [m.rows, m.cols, m.values]; });
  const vcts = [0, 1, 2, 3].map((id) => { const v = E.vecGet(id); return [v.size, v.values]; });
  save('mats', mats);
  save('vcts', vcts);
}

function loadMemory() {
  const mats = load('mats'), vcts = load('vcts');
  if (mats) mats.forEach(([r, c, vals], id) => { if (r) { E.put(vals); E.matSet(id, r, c); } });
  if (vcts) vcts.forEach(([n, vals], id) => { if (n) { E.put(vals); E.vecSet(id, n); } });
}

/* ---------------------------------------------------------------- Distribution */
const DISTS = [
  { name: 'Normal PD',      list: true,  fields: [['x', 'x', 0], ['s', 'σ', 1], ['m', 'µ', 0]] },
  { name: 'Normal CD',      list: false, fields: [['lo', 'Lower', -1], ['hi', 'Upper', 1], ['s', 'σ', 1], ['m', 'µ', 0]] },
  { name: 'Inverse Normal', list: false, fields: [['a', 'Area', 0.5], ['s', 'σ', 1], ['m', 'µ', 0]] },
  { name: 'Binomial PD',    list: true,  fields: [['x', 'x', 0], ['n', 'N', 10], ['p', 'p', 0.5]] },
  { name: 'Binomial CD',    list: true,  fields: [['x', 'x', 0], ['n', 'N', 10], ['p', 'p', 0.5]] },
  { name: 'Poisson PD',     list: true,  fields: [['x', 'x', 0], ['l', 'λ', 1]] },
  { name: 'Poisson CD',     list: true,  fields: [['x', 'x', 0], ['l', 'λ', 1]] },
];
const TAILS = ['Left  P(X≤x)', 'Right  P(X≥x)', 'Center  P(−x≤X≤x)'];

function distMenu() {
  return DISTS.map((d, i) => {
    if (i === 2) return { label: d.name, sub: () => TAILS.map((t, k) => ({ label: t, act: () => { S.dist.tail = k; openDist(i, false); } })) };
    if (!d.list) return { label: d.name, act: () => openDist(i, false) };
    return { label: d.name, sub: () => [
      { label: 'Variable  one x', act: () => openDist(i, false) },
      { label: 'List  up to 45 x values', act: () => openDist(i, true) }] };
  });
}

function openDist(type, list) {
  S.dist.type = type; S.dist.list = list;
  if (list) openDistList(); else distParams();
}

function openDistList() {
  const xs = S.dist.xs.map((v) => [v]);
  S.table = makeTable('dlist', `${DISTS[S.dist.type].name}: x list`, ['x'], Math.max(xs.length, 1), 1, xs, { blank: true });
  ensureStatRow();
  S.screen = 'table';
}

function distParams() {
  const d = DISTS[S.dist.type], dv = S.dist.vals;
  const fields = d.fields.filter(([k]) => !(S.dist.list && k === 'x'))
    .map(([key, label, def]) => ({ key, label, value: dv[key] !== undefined ? dv[key] : def }));
  const title = d.name + (S.dist.type === 2 ? ' · ' + TAILS[S.dist.tail || 0].split(' ')[0] : '');
  S.table = makeForm(title, fields, distCompute, { store: (o) => Object.assign(S.dist.vals, o) });
  if (S.dist.list) S.table.back = () => openDistList();
  S.screen = 'table';
}

function distCompute(v) {
  const type = S.dist.type, list = S.dist.list;
  let xs = list ? S.dist.xs.slice() : [type === 2 ? v.a : type === 1 ? v.lo : v.x];
  if (!xs.length) return 'Enter some x values first';
  let p1 = 0, p2 = 0, p3 = 0;
  if (type <= 2) { p1 = v.s; p2 = v.m; p3 = S.dist.tail || 0; }
  else if (type <= 4) { p1 = v.n; p2 = v.p; }
  else p1 = v.l;
  E.put(xs);
  if (type === 1) E.put([v.hi], 45);
  const r = E.dist(type, xs.length, p1, p2, p3);
  if (!r.ok) return r.err;
  const back = () => distParams();
  if (list) {
    S.table = makeTable('view', DISTS[type].name, ['x', 'P'], r.values.length, 2, null);
    S.table.cells = r.values.map((e) => [{ text: e.x }, { text: e.p }]);
    S.table.back = back;
    S.screen = 'table';
    return null;
  }
  const e = r.values[0];
  let items;
  if (type === 2) items = (S.dist.tail === 2) ? [['x₁', e.lo], ['x₂', e.p]] : [['x', e.p]];
  else items = [['P', e.p]];
  items.unshift([DISTS[type].name, '']);
  S.list = { title: 'Result', items, sel: 1, back };
  S.screen = 'list';
  E.setVar(6, r.values[0].re, 0);             // the answer also goes to x, like a stored result
  return null;
}

/* ---------------------------------------------------------------- Table (f(x), g(x), up to 200 rows) */
const TABLE_TYPES = ['f(x)', 'f(x) and g(x)', 'g(x)'];

function tableMenu() {
  const t = S.tbl;
  return [
    { label: 'Show the table', act: showNumTable },
    { label: 'f(x) =', val: t.f || 'not set', act: () => defineFn('f') },
    { label: 'g(x) =', val: t.g || 'not set', act: () => defineFn('g') },
    { label: 'Table range', val: `${t.start} … ${t.end}, step ${t.step}`, act: tableRange },
    { label: 'Table type', val: TABLE_TYPES[t.type], sub: () => TABLE_TYPES.map((n, i) => ({ label: n, tick: t.type === i, act: () => { t.type = i; reopenTableMenu(); } })) },
  ];
}
function reopenTableMenu() { S.screen = 'blank'; closeMenus(); openMenu('Table', tableMenu()); }

function defineFn(which) {
  S.prompt = {
    title: 'Table', label: `${which}(x) =`, hint: 'use x · EXE saves', ed: newEd(tokensFrom(S.tbl[which])), back: reopenTableMenu,
    done: (text) => {
      if (text.trim()) {
        const test = E.table(text, '', 0, 0, 1);
        if (!test.ok && test.err === 'Syntax ERROR') return test.err;
      }
      S.tbl[which] = text;
      S.prompt = null;
      reopenTableMenu();
      return null;
    },
  };
  S.screen = 'prompt';
}

function tableRange() {
  const t = S.tbl;
  S.table = makeForm('Table range', [
    { key: 'start', label: 'Start', value: t.start }, { key: 'end', label: 'End', value: t.end }, { key: 'step', label: 'Step', value: t.step },
  ], (v) => { Object.assign(t, v); reopenTableMenu(); return null; }, { store: (v) => Object.assign(t, v), okLabel: 'Save', back: reopenTableMenu });
  S.screen = 'table';
}

function showNumTable() {
  const t = S.tbl;
  const f = t.type === 2 ? '' : t.f, g = t.type === 0 ? '' : t.g;
  if (!f && !g) { flash('Define f(x) first'); reopenTableMenu(); return; }
  const r = E.table(f, g, t.start, t.end, t.step);
  if (!r.ok) {
    S.list = { title: 'Table', items: [[r.err, ''], [r.err === 'Range ERROR' ? 'At most 200 rows: change the range or step' : 'Check f(x) and g(x)', '']], sel: 0, back: reopenTableMenu };
    S.screen = 'list';
    return;
  }
  const headers = ['x'];
  if (f) headers.push('f(x)');
  if (g) headers.push('g(x)');
  S.table = makeTable('view', `${r.rows.length} rows`, headers, r.rows.length, headers.length, null);
  S.table.cells = r.rows.map((row) => [row[0], ...(f ? [row[1]] : []), ...(g ? [row[2]] : [])].map((text) => ({ text })));
  S.table.back = reopenTableMenu;
  S.screen = 'table';
}

/* ---------------------------------------------------------------- Inequality (degree 1 to 6) */
const INEQ_SIGNS = ['>', '<', '≥', '≤'];

function ineqMenu() {
  return [1, 2, 3, 4, 5, 6].map((n) => ({
    label: `degree ${n}  ${polyName(n)}`, title: `degree ${n}: which sign?`,
    sub: () => INEQ_SIGNS.map((s, i) => ({ label: `${polyName(n)} ${s} 0`, act: () => openIneq(n, i) })),
  }));
}

function openIneq(n, type) {
  S.ineq.n = n; S.ineq.type = type;
  const saved = S.ineq.coef[n] ? [S.ineq.coef[n]] : [[1, ...Array(n).fill(0)]];
  S.table = makeTable('ineq', `${polyName(n)} ${INEQ_SIGNS[type]} 0`, polyHeaders(n), 1, n + 1, saved);
  S.table.n = n;
  S.screen = 'table';
}

function solveInequality() {
  const t = S.table;
  E.put(t.cells[0].map((c) => c.v));
  const r = E.ineq(S.ineq.n, S.ineq.type);
  if (!r.ok) { t.error = r.err; return; }
  let lines;
  if (r.all) lines = ['All Real Numbers'];
  else if (!r.parts.length) lines = ['No Solution'];
  else {
    lines = r.parts.map((p) => {
      const lo = dispNum(p.lo), hi = dispNum(p.hi);
      if (!p.loInf && !p.hiInf && p.loNum === p.hiNum) return `x = ${lo}`;
      if (p.loInf) return `x ${p.hiClosed ? '≤' : '<'} ${hi}`;
      if (p.hiInf) return `${lo} ${p.loClosed ? '≤' : '<'} x`;
      return `${lo} ${p.loClosed ? '≤' : '<'} x ${p.hiClosed ? '≤' : '<'} ${hi}`;
    });
  }
  S.list = { title: `${polyName(S.ineq.n)} ${INEQ_SIGNS[S.ineq.type]} 0`, items: lines.map((l) => [l, null]), sel: 0, back: 'table' };
  S.screen = 'list';
}

/* ---------------------------------------------------------------- Ratio */
function ratioMenu() {
  return [
    { label: 'A : B = X : D', act: () => openRatio(0) },
    { label: 'A : B = C : X', act: () => openRatio(1) },
  ];
}

function openRatio(type) {
  const rv = S.ratio.vals;
  S.ratio.type = type;
  const third = type === 0 ? 'D' : 'C';
  S.table = makeForm(type === 0 ? 'A : B = X : D' : 'A : B = C : X', [
    { key: 'A', label: 'A', value: rv.A }, { key: 'B', label: 'B', value: rv.B }, { key: third, label: third, value: rv[third] },
  ], (v) => {
    const r = E.ratio(v.A, v.B, v[third], type);
    if (!r.ok) return r.err;
    S.list = { title: S.table.title, items: [['X', r.x], ['X is stored in x', '']], sel: 0, back: 'table' };
    S.screen = 'list';
    return null;
  }, { store: (v) => Object.assign(rv, v), okLabel: 'Solve' });
  S.screen = 'table';
}

/* ---------------------------------------------------------------- Math Box: dice and coins */
function mboxMenu() {
  return [
    { label: 'Dice roll', val: '1–6 dice', act: () => openMbox('dice') },
    { label: 'Coin toss', val: '1–6 coins', act: () => openMbox('coin') },
  ];
}

function openMbox(kind) {
  const mb = S.mbox;
  mb.kind = kind;
  S.table = makeForm(kind === 'dice' ? 'Dice roll' : 'Coin toss', [
    { key: 'count', label: kind === 'dice' ? 'Dice (1–6)' : 'Coins (1–6)', value: mb.count },
    { key: 'tries', label: 'Attempts (1–1000)', value: mb.tries },
  ], (v) => {
    if (v.count < 1 || v.count > 6 || v.count !== Math.floor(v.count)) return 'Dice / coins: 1 to 6';
    if (v.tries < 1 || v.tries > 1000 || v.tries !== Math.floor(v.tries)) return 'Attempts: 1 to 1000';
    mb.count = v.count; mb.tries = v.tries;
    mboxRun();
    return null;
  }, { store: (v) => Object.assign(mb, v), okLabel: 'Start' });
  S.screen = 'table';
}

function rnd(n) {
  const a = new Uint32Array(1);
  (window.crypto || window.msCrypto).getRandomValues(a);
  return a[0] % n;
}

function mboxRun() {
  const mb = S.mbox, dice = mb.kind === 'dice';
  const trials = [];
  for (let i = 0; i < mb.tries; i++) {
    const faces = [...Array(mb.count)].map(() => (dice ? rnd(6) + 1 : rnd(2)));
    trials.push(faces);
  }
  mb.last = trials;
  mb.view = 0;
  mboxShow();
}

function mboxShow() {
  const mb = S.mbox, dice = mb.kind === 'dice', trials = mb.last;
  const score = (f) => (dice ? f.reduce((a, b) => a + b, 0) : f.filter((x) => x === 1).length);
  const tools = () => [
    { label: 'List of attempts', tick: mb.view === 0, act: () => { mb.view = 0; mboxShow(); } },
    { label: 'Relative frequency', tick: mb.view === 1, act: () => { mb.view = 1; mboxShow(); } },
    { label: 'Again', act: mboxRun },
  ];
  let headers, cells;
  if (mb.view === 0) {
    headers = ['#', dice ? 'dice' : 'coins', dice ? 'sum' : 'heads'];
    cells = trials.map((f, i) => [String(i + 1), f.map((x) => (dice ? x : x ? 'H' : 'T')).join(' '), String(score(f))]);
  } else {
    const lo = dice ? mb.count : 0, hi = dice ? 6 * mb.count : mb.count;
    const counts = new Map();
    trials.forEach((f) => counts.set(score(f), (counts.get(score(f)) || 0) + 1));
    headers = [dice ? 'sum' : 'heads', 'count', 'rel. freq'];
    cells = [];
    for (let v = lo; v <= hi; v++) {
      const n = counts.get(v) || 0;
      cells.push([String(v), String(n), (n / trials.length).toFixed(4).replace(/0+$/, '').replace(/\.$/, '')]);
    }
  }
  S.table = makeTable('view', `${dice ? 'Dice' : 'Coins'} × ${mb.count} · ${trials.length} attempts`, headers, cells.length, headers.length, null);
  S.table.cells = cells.map((row) => row.map((text) => ({ text })));
  S.table.tools = tools;
  S.table.onOk = () => { mb.view = 1 - mb.view; mboxShow(); };
  S.table.back = () => openMbox(mb.kind);
  S.table.hint = 'OK switches list / frequency · TOOLS again';
  S.screen = 'table';
}

/* ---------------------------------------------------------------- Spreadsheet (A–J, 100 rows) */
const SS_ROWS = 100, SS_COLS = 10;
const cellName = (r, c) => 'ABCDEFGHIJ'[c] + (r + 1);

function openSheet() {
  S.screen = 'table';
  S.table = { kind: 'sheet', editing: false, ed: newEd(), error: null };
  refreshSheet(false);
}

function refreshSheet(recalc = true) {
  if (recalc && S.sheet.auto) E.ssRecalc();
  S.sheet.cells = new Map(E.ssGet().map((x) => [x[0] * SS_COLS + x[1], x]));
}

function saveSheet() {
  save('sheet', E.ssGet().map((x) => [x[0], x[1], x[2]]));
  refreshSheet();
}

function loadSheet() {
  const cells = load('sheet');
  if (!cells) return;
  /* numbers first, then formulas, so nothing is worked out twice */
  cells.filter((x) => x[2][0] !== '=').concat(cells.filter((x) => x[2][0] === '=')).forEach(([r, c, text]) => E.ssSet(r, c, text));
  E.ssRecalc();
}

function sheetCell(r, c) { return S.sheet.cells.get(r * SS_COLS + c); }

function sheetKey(k) {
  const t = S.table, sh = S.sheet;
  if (t.editing) {
    if (k === 'exe' || k === 'ok') {
      const r = E.ssSet(sh.r, sh.c, edStr(t.ed));
      if (!r.ok) { t.error = r.err; return true; }
      t.editing = false; t.error = null;
      saveSheet();
      sh.r = Math.min(SS_ROWS - 1, sh.r + 1);
      return true;
    }
    if (k === 'ac' || k === 'back') { t.editing = false; t.error = null; return true; }
    if (k === 'del') { edDel(t.ed); return true; }
    if (k === 'left') { t.ed.c = Math.max(0, t.ed.c - 1); return true; }
    if (k === 'right') { t.ed.c = Math.min(t.ed.t.length, t.ed.c + 1); return true; }
    if (k === 'up' || k === 'down') return true;
    return false;
  }
  t.error = null;
  switch (k) {
    case 'up': sh.r = Math.max(0, sh.r - 1); break;
    case 'down': case 'exe': sh.r = Math.min(SS_ROWS - 1, sh.r + 1); break;
    case 'left': sh.c = Math.max(0, sh.c - 1); break;
    case 'right': sh.c = Math.min(SS_COLS - 1, sh.c + 1); break;
    case 'ok': {
      const cell = sheetCell(sh.r, sh.c);
      t.editing = true;
      t.ed = newEd(cell ? tokensFrom(cell[2]) : []);
      break;
    }
    case 'del': E.ssSet(sh.r, sh.c, ''); saveSheet(); break;
    case 'back': goHome(); break;
    case 'ac': break;
    default: return false;
  }
  return true;
}

function parseRange(text) {
  const m = /^\$?([A-J])\$?(\d{1,3})(?::\$?([A-J])\$?(\d{1,3}))?$/.exec(text.replace(/\s/g, ''));
  if (!m) return null;
  const c0 = m[1].charCodeAt(0) - 65, r0 = +m[2] - 1;
  const c1 = m[3] ? m[3].charCodeAt(0) - 65 : c0, r1 = m[4] ? +m[4] - 1 : r0;
  if (r0 < 0 || r1 < 0 || r0 >= SS_ROWS || r1 >= SS_ROWS) return null;
  return [r0, c0, r1, c1];
}

function sheetFill(formula) {
  const sh = S.sheet;
  const back = () => { S.screen = 'table'; };
  S.prompt = {
    title: formula ? 'Fill Formula' : 'Fill Value', label: formula ? 'Form' : 'Value',
    hint: formula ? 'written for the first cell, e.g. =A1×2' : 'a number or calculation', back,
    ed: newEd(formula ? [INS.eq] : []),
    done: (text) => {
      if (!text.trim()) return 'Type something first';
      if (formula && text[0] !== '=') text = '=' + text;
      const first = cellName(sh.r, sh.c);
      S.prompt = {
        title: formula ? 'Fill Formula' : 'Fill Value', label: 'Range', hint: 'e.g. A1:A10 · EXE fills', back,
        ed: newEd(tokensFrom(`${first}:${cellName(Math.min(SS_ROWS - 1, sh.r + 4), sh.c)}`)),
        done: (rangeText) => {
          const rg = parseRange(rangeText);
          if (!rg) return 'Range ERROR: use A1:J100';
          const r = E.ssFill(text, rg[0], rg[1], rg[2], rg[3]);
          saveSheet();
          S.prompt = null; S.screen = 'table';
          if (!r.ok) S.table.error = r.err;
          return null;
        },
      };
      return null;
    },
  };
  S.screen = 'prompt';
}

function sheetTools() {
  const sh = S.sheet;
  const items = [
    { label: 'Fill Formula', act: () => sheetFill(true) },
    { label: 'Fill Value', act: () => sheetFill(false) },
    { label: 'Copy & Paste', act: () => { sh.clip = { r: sh.r, c: sh.c, cut: 0 }; flash(`${cellName(sh.r, sh.c)} copied · move, then TOOLS › Paste`); } },
    { label: 'Cut & Paste', act: () => { sh.clip = { r: sh.r, c: sh.c, cut: 1 }; flash(`${cellName(sh.r, sh.c)} cut · move, then TOOLS › Paste`); } },
    { label: 'Delete this cell', act: () => { E.ssSet(sh.r, sh.c, ''); saveSheet(); } },
    { label: 'Delete all', act: () => { E.ssClear(); saveSheet(); } },
    { label: 'Auto Calc', val: sh.auto ? 'on' : 'off', sub: () => [
      { label: 'On', tick: sh.auto, act: () => { sh.auto = true; save('sheetopts', { auto: true, f: sh.showFormula }); refreshSheet(); } },
      { label: 'Off  (TOOLS › Recalculate)', tick: !sh.auto, act: () => { sh.auto = false; save('sheetopts', { auto: false, f: sh.showFormula }); } }] },
    { label: 'Show cell', val: sh.showFormula ? 'formula' : 'value', sub: () => [
      { label: 'Value', tick: !sh.showFormula, act: () => { sh.showFormula = false; } },
      { label: 'Formula', tick: sh.showFormula, act: () => { sh.showFormula = true; } }] },
    { label: 'Recalculate', act: () => { E.ssRecalc(); refreshSheet(false); } },
    { label: 'Go to cell', act: () => {
      S.prompt = { title: 'Go to', label: 'Cell', hint: 'e.g. J100', ed: newEd(), back: () => { S.screen = 'table'; },
        done: (text) => { const rg = parseRange(text); if (!rg) return 'Use A1 to J100'; sh.r = rg[0]; sh.c = rg[1]; S.prompt = null; S.screen = 'table'; return null; } };
      S.screen = 'prompt';
    } },
  ];
  if (sh.clip) {
    items.unshift({ label: `Paste ${cellName(sh.clip.r, sh.clip.c)} here`, act: () => {
      const r = E.ssCopy(sh.clip.r, sh.clip.c, sh.r, sh.c, sh.clip.cut);
      if (!r.ok) S.table.error = r.err;
      if (sh.clip.cut) sh.clip = null;
      saveSheet();
    } });
  }
  return items;
}

function sheetHTML() {
  const t = S.table, sh = S.sheet;
  const rowsVis = lcdRows(22, 70), colsVis = Math.min(SS_COLS, lcdCols(66, 26));
  if (sh.r < sh.top) sh.top = sh.r;
  if (sh.r >= sh.top + rowsVis) sh.top = sh.r - rowsVis + 1;
  if (sh.c < sh.left) sh.left = sh.c;
  if (sh.c >= sh.left + colsVis) sh.left = sh.c - colsVis + 1;
  const cols = [...Array(colsVis).keys()].map((j) => sh.left + j).filter((c) => c < SS_COLS);
  const head = `<tr><th class="corner"></th>${cols.map((c) => `<th class="${c === sh.c ? 'on' : ''}">${'ABCDEFGHIJ'[c]}</th>`).join('')}</tr>`;
  let body = '';
  for (let r = sh.top; r < Math.min(SS_ROWS, sh.top + rowsVis); r++) {
    body += `<tr><td class="rowhead ${r === sh.r ? 'on' : ''}">${r + 1}</td>`;
    for (const c of cols) {
      const cell = sheetCell(r, c);
      const sel = r === sh.r && c === sh.c;
      let content = '';
      if (sel && t.editing) content = edHTML(t.ed, true);
      else if (cell) content = h(sh.showFormula ? cell[2] : (/ERROR/.test(cell[3]) ? 'ERROR' : dispNum(cell[3])));
      const cls = [sel ? (t.editing ? 'edit' : 'sel') : '', cell && cell[2][0] === '=' ? 'formula' : ''].join(' ');
      body += `<td class="${cls}" data-cell="${r},${c}">${content}</td>`;
    }
    body += '</tr>';
  }
  const cur = sheetCell(sh.r, sh.c);
  let line = `<b>${cellName(sh.r, sh.c)}</b> `;
  if (t.error) line += `<b>${h(t.error)}</b>`;
  else if (t.editing) line += 'editing · EXE saves · tap a cell to add its name';
  else if (cur) line += cur[2][0] === '=' ? `${h(cur[2])} → ${h(dispNum(cur[3]))}` : h(cur[2]);
  const hint = sh.auto ? 'type to enter · OK edit · TOOLS fill, copy…' : 'Auto Calc off · TOOLS › Recalculate';
  return `<div class="grid-wrap"><table class="cells sheet">${head}${body}</table></div>
    <div class="cell-line">${line}</div><div class="hint">${hint}</div>`;
}

/* ---------------------------------------------------------------- result lists */
function listKey(k) {
  const L = S.list;
  if (k === 'up') L.sel = Math.max(0, L.sel - 1);
  else if (k === 'down') L.sel = Math.min(L.items.length - 1, L.sel + 1);
  else if (k === 'back' || k === 'ac' || k === 'exe' || k === 'ok') {
    const back = L.back;
    S.list = null;
    if (typeof back === 'function') back(); else S.screen = back;
  } else return false;
  return true;
}

/* ================================================================ key handling */
let flashMsg = null, flashTimer = null;
function flash(msg) {
  flashMsg = msg;
  clearTimeout(flashTimer);
  flashTimer = setTimeout(() => { flashMsg = null; render(); }, 2200);
}

function press(k) {
  if (!S.ready) return;
  const shifted = S.shift;
  if (k === 'shift') { S.shift = !S.shift; render(); return; }
  S.shift = false;

  /* the key's action, after SHIFT and Base-N substitutions */
  let act = k;
  const def = [...FN_KEYS, ...NUM_KEYS].find((d) => d[0] === k);
  if (shifted && def && def[2]) act = def[2];
  if (S.app === 'basen' && S.screen === 'calc') {
    if (BASEN_KEYS[k] && !shifted) act = BASEN_KEYS[k][0];
    if (k === 'inv' && shifted) act = 'neg';
    if (BASEN_OFF.has(act)) { render(); return; }
  }
  if (S.app !== 'cplx' && (act === 'i' || act === 'angle')) { flash('i and ∠ work in the Complex app'); render(); return; }

  if (act === 'home') { goHome(); render(); return; }
  if (act === 'settings') { closeMenus(); openMenu('Settings', settingsMenu()); render(); return; }

  if (S.menus.length) { menuKey(act); render(); return; }

  if (S.screen === 'home') { homeKey(act); render(); return; }
  if (act === 'tools') { const items = toolsMenu(); if (items.length) openMenu('Tools', items); render(); return; }
  if (act === 'func' && activeEditor()) { openMenu('Function', functionMenu()); render(); return; }
  if (act === 'cat' && activeEditor()) { openMenu('Catalog', catalogMenu()); render(); return; }
  if ((act === 'var' || act === 'sto') && S.table && S.table.kind === 'sheet' && S.screen === 'table') {
    openMenu('Cell names', [...'ABCDEFGHIJ'].map((l) => ins(l, INS['v' + l])).concat([ins(':', INS.colon), ins('$', INS.dollar)]));
    render(); return;
  }
  if ((act === 'var' || act === 'sto') && (S.screen === 'calc' || activeEditor())) {
    if (act === 'sto' && (S.app === 'matrix' || S.app === 'vector')) { render(); return; }
    openMenu(act === 'sto' ? 'Store Ans in' : 'Variables', variableMenu(act === 'sto'));
    render(); return;
  }

  let handled = false;
  if (S.screen === 'calc') handled = calcKey(act);
  else if (S.screen === 'prompt') handled = promptKey(act);
  else if (S.screen === 'table') handled = tableKey(act);
  else if (S.screen === 'list') handled = listKey(act);
  else if (S.screen === 'blank' && act === 'back') { goHome(); handled = true; }

  if (!handled && INS[act] && activeEditor()) insertTokens(INS[act]);
  render();
}

function homeKey(k) {
  const n = APPS.length;
  if (k === 'left') S.homeSel = (S.homeSel + n - 1) % n;
  else if (k === 'right') S.homeSel = (S.homeSel + 1) % n;
  else if (k === 'up') S.homeSel = S.homeSel - HOME_COLS >= 0 ? S.homeSel - HOME_COLS : S.homeSel;
  else if (k === 'down') S.homeSel = Math.min(n - 1, S.homeSel + HOME_COLS);
  else if (k === 'ok' || k === 'exe') openApp(APPS[S.homeSel].id);
  else if (/^[1-9]$/.test(k)) openApp(APPS[+k - 1].id);
  else if (k === 'back' && S.app) openApp(S.app);
}

/* ================================================================ rendering */
function renderStatus() {
  const s = S.settings;
  const parts = [];
  parts.push(`<span class="flag ${S.shift ? 'on' : ''}">S</span>`);
  if (S.app === 'basen') parts.push(`<span class="flag on">${{ 2: 'Bin', 8: 'Oct', 10: 'Dec', 16: 'Hex' }[s.base]}</span>`);
  else parts.push(`<span class="flag">${['D', 'R', 'G'][s.angle]}</span>`);
  if (s.numfmt === 1 || s.numfmt === 2) parts.push(`<span class="flag">${s.numfmt === 1 ? 'FIX' : 'SCI'}</span>`);
  if (s.eng) parts.push('<span class="flag">ENG</span>');
  if (S.app === 'sheet' && !S.sheet.auto) parts.push('<span class="flag">MANUAL</span>');
  parts.push('<span class="grow"></span>');
  parts.push(`<span class="app">${S.screen === 'home' ? 'HOME' : h(appInfo().name)}</span>`);
  $('status').innerHTML = parts.join('');
}

function menuHTML(m) {
  const VISIBLE = lcdRows(21, 30);
  if (m.sel < m.top) m.top = m.sel;
  if (m.sel >= m.top + VISIBLE) m.top = m.sel - VISIBLE + 1;
  const rows = m.items.slice(m.top, m.top + VISIBLE).map((it, j) => {
    const i = m.top + j;
    const val = it.tick ? '<span class="tick">●</span>' : it.val !== undefined ? `<span class="val">${h(it.val)}</span>` : (it.sub ? '<span class="val">▸</span>' : '');
    return `<li class="${i === m.sel ? 'sel' : ''}" data-menu="${i}"><span class="lab"><span class="num">${i < 9 ? i + 1 : ''}</span>${h(it.label)}</span>${val}</li>`;
  }).join('');
  const more = m.top + VISIBLE < m.items.length ? '▼' : '';
  return `<p class="menu-title">${h(m.title)}</p><ul class="menu">${rows}</ul><div class="more">${more}</div>`;
}

function calcHTML() {
  if (S.mode === 'hist') {
    const past = pastList();
    const start = Math.max(0, S.histSel - 4);
    const rows = past.slice(start, start + 6).reverse().map((p, j) => {
      const i = start + (Math.min(6, past.length - start) - 1 - j);
      return `<div class="past-row ${i === S.histSel ? 'sel' : ''}" data-hist="${i}"><span>${h(p.expr)}</span><span>${h(dispNum(p.result))}</span></div>`;
    }).join('');
    return `<div class="past">${rows}</div><div class="hint">▲▼ choose · EXE use it again · BACK return</div>`;
  }
  if (S.mode === 'error') {
    const at = tokenAt(S.ed, S.err.pos < 0 ? 1e9 : S.err.pos);
    return `<div class="input">${edHTML(S.ed, false, at)}</div>
      <div class="error"><strong>${h(S.err.err)}</strong><p>${errorHelp(S.err.err)}</p><p>◀ ▶ or BACK to fix it</p></div>`;
  }
  const past = S.mode === 'edit' ? pastList().slice(0, lcdRows(18, 110)).reverse() : [];
  const pastRows = past.map((p) => `<div class="past-row"><span>${h(p.expr)}</span><span>${h(dispNum(p.result))}</span></div>`).join('');
  const res = S.mode === 'result' ? resultHTML(S.result) : '';
  const long = S.result && S.result.text && S.result.text.length > 13 ? ' long' : '';
  let bases = '';
  if (S.app === 'basen' && S.mode === 'result' && S.result && S.result.hex !== undefined) {
    const b = S.settings.base;
    const row = (name, v, base) => `<span class="${b === base ? 'cur' : ''}"><b>${name}</b></span><span class="${b === base ? 'cur' : ''}">${h(v)}</span>`;
    bases = `<div class="bases">${row('DEC', S.result.decN, 10)}${row('HEX', S.result.hex, 16)}${row('BIN', S.result.bin, 2)}${row('OCT', S.result.oct, 8)}</div>`;
  }
  const shown = S.app === 'basen' && S.mode === 'result' && S.result
    ? h({ 2: S.result.bin, 8: S.result.oct, 10: S.result.decN, 16: S.result.hex }[S.settings.base]) : res;
  const hint = !S.ed.t.length && S.mode === 'edit' && !past.length ? `<div class="hint">${h(emptyHint())}</div>` : '';
  return `<div class="past">${pastRows}${hint}</div>
    <div class="input">${edHTML(S.ed, S.mode === 'edit')}</div>
    <div class="result${long}">${shown}</div>${bases}`;
}

function emptyHint() {
  return {
    calc: 'Type a calculation and press EXE · CATALOG: constants, units',
    cplx: 'SHIFT 9 types i · SHIFT 2 types ∠',
    basen: 'FUNCTION switches base · keys x…log type A–F',
    matrix: 'VARIABLE inserts MatA… · BACK defines matrices',
    vector: 'VARIABLE inserts VctA… · FUNCTION: • Angle UnitV',
  }[S.app] || '';
}

function errorHelp(err) {
  return {
    'Syntax ERROR': 'Something is missing or in the wrong place.',
    'Math ERROR': 'The answer is out of range, or not defined (like ÷0).',
    'Stack ERROR': 'The calculation is too long or nested too deeply.',
    'Dimension ERROR': 'The sizes do not fit this operation.',
    'Argument ERROR': 'This function needs a different number of values.',
    "Can't Solve": 'No answer found. Try another start value.',
    'Time Out': 'The calculation took too many steps.',
    'Variable ERROR': 'SOLVE needs a variable, like x.',
    'Range ERROR': 'Too many rows, or outside A1:J100.',
    'Circular ERROR': 'A cell refers back to itself.',
  }[err] || '';
}

function tableHTML() {
  const t = S.table;
  if (t.kind === 'sheet') return sheetHTML();
  const isForm = t.kind === 'form';
  const rowsVis = lcdRows(23, isForm ? 64 : 84);
  const labelW = isForm ? 0 : 22;
  const colsVis = isForm ? 1 : Math.min(t.headers.length, lcdCols(62, labelW + 4));
  if (t.r < t.top) t.top = t.r;
  if (t.r >= t.top + rowsVis) t.top = t.r - rowsVis + 1;
  if (t.c < t.left) t.left = t.c;
  if (t.c >= t.left + colsVis) t.left = t.c - colsVis + 1;
  const cols = [...Array(colsVis).keys()].map((j) => t.left + j).filter((c) => c < t.headers.length);
  const moreL = t.left > 0 ? '◀' : '', moreR = t.left + colsVis < t.headers.length ? '▶' : '';
  const head = isForm ? '' : `<tr><th class="corner ${t.rowLabels ? 'wide' : ''}">${moreL}</th>${cols.map((c) => `<th>${h(t.headers[c])}</th>`).join('')}${moreR ? `<th class="more-col">${moreR}</th>` : ''}</tr>`;
  const body = t.cells.slice(t.top, t.top + rowsVis).map((row, j) => {
    const r = t.top + j;
    const cells = cols.map((c) => {
      const cell = row[c];
      const sel = r === t.r && c === t.c;
      const cls = sel ? (t.editing ? 'edit' : 'sel') : '';
      const content = sel && t.editing ? edHTML(t.ed, true) : cell ? valueHTML(cell.text) : '';
      return `<td class="${cls}" data-cell="${r},${c}">${content}</td>`;
    }).join('');
    const label = t.rowLabels ? t.rowLabels[r] : (t.kind === 'eq' && t.eqKind === 'poly') || t.kind === 'ineq' || t.kind === 'vec' ? '' : r + 1;
    return `<tr><td class="rowhead ${isForm ? 'label' : t.rowLabels ? 'wide' : ''}">${h(label)}</td>${cells}${moreR ? '<td class="more-col"></td>' : ''}</tr>`;
  }).join('');
  const cur = t.cells[t.r] && t.cells[t.r][t.c];
  const name = t.lineName ? t.lineName(t.r, t.c)
    : t.rowLabels && t.kind === 'view' ? `${t.headers[t.c]} (${t.rowLabels[t.r]})`
    : t.rowLabels ? t.rowLabels[t.r]
    : t.kind === 'mat' ? `[${t.r + 1},${t.c + 1}]`
    : t.kind === 'vec' ? `[${t.c + 1}]`
    : t.kind === 'view' ? `${t.headers[t.c]} (row ${t.r + 1})`
    : `${t.headers[t.c]}${t.kind === 'stat' || t.kind === 'dlist' ? t.r + 1 : ''}`;
  const line = t.error ? `<b>${h(t.error)}</b>` : cur ? `${h(name)} = ${valueHTML(cur.text)}` : '';
  const hint = t.hint || {
    eq: 'type a number, EXE enters · OK solves',
    ineq: 'type a number, EXE enters · OK solves',
    stat: 'EXE enters · OK results · TOOLS more',
    dlist: 'EXE enters · OK next · up to 45 values',
    mat: 'type a number, EXE enters · OK use it',
    vec: 'type a number, EXE enters · OK use it',
    form: `EXE next · OK ${(t.okLabel || 'calculate').toLowerCase()}`,
    view: `▲▼◀▶ scroll · ${t.rows || t.cells.length} rows · BACK`,
  }[t.kind];
  const more = t.top + rowsVis < t.cells.length ? '▼' : '';
  return `<p class="menu-title">${h(t.title)}</p><div class="grid-wrap"><table class="cells ${isForm ? 'form' : ''}">${head}${body}</table></div>
    <div class="cell-line">${line}<span class="more-row">${more}</span></div><div class="hint">${hint}</div>`;
}

function listHTML() {
  const L = S.list;
  const VISIBLE = lcdRows(23, 36);
  const top = Math.max(0, Math.min(L.sel - 2, L.items.length - VISIBLE));
  const rows = L.items.slice(top, top + VISIBLE).map(([name, v], j) => {
    const i = top + j;
    if (v === null) return `<li class="line ${i === L.sel ? 'sel' : ''}">${h(name)}</li>`;
    if (v === '') return `<li class="note">${h(name)}</li>`;
    return `<li class="${i === L.sel ? 'sel' : ''}"><span>${h(name)}</span><span class="v">${valueHTML(v)}</span></li>`;
  }).join('');
  return `<p class="menu-title">${h(L.title)}</p><ul class="res">${rows}</ul><div class="more">${top + VISIBLE < L.items.length ? '▼' : ''}</div>`;
}

function promptHTML() {
  const p = S.prompt;
  return `<p class="menu-title">${h(p.title)}</p>
    <div class="prompt">${h(p.label)} <small>${h(p.error || p.hint)}</small></div>
    <div class="input">${edHTML(p.ed, true)}</div>`;
}

function homeHTML() {
  const rowsVis = Math.max(2, lcdRows(64, 4));
  const row = Math.floor(S.homeSel / HOME_COLS);
  if (row < S.homeTop) S.homeTop = row;
  if (row >= S.homeTop + rowsVis) S.homeTop = row - rowsVis + 1;
  const first = S.homeTop * HOME_COLS;
  const tiles = APPS.slice(first, first + rowsVis * HOME_COLS).map((a, j) => {
    const i = first + j;
    return `<div class="app-tile ${i === S.homeSel ? 'sel' : ''}" data-app="${i}"><span class="ico">${h(a.ico)}</span><span class="nm">${h(a.name)}</span></div>`;
  }).join('');
  const more = first + rowsVis * HOME_COLS < APPS.length ? '▼' : '';
  return `<div class="apps" style="grid-template-rows:repeat(${rowsVis},1fr)">${tiles}</div><div class="more">${more}</div>`;
}

function render() {
  if (!S.ready) return;
  if (S.screen === 'blank' && !S.menus.length) openMenu(appInfo().name, APP_MENUS[S.app] ? APP_MENUS[S.app]() : []);
  renderStatus();
  let html;
  if (S.menus.length) html = menuHTML(S.menus[S.menus.length - 1]);
  else if (S.screen === 'home') html = homeHTML();
  else if (S.screen === 'calc') html = calcHTML();
  else if (S.screen === 'table') html = tableHTML();
  else if (S.screen === 'list') html = listHTML();
  else if (S.screen === 'prompt') html = promptHTML();
  else html = '';
  if (flashMsg) html += `<div class="toast" role="status">${h(flashMsg)}</div>`;
  $('screen').innerHTML = html;
  document.querySelector('[data-k="shift"]').classList.toggle('on', S.shift);
}

/* the keypad, drawn from the tables above (labels change in Base-N) */
function renderKeys() {
  const basen = S.app === 'basen' && S.screen !== 'home';
  const keyHTML = ([k, label, alt, altLabel, cls]) => {
    let lab = label, altL = altLabel, off = false;
    if (basen) {
      if (BASEN_KEYS[k]) { lab = BASEN_KEYS[k][1]; altL = k === 'inv' ? 'Neg' : ''; }
      if (alt && BASEN_OFF.has(alt)) altL = '';
      if (BASEN_OFF.has(k)) off = true;
    }
    const dim = S.app !== 'cplx' && (alt === 'i' || alt === 'angle');
    return `<div class="kw"><span class="alt ${dim ? 'dim' : ''}">${altL || ''}</span>
      <button class="key ${cls} ${off ? 'k-off' : ''}" data-k="${k}" aria-label="${h(lab)}">${lab}</button></div>`;
  };
  $('fnKeys').innerHTML = FN_KEYS.map(keyHTML).join('');
  $('numKeys').innerHTML = NUM_KEYS.map(keyHTML).join('');
}

/* ================================================================ history tape */
function refreshTape() {
  const list = E.history();
  const el = $('tape');
  if (!el) return;
  if (!list.length) { el.innerHTML = '<li class="tape-empty">Your calculations will appear here. Click one to use it again.</li>'; return; }
  el.innerHTML = list.map((p, i) => `<li data-tape="${i}"><span class="te">${h(p.expr)}</span><span class="tr">${h(dispNum(p.result))}</span></li>`).join('');
}

/* ================================================================ events */
function buzz() {
  if (S.settings.buzz && navigator.vibrate) { try { navigator.vibrate(8); } catch (e) { /* not allowed */ } }
}

function bindEvents() {
  document.querySelector('.device').addEventListener('pointerdown', (ev) => {
    const btn = ev.target.closest('[data-k]');
    if (!btn) return;
    ev.preventDefault();
    btn.classList.add('pressed');
    setTimeout(() => btn.classList.remove('pressed'), 90);
    buzz();
    press(btn.dataset.k);
  });
  /* keyboard activation of the on-screen keys (Enter / Space on a focused key) */
  document.querySelector('.device').addEventListener('click', (ev) => {
    const btn = ev.target.closest('[data-k]');
    if (btn && ev.detail === 0) press(btn.dataset.k);
  });

  /* tapping the LCD: menus, app tiles, table cells */
  $('screen').addEventListener('click', (ev) => {
    if (!S.ready) return;
    const menu = ev.target.closest('[data-menu]');
    if (menu) { const m = S.menus[S.menus.length - 1]; m.sel = +menu.dataset.menu; menuKey('ok'); render(); return; }
    const app = ev.target.closest('[data-app]');
    if (app) { openApp(APPS[+app.dataset.app].id); render(); return; }
    const cell = ev.target.closest('[data-cell]');
    if (cell && S.table) {
      const [r, c] = cell.dataset.cell.split(',').map(Number);
      if (S.table.kind === 'sheet') {
        if (S.table.editing) {
          if (r !== S.sheet.r || c !== S.sheet.c) { tokensFrom(cellName(r, c)).forEach((tk) => edInsert(S.table.ed, tk)); }
        } else if (r === S.sheet.r && c === S.sheet.c) sheetKey('ok');
        else { S.sheet.r = r; S.sheet.c = c; }
        render(); return;
      }
      if (!S.table.editing) { S.table.r = r; S.table.c = c; render(); return; }
    }
    const hist = ev.target.closest('[data-hist]');
    if (hist) { useExpression(pastList()[+hist.dataset.hist].expr); render(); }
  });

  /* swipe on the LCD scrolls big grids and menus on a phone */
  let touch = null;
  $('screen').addEventListener('touchstart', (ev) => { const p = ev.touches[0]; touch = { x: p.clientX, y: p.clientY }; }, { passive: true });
  $('screen').addEventListener('touchend', (ev) => {
    if (!touch || !S.ready) return;
    const p = ev.changedTouches[0], dx = p.clientX - touch.x, dy = p.clientY - touch.y;
    touch = null;
    if (Math.max(Math.abs(dx), Math.abs(dy)) < 40) return;
    const steps = Math.min(6, Math.round(Math.max(Math.abs(dx), Math.abs(dy)) / 40));
    const key = Math.abs(dx) > Math.abs(dy) ? (dx < 0 ? 'right' : 'left') : (dy < 0 ? 'down' : 'up');
    const canScroll = S.menus.length || S.screen === 'table' || S.screen === 'list' || S.screen === 'home';
    if (!canScroll || (S.table && S.table.editing && S.screen === 'table')) return;
    if (S.menus.length && (key === 'left' || key === 'right')) return;
    for (let i = 0; i < steps; i++) press(key);
  });

  const tape = $('tape');
  if (tape) {
    tape.addEventListener('click', (ev) => {
      const li = ev.target.closest('[data-tape]');
      if (!li || !S.ready) return;
      const p = E.history()[+li.dataset.tape];
      if (!p || p.expr.startsWith('SOLVE ')) return;
      if (!['calc', 'cplx', 'basen', 'matrix', 'vector'].includes(S.app) || S.screen !== 'calc') openApp('calc');
      closeMenus();
      useExpression(p.expr);
      render();
    });
    $('clearHist').addEventListener('click', () => { if (S.ready) { E.histClear(); refreshTape(); render(); } });
  }

  const KEYMAP = {
    Enter: 'exe', '=': 'eq', Backspace: 'del', Delete: 'ac', Escape: 'ac',
    ArrowUp: 'up', ArrowDown: 'down', ArrowLeft: 'left', ArrowRight: 'right',
    '+': 'add', '-': 'sub', '*': 'mul', '/': 'div', '^': 'pow', '(': 'lp', ')': 'rp', ',': 'comma',
    '!': 'fact', '%': 'pct', '.': '.', s: 'sin', c: 'cos', t: 'tan', l: 'log', n: 'ln', r: 'sqrt',
    p: 'pi', x: 'x', y: 'y', z: 'z', e: 'e', i: 'i', Home: 'home', ':': 'colon', $: 'dollar', Tab: null,
  };
  document.addEventListener('keydown', (ev) => {
    if (ev.ctrlKey || ev.metaKey || ev.altKey) return;
    if (ev.target.closest && ev.target.closest('summary, a, .link, button.install')) return;
    let k = KEYMAP[ev.key];
    if (/^[0-9]$/.test(ev.key)) k = ev.key;
    const inSheet = S.screen === 'table' && S.table && S.table.kind === 'sheet';
    if (/^[A-F]$/.test(ev.key) || (inSheet && /^[A-J]$/.test(ev.key))) {
      k = null;
      if (S.ready && activeEditor()) { insertTokens(T(ev.key)); render(); ev.preventDefault(); return; }
    }
    if (!k) return;
    ev.preventDefault();
    if (['pow', 'comma', 'fact', 'pct', 'pi', 'e', 'i', 'y', 'z', 'eq', 'colon', 'dollar'].includes(k)) {
      /* these are SHIFT functions on the keypad: type them directly */
      if (S.ready && activeEditor() && !S.menus.length && INS[k]) {
        if ((k === 'i') && S.app !== 'cplx') return;
        insertTokens(INS[k]); render(); return;
      }
      if (k === 'colon' || k === 'dollar') return;
    }
    press(k);
    const btn = document.querySelector(`[data-k="${CSS.escape(k)}"]`);
    if (btn) { btn.classList.add('pressed'); setTimeout(() => btn.classList.remove('pressed'), 90); }
  });

  let resizeTimer = null;
  window.addEventListener('resize', () => { clearTimeout(resizeTimer); resizeTimer = setTimeout(render, 80); });
}

/* ================================================================ install as an app */
let installEvent = null;
function setupInstall() {
  const btn = $('install');
  if (!btn) return;
  /* installed from the browser, or running inside the Android app (Capacitor) */
  const standalone = window.matchMedia('(display-mode: standalone)').matches || navigator.standalone || !!window.Capacitor;
  if (standalone) { document.documentElement.classList.add('standalone'); return; }
  window.addEventListener('beforeinstallprompt', (ev) => {
    ev.preventDefault();
    installEvent = ev;
    btn.hidden = false;
  });
  btn.addEventListener('click', async () => {
    if (!installEvent) return;
    installEvent.prompt();
    await installEvent.userChoice;
    installEvent = null;
    btn.hidden = true;
  });
  window.addEventListener('appinstalled', () => { btn.hidden = true; });
}

if ('serviceWorker' in navigator && location.protocol !== 'file:' && !window.Capacitor) {
  window.addEventListener('load', () => { navigator.serviceWorker.register('sw.js').catch(() => { /* offline mode unavailable */ }); });
}

/* the phone's back button in the Android app goes one screen back, like BACK;
 * on the HOME screen it closes the app */
function setupAndroidBack() {
  const App = window.Capacitor && window.Capacitor.Plugins && window.Capacitor.Plugins.App;
  if (!App || !App.addListener) return;
  App.addListener('backButton', () => {
    if (!S.ready) return;
    if (S.screen === 'home' && !S.menus.length) { App.exitApp(); return; }
    if (S.menus.length) { S.menus.pop(); render(); return; }
    press('back');
  });
}

/* ================================================================ start */
renderKeys();
bindEvents();
setupInstall();
setupAndroidBack();
CWEngine().then((mod) => {
  bindEngine(mod);
  const saved = load('settings');
  if (saved) Object.assign(S.settings, saved);
  applySettings();
  loadMemory();
  loadSheet();
  const so = load('sheetopts');
  if (so) { S.sheet.auto = so.auto !== false; S.sheet.showFormula = !!so.f; }
  S.ready = true;
  S.screen = 'home';
  refreshTape();
  render();
}).catch((e) => {
  $('screen').innerHTML = `<p class="loading">The C engine could not start: ${h(e.message || e)}</p>`;
});
