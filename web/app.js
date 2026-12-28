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
  E.history   = J(w('cw_history', 'string', []));
  E.histClear = w('cw_history_clear', null, []);
  E.constants = J(w('cw_constants', 'string', []));
  E.reset     = w('cw_clear_all', null, []);
  const buf = w('cw_buffer', 'number', [])();
  E.put = (values) => values.forEach((v, i) => mod.setValue(buf + 8 * i, v, 'double'));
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
  conj: FN('Conj('), arg: FN('Arg('), rep: FN('ReP('), imp: FN('ImP('),
  and: FN(' and '), or: FN(' or '), xor: FN(' xor '), xnor: FN(' xnor '),
  not: FN('Not('), neg: FN('Neg('),
};
for (const d of '0123456789.') INS[d] = T(d);
for (const v of 'ABCDEF') INS['v' + v] = T(v);
['A', 'B', 'C', 'D'].forEach((m) => { INS['mat' + m] = CONST('Mat' + m); });
INS.matAns = CONST('MatAns');

/* ================================================================ apps and keys */
const APPS = [
  { id: 'calc',   name: 'Calculate',  ico: '1+2', engine: 0 },
  { id: 'cplx',   name: 'Complex',    ico: 'a+bi', engine: 1 },
  { id: 'basen',  name: 'Base-N',     ico: '0x1F', engine: 2 },
  { id: 'matrix', name: 'Matrix',     ico: '[ ]', engine: 3 },
  { id: 'eq',     name: 'Equation',   ico: 'x=?', engine: 0 },
  { id: 'stat',   name: 'Statistics', ico: 'x̄σ', engine: 0 },
];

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
  menus: [],                 // stack of open menus
  ed: newEd(),               // the expression being typed
  mode: 'edit',              // edit | result | error | hist
  result: null,
  resultFmt: 0,
  err: null,
  histSel: 0,
  settings: { angle: 0, numfmt: 0, digits: 0, mixed: 0, polar: 0, base: 10 },
  table: null,               // equation / statistics / matrix editor
  list: null,                // result list screen
  prompt: null,              // CALC / SOLVE / estimate input
  stat: { two: 0, reg: 0, freq: false, rows: [], computed: false },
  eqs: {},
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
  let m = /^(-?\d+) (\d+)\/(\d+)$/.exec(text);
  if (m) return `<span class="whole">${m[1]}</span><span class="frac"><span>${m[2]}</span><span>${m[3]}</span></span>`;
  m = /^(-?)(\d+)\/(\d+)$/.exec(text);
  if (m) return `${m[1] ? '−' : ''}<span class="frac"><span>${m[2]}</span><span>${m[3]}</span></span>`;
  return h(text.replace(/^-/, '−'));
}

