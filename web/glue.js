/* Philly Arcade on the web: connects the WebAssembly game (arcade.js / arcade.wasm) to the page.
   Needs a <canvas id="ac" width="1200" height="720" tabindex="0"> and, optionally, buttons with data-k (the phone pad).
   Keys only go to the game while the canvas has focus, so the page still scrolls normally.
   Nothing here asks the browser for permission: no tilt, mic, camera or downloads. */
var PA = (function () {
  var K = { A: 1, B: 2, X: 4, Y: 8, L: 16, R: 32, ZL: 64, ZR: 128, START: 256, SELECT: 512, UP: 1024, DOWN: 2048, LEFT: 4096, RIGHT: 8192 };
  var KEYMAP = { ArrowUp: K.UP, ArrowDown: K.DOWN, ArrowLeft: K.LEFT, ArrowRight: K.RIGHT, KeyW: K.UP, KeyS: K.DOWN, KeyA: K.LEFT, KeyD: K.RIGHT,
                 Space: K.A, Enter: K.A, KeyX: K.A, KeyZ: K.B, Backspace: K.B, KeyC: K.X, KeyV: K.Y, KeyQ: K.L, KeyE: K.R,
                 Escape: K.START, KeyP: K.START, ShiftLeft: K.SELECT, ShiftRight: K.SELECT };
  var cv = document.getElementById('ac'), cx = cv.getContext('2d'), img = null;
  var keys = 0, padKeys = 0, latch = 0, tapLatch = false, touch = { on: false, u: 0, v: 0 }, IN = 0;
  var ctx = null, master = null, sounds = new Map(), music = null, musicKey = '', pending = null;

  function unlock() {
    if (!ctx) { var AC = window.AudioContext || window.webkitAudioContext; if (AC) { ctx = new AC(); master = ctx.createGain(); master.connect(ctx.destination); } }
    if (ctx && ctx.state === 'suspended') ctx.resume();
    if (ctx && pending) { var m = pending; pending = null; api.play(m.H, m.p, m.n, m.v, 1); }
  }
  cv.addEventListener('keydown', function (e) { var k = KEYMAP[e.code]; if (!k) return; keys |= k; latch |= k; e.preventDefault(); unlock(); });
  cv.addEventListener('keyup', function (e) { var k = KEYMAP[e.code]; if (!k) return; keys &= ~k; e.preventDefault(); });
  cv.addEventListener('blur', function () { keys = 0; });
  addEventListener('blur', function () { keys = 0; padKeys = 0; touch.on = false; });

  /* click or tap anywhere on the game: positions as 0..1 across the canvas */
  function where(e) { var r = cv.getBoundingClientRect(); touch.u = (e.clientX - r.left) / r.width; touch.v = (e.clientY - r.top) / r.height; }
  cv.addEventListener('pointerdown', function (e) { cv.focus({ preventScroll: true }); cv.setPointerCapture(e.pointerId); touch.on = true; tapLatch = true; where(e); unlock(); e.preventDefault(); });
  cv.addEventListener('pointermove', function (e) { if (touch.on) where(e); });
  cv.addEventListener('pointerup', function () { touch.on = false; });
  cv.addEventListener('pointercancel', function () { touch.on = false; });

  /* the phone pad */
  document.querySelectorAll('[data-k]').forEach(function (b) {
    var k = +b.dataset.k;
    b.addEventListener('pointerdown', function (e) { b.setPointerCapture(e.pointerId); padKeys |= k; latch |= k; b.classList.add('on'); unlock(); e.preventDefault(); });
    var up = function () { padKeys &= ~k; b.classList.remove('on'); };
    b.addEventListener('pointerup', up); b.addEventListener('pointercancel', up);
    b.addEventListener('contextmenu', function (e) { e.preventDefault(); });
  });

  /* controllers, Nintendo positions: right = A, bottom = B, top = X, left = Y */
  function gamepad() {
    var o = { k: 0, cx: 0, cy: 0 }, pads = navigator.getGamepads ? navigator.getGamepads() : [];
    for (var i = 0; i < pads.length; i++) { var p = pads[i]; if (!p) continue;
      var b = function (n) { return p.buttons[n] && p.buttons[n].pressed; };
      if (b(1)) o.k |= K.A; if (b(0)) o.k |= K.B; if (b(3)) o.k |= K.X; if (b(2)) o.k |= K.Y;
      if (b(4)) o.k |= K.L; if (b(5)) o.k |= K.R; if (b(6)) o.k |= K.ZL; if (b(7)) o.k |= K.ZR;
      if (b(8)) o.k |= K.SELECT; if (b(9)) o.k |= K.START;
      if (b(12) || p.axes[1] < -.5) o.k |= K.UP; if (b(13) || p.axes[1] > .5) o.k |= K.DOWN;
      if (b(14) || p.axes[0] < -.5) o.k |= K.LEFT; if (b(15) || p.axes[0] > .5) o.k |= K.RIGHT;
      if (p.axes.length > 3) { o.cx = p.axes[2]; o.cy = -p.axes[3]; } }
    return o;
  }
  function buffer(H, p, n) {
    var key = p + ':' + n, b = sounds.get(key); if (b) return b;
    var src = H.subarray(p >> 1, (p >> 1) + n); b = ctx.createBuffer(1, n, 22050); var d = b.getChannelData(0);
    for (var i = 0; i < n; i++) d[i] = src[i] / 32768;
    sounds.set(key, b); return b;
  }
  var api = {
    init: function (p) { IN = p >> 2; },
    poll: function (H32) {   /* a press shorter than a frame still counts for one frame */
      var g = gamepad();
      H32[IN] = keys | padKeys | g.k | latch; H32[IN + 1] = (touch.on || tapLatch) ? 1 : 0; latch = 0; tapLatch = false;
      H32[IN + 2] = Math.round(touch.u * 10000); H32[IN + 3] = Math.round(touch.v * 10000);
      H32[IN + 8] = Math.round(g.cx * 1000); H32[IN + 9] = Math.round(g.cy * 1000);
    },
    present: function (H8, p, w, h) {
      if (!img) img = cx.createImageData(w, h);
      img.data.set(H8.subarray(p, p + w * h * 4)); cx.putImageData(img, 0, 0);
    },
    play: function (H, p, n, v, loop) {
      if (!ctx) { if (loop) pending = n ? { H: H, p: p, n: n, v: v } : null; return; }
      if (loop) { var key = p + ':' + n; if (key === musicKey && music) return;
        if (music) { try { music.stop(); } catch (e) {} music = null; } musicKey = key; if (!p || !n) return; }
      var s = ctx.createBufferSource(); s.buffer = buffer(H, p, n); var g = ctx.createGain(); g.gain.value = v; s.connect(g); g.connect(master);
      if (loop) { s.loop = true; music = s; } s.start();
    }
  };
  return api;
})();
var Module = { canvas: document.getElementById('ac') };
