/* ps5: New Year decoration (snow, a string of lights, a tree, a greeting) of the settings page, the file manager, the speed test and the
 * Transmission web interface. Shown from 15 December to 14 January by the clock of the browser. Every picture is drawn once; what moves is only
 * CSS transform and opacity, so the browser of the console has almost nothing to compute. Nothing here takes clicks (pointer-events: none).
 * Switched by the setting "newyear": window.PS5NY.set(true|false). */
(function () {
    var TAU = Math.PI * 2, COL = ['#ff4b4b', '#ffc93c', '#3ddc84', '#4aa8ff', '#ff7ad9'], STRIP = 32, TILE = 512;
    var T = {
        en: { soon: 'Happy New Year!', now: 'Happy New Year!', left: 'Until the New Year', d: ['day', 'days', 'days'] },
        ru: { soon: 'С наступающим Новым годом!', now: 'С Новым годом!', left: 'До Нового года', d: ['день', 'дня', 'дней'] },
        uk: { soon: 'З прийдешнім Новим роком!', now: 'З Новим роком!', left: 'До Нового року', d: ['день', 'дні', 'днів'] }
    };
    var root = null, style = null, greet = null, timer = 0, corner = null, strip = null, web = false;
    var seed = 7;
    function rnd() { seed = (seed * 16807) % 2147483647; return seed / 2147483647; }
    function div(cls, parent) { var e = document.createElement('div'); e.className = cls; if (parent) parent.appendChild(e); return e; }
    function canvas(w, h, draw, parent, cls) {
        var c = document.createElement('canvas'), k = Math.min(2, window.devicePixelRatio || 1);
        c.width = Math.round(w * k); c.height = Math.round(h * k); c.style.width = w + 'px'; c.style.height = h + 'px';
        if (cls) c.className = cls;
        var g = c.getContext('2d'); g.scale(k, k); draw(g);
        if (parent) parent.appendChild(c);
        return c;
    }
    function glow(g, x, y, r, c, a) {
        var q = g.createRadialGradient(x, y, 0, x, y, r); q.addColorStop(0, c); q.addColorStop(1, 'rgba(0,0,0,0)');
        g.save(); g.globalAlpha = a; g.fillStyle = q; g.fillRect(x - r, y - r, 2 * r, 2 * r); g.restore();
    }
    function inSeason(d) { return (d.getMonth() === 11 && d.getDate() >= 15) || (d.getMonth() === 0 && d.getDate() <= 14); }

    /* one tile of snow; a flake that crosses the edge is drawn on both sides, so the tiles join */
    function snowTile(n, r0, r1) {
        return canvas(TILE, TILE, function (g) {
            g.fillStyle = '#fff';
            for (var i = 0; i < n; i++) {
                var x = rnd() * TILE, y = rnd() * TILE, r = r0 + rnd() * (r1 - r0);
                g.globalAlpha = .55 + rnd() * .45;
                for (var a = -1; a < 2; a++) for (var b = -1; b < 2; b++) { g.beginPath(); g.arc(x + a * TILE, y + b * TILE, r, 0, TAU); g.fill(); }
            }
        }).toDataURL();
    }
    /* a strip of snow that lies on a card; it repeats every 240 px */
    function capTile() {
        return canvas(240, 18, function (g) {
            var q = g.createLinearGradient(0, 0, 0, 18), x; q.addColorStop(0, '#fff'); q.addColorStop(1, '#bcd3ea');
            g.fillStyle = q; g.beginPath(); g.moveTo(0, 18 - 6);
            for (x = 0; x <= 240; x += 2) g.lineTo(x, 6 + 2.6 * Math.sin(x / 240 * TAU * 2) + 1.7 * Math.sin(x / 240 * TAU * 5 + 1));
            for (x = 240; x >= 0; x -= 2) g.lineTo(x, 13 + 1.8 * Math.sin(x / 240 * TAU * 4 + 2) + 1.2 * Math.sin(x / 240 * TAU * 7));
            g.closePath(); g.fill();
        }).toDataURL();
    }
    /* layer -1: the wire and the bulbs that are off; 0..2: the lit bulbs of one third */
    function lights(g, w, layer) {
        var n = Math.max(1, Math.round(w / 124)), span = w / n, id = 0;
        for (var j = 0; j < n; j++) {
            var x0 = j * span;
            if (layer < 0) { g.strokeStyle = '#2f6b48'; g.lineWidth = 2.6; g.beginPath(); g.moveTo(x0, 1); g.quadraticCurveTo(x0 + span / 2, 27, x0 + span, 1); g.stroke(); }
            for (var i = 0; i < 5; i++, id++) {
                var u = (i + .5) / 5, x = x0 + span * u, y = 1 + 52 * u * (1 - u), c = COL[id % 5];
                if (layer >= 0 && id % 3 !== layer) continue;
                if (layer >= 0) glow(g, x, y + 9, 24, c, .6);
                g.save(); g.translate(x, y); g.rotate((u - .5) * -.5);
                if (layer < 0) { g.fillStyle = '#37424f'; g.fillRect(-2.6, -1, 5.2, 5); g.globalAlpha = .45; }
                g.fillStyle = c; g.beginPath(); g.ellipse(0, 10, 4.7, 7.4, 0, 0, TAU); g.fill();
                if (layer >= 0) { g.fillStyle = '#fff'; g.globalAlpha = .75; g.beginPath(); g.ellipse(-1.3, 8, 1.3, 2.7, 0, 0, TAU); g.fill(); }
                g.restore();
            }
        }
    }
    var TOYS = [[-.24, .17], [-.08, .15], [.1, .18], [.25, .16], [-.15, .29], [.04, .27], [.17, .34], [-.14, .41], [.02, .42], [.1, .53], [-.07, .56], [.02, .67]];
    function star(g, X, y, H) {
        g.fillStyle = '#ffe07a'; g.beginPath();
        for (var i = 0; i < 10; i++) { var r = i % 2 ? H * .026 : H * .06, a = -Math.PI / 2 + i * Math.PI / 5; g.lineTo(X + Math.cos(a) * r, y + Math.sin(a) * r); }
        g.fill();
    }
    function tree(g, X, Y, H, layer) {
        if (layer >= 0) {
            TOYS.forEach(function (p, i) {
                if (i % 2 !== layer) return;
                var x = X + p[0] * H, y = Y - p[1] * H; glow(g, x, y, H * .09, COL[i % 5], .8); g.fillStyle = COL[i % 5]; g.beginPath(); g.arc(x, y, H * .02, 0, TAU); g.fill();
            });
            if (layer === 0) { glow(g, X, Y - H * .92, H * .2, '#ffd45e', .8); star(g, X, Y - H * .92, H); }
            return;
        }
        glow(g, X, Y - H * .5, H * .62, '#2c7a4b', .35);
        g.fillStyle = '#6b4327'; g.fillRect(X - H * .045, Y - H * .13, H * .09, H * .13);
        [[.12, .48, 1, '#14633a'], [.33, .68, .78, '#1a7a47'], [.55, .9, .54, '#239055']].forEach(function (t) {
            var y0 = Y - H * t[0], y1 = Y - H * t[1], w = H * .36 * t[2], m = 6;
            g.fillStyle = t[3]; g.beginPath(); g.moveTo(X, y1); g.quadraticCurveTo(X + w * .35, y0 - (y0 - y1) * .35, X + w, y0);
            for (var i = 0; i < m; i++) g.quadraticCurveTo(X + w - 2 * w * (i + .5) / m, y0 + H * .05, X + w - 2 * w * (i + 1) / m, y0);
            g.quadraticCurveTo(X - w * .35, y0 - (y0 - y1) * .35, X, y1); g.fill();
            g.strokeStyle = 'rgba(255,255,255,.75)'; g.lineWidth = H * .012; g.beginPath(); g.moveTo(X - w * .8, y0 - H * .03); g.quadraticCurveTo(X, y0 + H * .035, X + w * .62, y0 - H * .075); g.stroke();
        });
        TOYS.forEach(function (p, i) { g.globalAlpha = .55; g.fillStyle = COL[i % 5]; g.beginPath(); g.arc(X + p[0] * H, Y - p[1] * H, H * .02, 0, TAU); g.fill(); g.globalAlpha = 1; });
        star(g, X, Y - H * .92, H);
        [[-.34, .13, '#c62d3a', '#ffd45e'], [.17, .15, '#2f6fd0', '#fff']].forEach(function (b) {
            var x = X + b[0] * H, z = b[1] * H, y = Y - z * .82;
            g.fillStyle = b[2]; g.fillRect(x, y, z, z * .82); g.fillStyle = b[3]; g.fillRect(x + z * .42, y, z * .16, z * .82);
            g.strokeStyle = b[3]; g.lineWidth = z * .09;
            g.beginPath(); g.ellipse(x + z * .34, y - z * .09, z * .15, z * .09, .4, 0, TAU); g.stroke();
            g.beginPath(); g.ellipse(x + z * .66, y - z * .09, z * .15, z * .09, -.4, 0, TAU); g.stroke();
        });
    }
    function drift(g, w, h, back) {
        g.fillStyle = back ? '#9fbcd8' : '#eef5fc'; g.beginPath(); g.moveTo(0, h);
        for (var x = 0; x <= w + 12; x += 12) g.lineTo(x, h - (back ? 30 : 17) * (.62 + .38 * Math.sin(x / (back ? 113 : 80) + (back ? 1 : 3))));
        g.lineTo(w + 12, h); g.fill();
    }

    var CSS = '#ps5-ny,#ps5-ny *{pointer-events:none}#ps5-ny{position:fixed;inset:0;overflow:hidden;z-index:5}' +
        '#ps5-ny .ny-sway{position:absolute;top:0;bottom:0;left:-24px;right:-24px;animation:nySway 7s ease-in-out infinite alternate;will-change:transform}' +
        '#ps5-ny .ny-snow{position:absolute;left:0;right:0;bottom:0;top:-512px;animation:nyFall linear infinite;will-change:transform}' +
        '#ps5-ny .ny-top,#ps5-ny .ny-low{position:absolute;left:0;right:0}#ps5-ny .ny-top{top:0;height:46px}#ps5-ny .ny-low{bottom:0;height:200px;transition:opacity .4s}' +
        '#ps5-ny canvas{position:absolute;left:0;top:0}#ps5-ny .ny-blink{animation:nyBlink 2.4s ease-in-out infinite;will-change:opacity}' +
        '@keyframes nyFall{to{transform:translate3d(0,512px,0)}}@keyframes nySway{from{transform:translate3d(-14px,0,0)}to{transform:translate3d(14px,0,0)}}' +
        '@keyframes nyBlink{0%,100%{opacity:.08}50%{opacity:1}}@keyframes nyCap{from{transform:scaleY(0)}to{transform:none}}@keyframes nyGold{from{background-position:130% 0}to{background-position:-130% 0}}' +
        '#ps5-ny-greet{pointer-events:none;text-align:center;white-space:nowrap;line-height:1.15;color:#d9e4ef;font-size:14px}' +
        '#ps5-ny-greet b{display:block;font-size:24px;font-weight:700;color:#ffc94a}' +
        '@supports ((-webkit-background-clip:text) or (background-clip:text)){#ps5-ny-greet b{background:linear-gradient(100deg,#ffc94a 40%,#fffbe8 50%,#ffc94a 60%) 130% 0/250% 100%;-webkit-background-clip:text;background-clip:text;-webkit-text-fill-color:transparent;animation:nyGold 7s linear infinite}}' +
        '#ps5-ny-greet.ny-strip{padding:8px 0 4px}#ps5-ny-greet.ny-strip b{font-size:22px}' +
        '.ny-CARD{position:relative}.ny-CARD::before{content:"";position:absolute;z-index:1;left:9px;right:9px;top:-10px;height:18px;pointer-events:none;background:url(CAP) 0 0/240px 18px repeat-x;transform-origin:50% 80%;' +
        '-webkit-mask-image:linear-gradient(90deg,transparent,#000 16px,#000 calc(100% - 16px),transparent);mask-image:linear-gradient(90deg,transparent,#000 16px,#000 calc(100% - 16px),transparent)}' +
        'body.ps5-ny-grow .ny-CARD::before{animation:nyCap 6s ease-out both}' +
        '@media (prefers-reduced-motion:reduce){#ps5-ny *,#ps5-ny-greet b,.ny-CARD::before{animation:none!important}#ps5-ny .ny-blink{opacity:.8}}';
    /* where the snow lies and what makes room for the lights, per page */
    var WEB = { cards: ['#torrent-list .torrent:not(.compact)', '#ps5-diskbar .ps5-disk'], css: 'body.ps5-ny{box-sizing:border-box;padding-top:PADpx}body.ps5-ny #ps5-nav{top:32px}#ps5-ny-greet.ny-strip{position:absolute;left:0;right:0;top:32px}' };
    var PAGE = { cards: ['main>.card'], css: 'body.ps5-ny{padding-top:32px}body.ps5-ny #quitBtn,body.ps5-ny #bell,body.ps5-ny #saveBar{top:42px}body.ps5-ny #bellPanel{top:86px}@media (max-width:860px){#ps5-ny-greet.ny-strip{padding-top:58px}body.ps5-ny main{padding-top:12px}}' };
    function pageCss(cap, pad) {
        var p = web ? WEB : PAGE, out = CSS;
        out = out.replace('.ny-CARD{', p.cards.join(',') + '{').replace('.ny-CARD::before{content', p.cards.map(function (c) { return c + '::before'; }).join(',') + '{content')
            .replace('body.ps5-ny-grow .ny-CARD::before', p.cards.map(function (c) { return 'body.ps5-ny-grow ' + c + '::before'; }).join(','))
            .replace(',.ny-CARD::before{animation:none', p.cards.map(function (c) { return ',' + c + '::before'; }).join('') + '{animation:none').replace('CAP', cap);
        return out + p.css.replace('PAD', pad);
    }

    function text() {
        var t = T[(window.PS5_I18N && window.PS5_I18N.lang) || document.documentElement.lang] || T.en, d = new Date(), line = '';
        if (d.getMonth() === 11) {
            var s = Math.max(0, Math.floor((new Date(d.getFullYear() + 1, 0, 1) - d) / 1000)), days = Math.floor(s / 86400), two = function (v) { return (v < 10 ? '0' : '') + v; };
            var f = t === T.en ? (days === 1 ? 0 : 2) : days % 10 === 1 && days % 100 !== 11 ? 0 : days % 10 > 1 && days % 10 < 5 && (days % 100 < 10 || days % 100 > 20) ? 1 : 2;
            line = t.left + ': ' + (days ? days + ' ' + t.d[f] + ' ' : '') + two(Math.floor(s / 3600) % 24) + ':' + two(Math.floor(s / 60) % 60) + ':' + two(s % 60);
        }
        var head = d.getMonth() === 11 ? t.soon : t.now;
        if (greet.firstChild.textContent !== head) greet.firstChild.textContent = head;
        greet.lastChild.textContent = line;
    }
    /* the tree stands only where it covers nothing */
    function room() {
        var W = window.innerWidth, H = window.innerHeight, ok;
        if (web) {
            var last = document.querySelector('#torrent-list .torrent:last-child'), low = last ? last.getBoundingClientRect().bottom : 0;
            var insp = document.getElementById('inspector'), done = document.getElementById('ps5-done');
            ok = low < H - 165 && !(insp && insp.offsetParent) && !(done && done.offsetHeight) && W >= 700;
        } else {
            var m = document.querySelector('main'); ok = !!m && W - m.getBoundingClientRect().right >= 130 && H > 420;
        }
        corner.style.opacity = ok ? 1 : 0;
    }
    function tick() { if (document.hidden || !root) return; if (!inSeason(new Date())) { unmount(); return; } text(); room(); }
    function place() { /* the greeting stands in the free part of the toolbar; with no room there it gets a line of its own */
        var bar = web && document.getElementById('mainwin-toolbar'), gap = bar && bar.querySelector('.flexible-space'), pad = STRIP;
        greet.remove(); greet.className = '';
        if (gap) {
            var free = gap.getBoundingClientRect().width;
            gap.parentNode.insertBefore(greet, gap.nextSibling); greet.style.marginRight = '24px';
            if (greet.offsetWidth + 40 > free) { greet.remove(); greet.style.marginRight = ''; gap = null; }
        }
        if (!gap) {
            greet.className = 'ny-strip';
            if (web) { document.body.appendChild(greet); pad += 56; } else { var m = document.querySelector('main'); m.parentNode.insertBefore(greet, m); }
        }
        return pad;
    }
    function layout() {
        if (!root) return;
        strip.textContent = ''; corner.textContent = '';
        var w = document.documentElement.clientWidth, i;
        canvas(w, 46, function (g) { lights(g, w, -1); }, strip);
        for (i = 0; i < 3; i++) canvas(w, 46, function (g) { lights(g, w, i); }, strip, 'ny-blink').style.animationDelay = (-.8 * i) + 's';
        var left = web && w >= 900 ? 232 : 0, cw = w - left, X = cw - 112, H = 148; corner.style.left = left + 'px';
        if (!web) X = cw - 62, H = 128;
        canvas(cw, 200, function (g) { drift(g, cw, 200, true); tree(g, X, 184, H, -1); }, corner);
        for (i = 0; i < 2; i++) canvas(cw, 200, function (g) { tree(g, X, 184, H, i); }, corner, 'ny-blink').style.animationDelay = (-1.2 * i) + 's';
        canvas(cw, 200, function (g) { drift(g, cw, 200, false); }, corner);
        style.textContent = pageCss(layout.cap, STRIP); /* the greeting is measured with its real look */
        var pad = place(); if (pad !== STRIP) style.textContent = pageCss(layout.cap, pad);
        room();
    }
    var again = 0;
    function onResize() { clearTimeout(again); again = setTimeout(layout, 200); }
    function mount() {
        if (root || !document.body || !inSeason(new Date())) return;
        web = !!document.getElementById('mainwin');
        style = document.createElement('style'); document.head.appendChild(style); layout.cap = layout.cap || capTile();
        root = document.createElement('div'); root.id = 'ps5-ny'; root.setAttribute('aria-hidden', 'true');
        [[26, .8, 1.5, 19, .6], [16, 1.5, 2.5, 13, .6], [7, 2.5, 3.6, 9, .6]].forEach(function (l, i) {
            var s = div('ny-sway', root); s.style.animationDuration = (6 + i * 1.7) + 's';
            var f = div('ny-snow', s); f.style.backgroundImage = 'url(' + snowTile(l[0], l[1], l[2]) + ')'; f.style.backgroundSize = TILE + 'px'; f.style.animationDuration = l[3] + 's'; f.style.opacity = l[4];
        });
        corner = div('ny-low', root); strip = div('ny-top', root);
        greet = document.createElement('div'); greet.id = 'ps5-ny-greet'; greet.appendChild(document.createElement('b')); greet.appendChild(document.createElement('span'));
        text(); document.body.appendChild(root); document.body.classList.add('ps5-ny', 'ps5-ny-grow');
        layout();
        setTimeout(function () { document.body.classList.remove('ps5-ny-grow'); }, 6500);
        timer = setInterval(tick, 1000); window.addEventListener('resize', onResize);
    }
    function unmount() {
        if (!root) return;
        clearInterval(timer); clearTimeout(again); window.removeEventListener('resize', onResize);
        root.remove(); style.remove(); greet.remove(); root = null;
        document.body.classList.remove('ps5-ny', 'ps5-ny-grow');
    }
    /* a decoration must never break the page */
    window.PS5NY = { set: function (on) { try { if (on) mount(); else unmount(); } catch (e) { try { unmount(); } catch (e2) { root = null; } } } };
    function start() { if (window.PS5_NY_ON || (window.PS5_CONFIG && window.PS5_CONFIG.newyear)) window.PS5NY.set(true); }
    if (document.readyState === 'loading') document.addEventListener('DOMContentLoaded', start); else start();
})();