function resultHTML(r) {
  if (!r) return '';
  if (r.kind === 'mat') {
    const cells = r.cells.flat().map((c) => `<span>${valueHTML(c)}</span>`).join('');
    return `<span class="mat" style="grid-template-columns:repeat(${r.cols},auto)">${cells}</span>`;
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

function applySettings() {
  const s = S.settings;
  E.set(0, s.angle); E.set(1, s.numfmt); E.set(2, s.digits);
  E.set(3, s.mixed); E.set(4, s.polar); E.set(5, s.base);
  try { localStorage.setItem('cw184-settings', JSON.stringify(s)); } catch (e) { /* private mode */ }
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
    if (it.sub) { openMenu(it.label, it.sub()); return; }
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

function functionMenu() {
  const ins = (label, ...toks) => ({ label, act: () => insertTokens(...toks) });
  if (S.app === 'basen') {
    const base = (label, b) => ({ label, tick: S.settings.base === b, act: () => { S.settings.base = b; applySettings(); reformatBaseN(); } });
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
      ins('Identity(n)', INS.ident), ins('⁻¹  inverse', INS.inv));
  }
  return items;
}

function catalogMenu() {
  return E.constants().map((c) => ({
    label: c.code, val: c.label, act: () => insertTokens(CONST(c.code, '{' + c.code + '}')),
  }));
}

function variableMenu(store) {
  if (S.app === 'matrix' && !store) {
    return [0, 1, 2, 3, 4].map((id) => {
      const m = E.matGet(id), name = id === 4 ? 'MatAns' : 'Mat' + 'ABCD'[id];
      return { label: name, val: m.rows ? `${m.rows}×${m.cols}` : 'empty', act: () => insertTokens(INS[id === 4 ? 'matAns' : 'mat' + 'ABCD'[id]]) };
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
  const angle = ['Degree', 'Radian', 'Gradian'];
  const fmt = s.numfmt === 1 ? `Fix ${s.digits}` : s.numfmt === 2 ? `Sci ${s.digits}` : 'Norm';
  return [
    { label: 'Angle unit', val: angle[s.angle], sub: () => angle.map((a, i) => ({ label: a, tick: s.angle === i, act: set('angle', i) })) },
    { label: 'Number format', val: fmt, sub: () => [
      { label: 'Norm', tick: s.numfmt === 0, act: set('numfmt', 0, { digits: 0 }) },
      { label: 'Fix: decimal places', sub: () => [...Array(10).keys()].map((d) => ({ label: `Fix ${d}`, act: set('numfmt', 1, { digits: d }) })) },
      { label: 'Sci: significant digits', sub: () => [...Array(10).keys()].map((d) => ({ label: `Sci ${d + 1}`, act: set('numfmt', 2, { digits: d + 1 }) })) },
    ] },
    { label: 'Fraction result', val: s.mixed ? 'mixed' : 'improper', sub: () => [
      { label: 'Improper  7/2', tick: !s.mixed, act: set('mixed', 0) },
      { label: 'Mixed  3 1/2', tick: !!s.mixed, act: set('mixed', 1) }] },
    { label: 'Complex result', val: s.polar ? 'r∠θ' : 'a+bi', sub: () => [
      { label: 'a+bi', tick: !s.polar, act: set('polar', 0) },
      { label: 'r∠θ', tick: !!s.polar, act: set('polar', 1) }] },
    { label: 'Reset variables and history', act: () => { E.reset(); S.stat.rows = []; refreshTape(); flash('Variables, matrices and history cleared'); } },
  ];
}

function toolsMenu() {
  if (S.screen === 'table' && S.table.kind === 'stat') return statTools();
  if (S.screen === 'table' && S.table.kind === 'eq') return [{ label: 'Solve', act: computeTable }, { label: 'Clear all coefficients', act: () => clearTable() }];
  if (S.screen === 'table' && S.table.kind === 'mat') return [{ label: 'Clear this matrix', act: () => clearTable() }];
  const items = [
    { label: 'CALC  enter values for the variables', act: startCalc },
    { label: 'SOLVE  find x', act: startSolve },
    { label: 'History', act: () => { if (pastList().length) { S.mode = 'hist'; S.histSel = 0; } } },
    { label: 'Clear history', act: () => { E.histClear(); refreshTape(); } },
  ];
  if (S.app === 'matrix') items.unshift({ label: 'Edit a matrix', act: matrixMenuOpen });
  if (S.app === 'basen' || S.app === 'matrix') return items.filter((i) => !/CALC|SOLVE/.test(i.label));
  return items;
}

/* ================================================================ screens */
function goHome() { closeMenus(); S.screen = 'home'; }

function openApp(id) {
  S.app = id;
  closeMenus();
  S.prompt = null; S.list = null;
  if (id === 'eq') { S.screen = 'blank'; openMenu('Equation', eqMenu()); }
  else if (id === 'stat') { S.screen = 'blank'; openMenu('Statistics', statMenu()); }
  else if (id === 'matrix') { S.screen = 'calc'; S.ed = newEd(); S.mode = 'edit'; matrixMenuOpen(); }
  else { S.screen = 'calc'; S.ed = newEd(); S.mode = 'edit'; S.result = null; }
  renderKeys();
}

function activeEditor() {
  if (S.menus.length) return null;
  if (S.screen === 'prompt') return S.prompt.ed;
  if (S.screen === 'table') return S.table.ed;
  if (S.screen === 'calc') return S.ed;
  return null;
}

/* the first key after a result: an operator continues from Ans, anything else starts over */
function beginTyping(tok) {
  if (S.screen === 'table' && !S.table.editing) { S.table.editing = true; S.table.ed = newEd(); return; }
  if (S.screen !== 'calc') return;
  if (S.mode === 'hist') S.mode = 'edit';
  if (S.mode === 'result' || S.mode === 'error') {
    const continues = ['+', '-', '×', '÷', '^', '²', '³', '⁻¹', '!', '%', '/', ' and ', ' or ', ' xor ', ' xnor '].includes(tok.e);
    S.ed = newEd(continues && S.mode === 'result' && S.result && S.result.kind !== 'pair' ? [INS.ans] : []);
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
  if (S.mode !== 'result' || !S.result || S.result.kind === 'mat') return;
  const r = E.format(kind);
  if (!r.ok) { S.mode = 'error'; S.err = r; return; }
  S.result = r;
  S.resultFmt = kind;
}

function reformatBaseN() { /* the result already holds all four bases; render() picks the right one */ }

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
      if (S.mode === 'result' && S.result && S.result.kind !== 'mat' && S.app !== 'basen') openMenu('Format', formatMenu());
      return true;
    case 'sd':
      if (S.mode === 'result' && S.result && S.result.kind === 'num') showFormat(S.resultFmt === 1 ? 0 : 1);
      return true;
    case 'back':
      if (S.app === 'matrix') { matrixMenuOpen(); return true; }
      if (S.mode === 'result') { S.mode = 'edit'; return true; }
      return true;
  }
  return false;
}

function useExpression(expr) {
  /* turn engine text back into tokens, one character at a time (symbols are single code points) */
  const names = Object.values(INS).filter((t) => t.e.length > 1).sort((a, b) => b.e.length - a.e.length);
  const toks = [];
  let i = 0;
  while (i < expr.length) {
    const hit = names.find((t) => expr.startsWith(t.e, i));
    if (hit) { toks.push(hit); i += hit.e.length; continue; }
    if (expr[i] === '{') {
      const j = expr.indexOf('}', i);
      const code = expr.slice(i + 1, j);
      toks.push(CONST(code, '{' + code + '}'));
      i = j + 1; continue;
    }
    const ch = String.fromCodePoint(expr.codePointAt(i));
    toks.push(ch === '-' ? INS.sub : T(ch));
    i += ch.length;
  }
  S.ed = newEd(toks);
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
  const v = used.includes(6) || !used.length ? 6 : used[0];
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
  if (k === 'back') { S.screen = p.back; S.prompt = null; return true; }
  if (k === 'ac') { p.ed = newEd(); p.error = null; return true; }
  if (k === 'del') { edDel(p.ed); p.error = null; return true; }
  if (k === 'left') { p.ed.c = Math.max(0, p.ed.c - 1); return true; }
  if (k === 'right') { p.ed.c = Math.min(p.ed.t.length, p.ed.c + 1); return true; }
  return false;
}

/* ---------------------------------------------------------------- tables (Equation, Statistics, Matrix) */
function makeTable(kind, title, headers, rows, cols, values, opts = {}) {
  const cells = [];
  for (let r = 0; r < rows; r++) {
    cells.push([]);
    for (let c = 0; c < cols; c++) {
      const v = values && values[r] && values[r][c] !== undefined ? values[r][c] : (opts.blank ? null : 0);
      cells[r].push(v === null ? null : { v, text: fmtNum(v) });
    }
  }
  return { kind, title, headers, cells, r: 0, c: 0, top: 0, editing: false, ed: newEd(), grow: !!opts.grow, ...opts };
}

function fmtNum(v) {
  if (v === null || v === undefined) return '';
  const r = E.quiet(String(v));
  return r.ok ? r.text : String(v);
}

function tableKey(k) {
  const t = S.table;
  const rows = t.cells.length, cols = t.headers.length;
  if (t.editing) {
    if (k === 'exe') {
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
    if (k === 'ok') { tableKey('exe'); return true; }
    return false;
  }
  switch (k) {
    case 'up': t.r = Math.max(0, t.r - 1); break;
    case 'down': t.r = Math.min(rows - 1, t.r + 1); break;
    case 'left': t.c = Math.max(0, t.c - 1); break;
    case 'right': t.c = Math.min(cols - 1, t.c + 1); break;
    case 'exe': if (t.kind === 'stat') t.r = Math.min(rows - 1, t.r + 1); else computeTable(); break;
    case 'ok': computeTable(); break;
    case 'del':
      if (t.kind === 'stat') { if (t.cells[t.r][t.c]) t.cells[t.r][t.c] = t.c === 2 ? { v: 1, text: '1' } : null; }
      else t.cells[t.r][t.c] = { v: 0, text: '0' };
      saveTable();
      break;
    case 'back': tableBack(); break;
    case 'ac': break;
    default: return false;
  }
  return true;

  function advance() {
    if (t.kind === 'stat') {
      if (t.c === 0 && t.headers.length > 1 && t.cells[t.r][1] === null) t.c = 1;     // x then y
      else { t.c = 0; t.r++; }
      if (t.r >= t.cells.length) t.cells.push(t.headers.map((hd) => (hd === 'Freq' ? { v: 1, text: '1' } : null)));
      ensureStatRow();
    } else if (t.c < cols - 1) t.c++;
    else if (t.r < rows - 1) { t.r++; t.c = 0; }
    saveTable();
  }
}

function ensureStatRow() {
  const t = S.table;
  const last = t.cells[t.cells.length - 1];
  if (last.some((c, i) => c && t.headers[i] !== 'Freq')) t.cells.push(t.headers.map((hd) => (hd === 'Freq' ? { v: 1, text: '1' } : null)));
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
    const vals = t.cells.flat().map((c) => (c ? c.v : 0));
    E.put(vals);
    E.matSet(t.id, t.cells.length, t.headers.length);
  } else if (t.kind === 'eq') {
    S.eqs[t.key] = t.cells.map((row) => row.map((c) => c.v));
  } else if (t.kind === 'stat') {
    S.stat.rows = t.cells.map((row) => row.map((c) => (c ? c.v : null)));
  }
}

function tableBack() {
  const t = S.table;
  if (t.kind === 'mat') { matrixMenuOpen(); return; }
  if (t.kind === 'eq') { S.screen = 'blank'; openMenu('Equation', eqMenu()); return; }
  if (t.kind === 'stat') { S.screen = 'blank'; openMenu('Statistics', statMenu()); }
}

function computeTable() {
  const t = S.table;
  saveTable();
  if (t.kind === 'eq') solveEquation();
  else if (t.kind === 'stat') statResults();
  else if (t.kind === 'mat') { S.screen = 'calc'; S.ed = newEd([INS['mat' + 'ABCD'[t.id]]]); S.mode = 'edit'; }
}

/* ---------------------------------------------------------------- Equation */
function eqMenu() {
  return [
    { label: 'Simultaneous equations', sub: () => [2, 3, 4].map((n) => ({ label: `${n} unknowns`, act: () => openEq('lin', n) })) },
    { label: 'Polynomial', sub: () => [2, 3, 4].map((n) => ({ label: `degree ${n}  ` + ['', '', 'ax²+bx+c', 'ax³+…+d', 'ax⁴+…+e'][n], act: () => openEq('poly', n) })) },
  ];
}

function openEq(kind, n) {
  const key = kind + n;
  const names = ['x', 'y', 'z', 't'];
  const headers = kind === 'lin' ? [...names.slice(0, n), '='] : ['x⁴', 'x³', 'x²', 'x', '1'].slice(4 - n);
  const rows = kind === 'lin' ? n : 1;
  const saved = S.eqs[key] || (kind === 'poly' ? [[1, ...Array(n).fill(0)]] : null);
  S.table = makeTable('eq', kind === 'lin' ? `${n} unknowns` : `degree ${n}`, headers, rows, headers.length, saved);
  S.table.eqKind = kind; S.table.n = n; S.table.key = key;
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
    else if (r.ok) items = r.x.map((v, i) => [['x', 'y', 'z', 't'][i], v]);
  } else {
    E.put(vals[0]);
    r = E.poly(t.n);
    if (r.ok) {
      items = r.roots.map((v, i) => [`x${'₁₂₃₄'[i]}`, v]);
      r.extrema.forEach((e) => {
        const word = e.kind === 'max' ? (t.n === 2 ? 'Maximum' : 'Local max') : (t.n === 2 ? 'Minimum' : 'Local min');
        items.push([`${word} x`, e.x], [`${word} y`, e.y]);
      });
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
    { label: '1-Variable', act: () => { S.stat.two = 0; S.stat.rows = []; openStatEditor(); } },
    { label: '2-Variable', sub: () => REGS.map((name, i) => ({ label: name, act: () => { S.stat.two = 1; S.stat.reg = i; S.stat.rows = []; openStatEditor(); } })) },
  ];
}

function openStatEditor() {
  const st = S.stat;
  const headers = st.two ? ['x', 'y'] : ['x'];
  if (st.freq) headers.push('Freq');
  const rows = st.rows.length ? st.rows : [];
  const values = rows.map((r) => headers.map((hd, i) => (r[i] === undefined ? (hd === 'Freq' ? 1 : null) : r[i])));
  S.table = makeTable('stat', st.two ? REGS[st.reg] : '1-Variable', headers, Math.max(values.length, 1), headers.length, values, { blank: true });
  ensureStatRow();
  S.table.c = 0;
  S.screen = 'table';
}

function statTools() {
  const st = S.stat;
  const items = [
    { label: 'Results', act: statResults },
    { label: `Frequency column: ${st.freq ? 'on' : 'off'}`, act: () => { saveTable(); st.freq = !st.freq; st.rows = st.rows.map((r) => r.slice(0, st.two ? 2 : 1).concat(st.freq ? [1] : [])); openStatEditor(); } },
    { label: 'Delete this row', act: () => { S.table.cells.splice(S.table.r, 1); if (!S.table.cells.length) S.table.cells.push(S.table.headers.map(() => null)); S.table.r = Math.min(S.table.r, S.table.cells.length - 1); ensureStatRow(); saveTable(); } },
    { label: 'Clear all data', act: () => { st.rows = []; openStatEditor(); } },
  ];
  if (st.two) {
    items.splice(1, 0, { label: 'Regression type', val: REGS[st.reg], sub: () => REGS.map((n, i) => ({ label: n, tick: i === st.reg, act: () => { st.reg = i; S.table.title = n; } })) });
    items.splice(2, 0, { label: 'Estimate ŷ for an x', act: () => statEstimate(0) }, { label: 'Estimate x̂ for a y', act: () => statEstimate(1) });
  }
  return items;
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

function statResults() {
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

/* ---------------------------------------------------------------- Matrix */
function matrixMenuOpen() {
  closeMenus();
  S.screen = 'calc';
  const define = (id) => {
    const m = E.matGet(id);
    return {
      label: `Define Mat${'ABCD'[id]}`, val: m.rows ? `${m.rows}×${m.cols}` : 'empty',
      sub: () => [1, 2, 3, 4].flatMap((r) => [1, 2, 3, 4].map((c) => ({ label: `${r} × ${c}`, tick: m.rows === r && m.cols === c, act: () => editMatrix(id, r, c) }))),
    };
  };
  openMenu('Matrix', [
    { label: 'Matrix calculation', act: () => { S.screen = 'calc'; S.mode = 'edit'; } },
    define(0), define(1), define(2), define(3),
  ]);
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

/* ---------------------------------------------------------------- result lists */
function listKey(k) {
  const L = S.list;
  if (k === 'up') L.sel = Math.max(0, L.sel - 1);
  else if (k === 'down') L.sel = Math.min(L.items.length - 1, L.sel + 1);
  else if (k === 'back' || k === 'ac' || k === 'exe' || k === 'ok') { S.screen = L.back; S.list = null; }
  else return false;
  return true;
}

/* ================================================================ key handling */
let flashMsg = null, flashTimer = null;
function flash(msg) {
  flashMsg = msg;
  clearTimeout(flashTimer);
  flashTimer = setTimeout(() => { flashMsg = null; render(); }, 1800);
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
  if (act === 'tools') { openMenu('Tools', toolsMenu()); render(); return; }
  if (act === 'func' && activeEditor()) { openMenu('Function', functionMenu()); render(); return; }
  if (act === 'cat' && activeEditor()) { openMenu('Constants', catalogMenu()); render(); return; }
  if ((act === 'var' || act === 'sto') && (S.screen === 'calc' || activeEditor())) {
    if (act === 'sto' && S.app === 'matrix') { render(); return; }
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
  else if (k === 'up') S.homeSel = (S.homeSel + n - 3) % n;
  else if (k === 'down') S.homeSel = (S.homeSel + 3) % n;
  else if (k === 'ok' || k === 'exe') openApp(APPS[S.homeSel].id);
  else if (/^[1-6]$/.test(k)) openApp(APPS[+k - 1].id);
  else if (k === 'back' && S.app) { openApp(S.app); }
}

/* ================================================================ rendering */
function renderStatus() {
  const s = S.settings;
  const parts = [];
  parts.push(`<span class="flag ${S.shift ? 'on' : ''}">S</span>`);
  if (S.app === 'basen') parts.push(`<span class="flag on">${{ 2: 'Bin', 8: 'Oct', 10: 'Dec', 16: 'Hex' }[s.base]}</span>`);
  else parts.push(`<span class="flag">${['D', 'R', 'G'][s.angle]}</span>`);
  if (s.numfmt) parts.push(`<span class="flag">${s.numfmt === 1 ? 'FIX' : 'SCI'}</span>`);
  parts.push('<span class="grow"></span>');
  parts.push(`<span class="app">${S.screen === 'home' ? 'HOME' : h(appInfo().name)}</span>`);
  $('status').innerHTML = parts.join('');
}

function menuHTML(m) {
  const VISIBLE = 6;
  if (m.sel < m.top) m.top = m.sel;
  if (m.sel >= m.top + VISIBLE) m.top = m.sel - VISIBLE + 1;
  const rows = m.items.slice(m.top, m.top + VISIBLE).map((it, j) => {
    const i = m.top + j;
    const val = it.tick ? '<span class="tick">●</span>' : it.val !== undefined ? `<span class="val">${h(it.val)}</span>` : (it.sub ? '<span class="val">▸</span>' : '');
    return `<li class="${i === m.sel ? 'sel' : ''}" data-menu="${i}"><span><span class="num">${i < 9 ? i + 1 : ''}</span>${h(it.label)}</span>${val}</li>`;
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
      return `<div class="past-row ${i === S.histSel ? 'sel' : ''}" data-hist="${i}"><span>${h(p.expr)}</span><span>${h(p.result)}</span></div>`;
    }).join('');
    return `<div class="past">${rows}</div><div class="hint">▲▼ choose · EXE use it again · BACK return</div>`;
  }
  if (S.mode === 'error') {
    const at = tokenAt(S.ed, S.err.pos < 0 ? 1e9 : S.err.pos);
    return `<div class="input">${edHTML(S.ed, false, at)}</div>
      <div class="error"><strong>${h(S.err.err)}</strong><p>${errorHelp(S.err.err)}</p><p>◀ ▶ or BACK to fix it</p></div>`;
  }
  const past = S.mode === 'edit' ? pastList().slice(0, 3).reverse() : [];
  const pastRows = past.map((p) => `<div class="past-row"><span>${h(p.expr)}</span><span>${h(p.result)}</span></div>`).join('');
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
    calc: 'Type a calculation and press EXE',
    cplx: 'SHIFT 9 types i · SHIFT 2 types ∠',
    basen: 'FUNCTION switches base · keys x…log type A–F',
    matrix: 'VARIABLE inserts MatA… · BACK edits matrices',
  }[S.app] || '';
}

function errorHelp(err) {
  return {
    'Syntax ERROR': 'Something is missing or in the wrong place.',
    'Math ERROR': 'The answer is out of range, or not defined (like ÷0).',
    'Stack ERROR': 'The calculation is too long or nested too deeply.',
    'Dimension ERROR': 'The matrix sizes do not fit this operation.',
    'Argument ERROR': 'This function needs a different number of values.',
    "Can't Solve": 'No answer found. Try another start value.',
    'Time Out': 'The calculation took too many steps.',
  }[err] || '';
}

function tableHTML() {
  const t = S.table;
  const VISIBLE = t.kind === 'stat' ? 5 : 4;
  if (t.r < t.top) t.top = t.r;
  if (t.r >= t.top + VISIBLE) t.top = t.r - VISIBLE + 1;
  const head = `<tr><th></th>${t.headers.map((x) => `<th>${h(x)}</th>`).join('')}</tr>`;
  const body = t.cells.slice(t.top, t.top + VISIBLE).map((row, j) => {
    const r = t.top + j;
    const cells = row.map((cell, c) => {
      const sel = r === t.r && c === t.c;
      const cls = sel ? (t.editing ? 'edit' : 'sel') : '';
      const content = sel && t.editing ? edHTML(t.ed, true) : cell ? valueHTML(cell.text) : '';
      return `<td class="${cls}" data-cell="${r},${c}">${content}</td>`;
    }).join('');
    return `<tr><td class="rowhead">${t.kind === 'eq' && t.eqKind === 'poly' ? '' : r + 1}</td>${cells}</tr>`;
  }).join('');
  const cur = t.cells[t.r] && t.cells[t.r][t.c];
  const line = t.error ? `<b>${h(t.error)}</b>` : cur ? `${h(t.headers[t.c])}${t.kind === 'stat' ? t.r + 1 : ''} = ${h(cur.text)}` : '';
  const hint = {
    eq: 'type a number, EXE enters · OK solves',
    stat: 'EXE enters · OK results · TOOLS more',
    mat: 'type a number, EXE enters · OK use it',
  }[t.kind];
  return `<p class="menu-title">${h(t.title)}</p><div class="grid-wrap"><table class="cells">${head}${body}</table></div>
    <div class="cell-line">${line}</div><div class="hint">${hint}</div>`;
}

function listHTML() {
  const L = S.list;
  const VISIBLE = 6;
  const top = Math.max(0, Math.min(L.sel - 2, L.items.length - VISIBLE));
  const rows = L.items.slice(top, top + VISIBLE).map(([name, v], j) => {
    const i = top + j;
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
  return `<div class="apps">${APPS.map((a, i) => `<div class="app-tile ${i === S.homeSel ? 'sel' : ''}" data-app="${i}">
    <span class="ico">${h(a.ico)}</span><span>${h(a.name)}</span></div>`).join('')}</div>`;
}

function render() {
  if (!S.ready) return;
  if (S.screen === 'blank' && !S.menus.length) openMenu(appInfo().name, S.app === 'eq' ? eqMenu() : statMenu());
  renderStatus();
  let html;
  if (S.menus.length) html = menuHTML(S.menus[S.menus.length - 1]);
  else if (S.screen === 'home') html = homeHTML();
  else if (S.screen === 'calc') html = calcHTML();
  else if (S.screen === 'table') html = tableHTML();
  else if (S.screen === 'list') html = listHTML();
  else if (S.screen === 'prompt') html = promptHTML();
  else html = '';
  if (flashMsg) html += `<div class="hint" role="status">${h(flashMsg)}</div>`;
  $('screen').innerHTML = html;
  document.querySelector('[data-k="shift"]').classList.toggle('on', S.shift);
}

/* the keypad, drawn from the tables above (labels change in Base-N) */
function renderKeys() {
  const keyHTML = ([k, label, alt, altLabel, cls]) => {
    let lab = label, altL = altLabel, off = false;
    if (S.app === 'basen') {
      if (BASEN_KEYS[k]) { lab = BASEN_KEYS[k][1]; altL = k === 'inv' ? 'Neg' : ''; }
      if (BASEN_OFF.has(k) || (alt && BASEN_OFF.has(alt))) altL = alt && BASEN_OFF.has(alt) ? '' : altL;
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
  if (!list.length) { el.innerHTML = '<li class="tape-empty">Your calculations will appear here. Click one to use it again.</li>'; return; }
  el.innerHTML = list.map((p, i) => `<li data-tape="${i}"><span class="te">${h(p.expr)}</span><span class="tr">${h(p.result)}</span></li>`).join('');
}

/* ================================================================ events */
function bindEvents() {
  document.querySelector('.device').addEventListener('pointerdown', (ev) => {
    const btn = ev.target.closest('[data-k]');
    if (!btn) return;
    ev.preventDefault();
    btn.classList.add('pressed');
    setTimeout(() => btn.classList.remove('pressed'), 90);
    press(btn.dataset.k);
  });
  /* keyboard activation of the on-screen keys (Enter / Space on a focused key) */
  document.querySelector('.device').addEventListener('click', (ev) => {
    const btn = ev.target.closest('[data-k]');
    if (btn && ev.detail === 0) press(btn.dataset.k);
  });

  /* tapping the LCD: menus, app tiles, table cells */
  $('screen').addEventListener('click', (ev) => {
    const menu = ev.target.closest('[data-menu]');
    if (menu) { const m = S.menus[S.menus.length - 1]; m.sel = +menu.dataset.menu; menuKey('ok'); render(); return; }
    const app = ev.target.closest('[data-app]');
    if (app) { openApp(APPS[+app.dataset.app].id); render(); return; }
    const cell = ev.target.closest('[data-cell]');
    if (cell && S.table && !S.table.editing) { const [r, c] = cell.dataset.cell.split(',').map(Number); S.table.r = r; S.table.c = c; render(); return; }
    const hist = ev.target.closest('[data-hist]');
    if (hist) { useExpression(pastList()[+hist.dataset.hist].expr); render(); }
  });

  $('tape').addEventListener('click', (ev) => {
    const li = ev.target.closest('[data-tape]');
    if (!li || !S.ready) return;
    const p = E.history()[+li.dataset.tape];
    if (!p || p.expr.startsWith('SOLVE ')) return;
    if (!['calc', 'cplx', 'basen', 'matrix'].includes(S.app) || S.screen !== 'calc') openApp('calc');
    closeMenus();
    useExpression(p.expr);
    render();
  });
  $('clearHist').addEventListener('click', () => { if (S.ready) { E.histClear(); refreshTape(); render(); } });

  const KEYMAP = {
    Enter: 'exe', '=': 'eq', Backspace: 'del', Delete: 'ac', Escape: 'ac',
    ArrowUp: 'up', ArrowDown: 'down', ArrowLeft: 'left', ArrowRight: 'right',
    '+': 'add', '-': 'sub', '*': 'mul', '/': 'div', '^': 'pow', '(': 'lp', ')': 'rp', ',': 'comma',
    '!': 'fact', '%': 'pct', '.': '.', s: 'sin', c: 'cos', t: 'tan', l: 'log', n: 'ln', r: 'sqrt',
    p: 'pi', x: 'x', y: 'y', z: 'z', e: 'e', i: 'i', Home: 'home', Tab: null,
  };
  document.addEventListener('keydown', (ev) => {
    if (ev.ctrlKey || ev.metaKey || ev.altKey) return;
    if (ev.target.closest && ev.target.closest('summary, a, .link')) return;
    let k = KEYMAP[ev.key];
    if (/^[0-9]$/.test(ev.key)) k = ev.key;
    if (/^[A-F]$/.test(ev.key)) {
      k = null;
      if (S.ready && activeEditor()) { insertTokens(T(ev.key)); render(); ev.preventDefault(); return; }
    }
    if (!k) return;
    ev.preventDefault();
    if (['pow', 'comma', 'fact', 'pct', 'pi', 'e', 'i', 'y', 'z', 'eq'].includes(k)) {
      /* these are SHIFT functions on the keypad: type them directly */
      if (S.ready && activeEditor() && !S.menus.length && INS[k]) {
        if ((k === 'i') && S.app !== 'cplx') return;
        insertTokens(INS[k]); render(); return;
      }
    }
    press(k);
    const btn = document.querySelector(`[data-k="${CSS.escape(k)}"]`);
    if (btn) { btn.classList.add('pressed'); setTimeout(() => btn.classList.remove('pressed'), 90); }
  });
}

/* ================================================================ start */
renderKeys();
bindEvents();
CWEngine().then((mod) => {
  bindEngine(mod);
  try {
    const saved = JSON.parse(localStorage.getItem('cw184-settings') || 'null');
    if (saved) Object.assign(S.settings, saved);
  } catch (e) { /* ignore */ }
  applySettings();
  S.ready = true;
  S.screen = 'home';
  refreshTape();
  render();
}).catch((e) => {
  $('screen').innerHTML = `<p class="loading">The C engine could not start: ${h(e.message || e)}</p>`;
});
