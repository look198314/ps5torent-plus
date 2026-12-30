/* ps5: side menu of the Transmission web interface. Every item drives a control the client already has (filter list, toolbar and
 * overflow-menu buttons) or opens the PS5 settings page; the numbers come from the daemon RPC. */
(function () {
    var sid = '', nav, counts = {};
    var ICON = {
        add: 'M12 5v14M5 12h14',
        all: 'M4 6h16M4 12h16M4 18h16',
        downloading: 'M12 4v11m-5-5 5 5 5-5M5 20h14',
        seeding: 'M12 16V5m-5 5 5-5 5 5M5 20h14',
        active: 'M3 12h4l3 7 4-14 3 7h4',
        remove: 'M6 6l12 12M18 6 6 18',
        trash: 'M4 7h16M10 11v6M14 11v6M6 7l1 13h10l1-13M9 7V4h6v3',
        paused: 'M8 5v14M16 5v14',
        finished: 'M4 12l5 5L20 6',
        stats: 'M4 20h16M7 16v-5M12 16V6M17 16v-8',
        settings: 'M4 7h10m4 0h2M4 17h2m4 0h10M16 4v6M8 14v6',
        ps5: 'M3 7a2 2 0 0 1 2-2h4l2 2h8a2 2 0 0 1 2 2v8a2 2 0 0 1-2 2H5a2 2 0 0 1-2-2z'
    };
    function el(tag, cls, text) { var e = document.createElement(tag); if (cls) e.className = cls; if (text) e.textContent = text; return e; }
    function item(icon, text, action) {
        var b = el('button', 'ps5-nav-item');
        b.type = 'button';
        b.innerHTML = '<svg viewBox="0 0 24 24" aria-hidden="true"><path d="' + ICON[icon] + '"/></svg>';
        b.appendChild(el('span', 'ps5-nav-text', ps5t(text)));
        b.addEventListener('click', function (ev) { ev.stopPropagation(); document.body.classList.remove('ps5-nav-open'); action(); });
        nav.appendChild(b);
        return b;
    }
    function click(sel) { var e = document.querySelector(sel); if (e) e.click(); }
    function fromMenu(action) { /* the dialogs are opened only by the overflow menu: open it, press its button, close it */
        click('#toolbar-overflow');
        click('.overflow-menu [data-action="' + action + '"]');
        if (document.querySelector('.overflow-menu:not(.ps5-out)')) click('#toolbar-overflow'); /* .ps5-out: already closing, a second click would open it again */
    }
    function mirror(b, sel) { /* the menu button is enabled exactly when the client's own button is (something is selected) */
        var src = document.querySelector(sel);
        if (!src) { b.remove(); return; }
        function sync() { b.disabled = src.disabled; }
        new MutationObserver(sync).observe(src, { attributes: true, attributeFilter: ['disabled'] });
        sync();
    }
    function mark() {
        var sel = document.getElementById('filter-mode');
        Object.keys(counts).forEach(function (k) { counts[k].button.classList.toggle('selected', !!sel && sel.value === k); });
    }
    function filter(mode) {
        return function () {
            var sel = document.getElementById('filter-mode');
            sel.value = mode;
            sel.dispatchEvent(new Event('change'));
            mark();
        };
    }
    function rpc(retried, args) {
        var h = { 'Content-Type': 'application/json' };
        if (sid) h['X-Transmission-Session-Id'] = sid;
        var fields = ['id', 'hashString', 'rateDownload', 'rateUpload', 'eta', 'secondsDownloading', 'leftUntilDone', 'peers', 'trackerStats', 'status', 'isFinished', 'peersSendingToUs', 'peersGettingFromUs', 'webseedsSendingToUs'];
        return fetch('../rpc', { method: 'POST', headers: h, body: JSON.stringify({ method: 'torrent-get', arguments: args || { fields: fields } }) }).then(function (r) {
            if (r.status === 409 && !retried) { sid = r.headers.get('X-Transmission-Session-Id') || ''; return rpc(true, args); }
            if (!r.ok) throw new Error('http ' + r.status);
            return r.json();
        });
    }
    var TESTS = {
        all: function () { return true; },
        downloading: function (t) { return t.status === 3 || t.status === 4; },
        seeding: function (t) { return t.status === 5 || t.status === 6; },
        active: function (t) { return t.status === 2 || t.peersSendingToUs > 0 || t.peersGettingFromUs > 0 || t.webseedsSendingToUs > 0; },
        paused: function (t) { return t.status === 0; },
        finished: function (t) { return t.isFinished; }
    };
    function speed(n) {
        if (n >= 1e6) return ps5t('{1} MB/s', [(n / 1e6).toFixed(1)]);
        return ps5t('{1} kB/s', [Math.round(n / 1e3)]);
    }
    function duration(s) {
        var d = Math.floor(s / 86400), h = Math.floor(s / 3600) % 24, m = Math.floor(s / 60) % 60;
        if (d) return ps5t('{1} d {2} h', [d, h]);
        if (h) return ps5t('{1} h {2} min', [h, m]);
        if (m) return ps5t('{1} min {2} s', [m, s % 60]);
        return ps5t('{1} s', [s]);
    }
    /* connected now, and the largest number any tracker reports for the whole swarm (-1: no tracker has said) */
    function swarm(connected, stats, key) {
        var total = Math.max.apply(null, [-1].concat((stats || []).map(function (x) { return x[key]; })));
        return total < 0 ? String(connected) : ps5t('{1} of {2}', [connected, total]);
    }
    function rows(list) {
        var byId = {};
        list.forEach(function (t) { byId[t.id] = t; });
        Array.prototype.forEach.call(document.querySelectorAll('#torrent-list [data-tid]'), function (row) {
            var t = byId[row.getAttribute('data-tid')];
            if (!t) return;
            filesButton(row, t);
            var box = row.querySelector('.ps5-stats');
            if (!box) { box = el('div', 'ps5-stats'); row.appendChild(box); }
            var peers = t.peers || [], seeds = peers.filter(function (p) { return p.progress >= 1; }).length;
            var left = !t.leftUntilDone ? ps5t('Ready') : t.status === 4 && t.eta >= 0 ? duration(t.eta) : '\u2014';
            var parts = [
                '\u2193 ' + speed(t.rateDownload),
                '\u2191 ' + speed(t.rateUpload),
                ps5t('Seeds: {1}', [swarm(seeds, t.trackerStats, 'seederCount')]),
                ps5t('Peers: {1}', [swarm(peers.length - seeds, t.trackerStats, 'leecherCount')]),
                ps5t('Remaining: {1}', [left]),
                ps5t('Download time: {1}', [duration(t.secondsDownloading || 0)])
            ];
            var text = parts.join('\n');
            if (box.getAttribute('data-text') === text) return;
            box.setAttribute('data-text', text);
            box.textContent = '';
            parts.forEach(function (x) { box.appendChild(el('span', '', x)); });
        });
    }
    /* After a download completes: the files of the torrent with their types and sizes, and the folder they are in. */
    var TYPES = [['Video', 'mkv mp4 avi mov m4v ts webm wmv'], ['Audio', 'mp3 flac m4a ogg wav aac'], ['Picture', 'jpg jpeg png gif webp bmp'],
        ['Archive', 'zip rar 7z tar gz xz bz2'], ['Disk image', 'iso img bin'], ['Document', 'txt pdf nfo doc docx srt ass']];
    var PENDING = 'ps5-pending', pending = {};
    try { pending = JSON.parse(localStorage.getItem(PENDING)) || {}; } catch (e) { /* no storage: only what completes while the page is open */ }
    function size(n) {
        if (n >= 1e9) return ps5t('{1} GB', [(n / 1e9).toFixed(2)]);
        if (n >= 1e6) return ps5t('{1} MB', [(n / 1e6).toFixed(1)]);
        return ps5t('{1} kB', [Math.ceil(n / 1e3)]);
    }
    function type(name) {
        var ext = name.slice(name.lastIndexOf('.') + 1).toLowerCase();
        var hit = TYPES.filter(function (t) { return t[1].split(' ').indexOf(ext) >= 0; })[0];
        return ps5t(hit ? hit[0] : 'Other');
    }
    function scan(hash) {
        rpc(false, { ids: [hash], fields: ['name', 'downloadDir', 'files'] }).then(function (r) {
            var t = r.arguments && r.arguments.torrents && r.arguments.torrents[0];
            if (!t) return;
            var box = document.getElementById('ps5-done');
            if (!box) { box = el('div'); box.id = 'ps5-done'; document.body.appendChild(box); }
            var old = box.querySelector('[data-hash="' + hash + '"]');
            if (old) old.remove();
            var card = el('section'), list = el('ul'), close = el('button', '', ps5t('Close'));
            card.setAttribute('data-hash', hash);
            card.appendChild(el('strong', '', ps5t('Download complete: {1}', [t.name])));
            card.appendChild(el('div', '', ps5t('Folder: {1}', [t.downloadDir])));
            /* files that were not selected for download are not listed */
            t.files.filter(function (f) { return f.bytesCompleted >= f.length; }).forEach(function (f) {
                list.appendChild(el('li', '', f.name + ' \u2014 ' + type(f.name) + ', ' + size(f.length)));
            });
            close.type = 'button';
            close.addEventListener('click', function (ev) { ev.stopPropagation(); card.remove(); });
            card.appendChild(list); card.appendChild(close); box.appendChild(card);
        }).catch(function () { pending[hash] = 1; /* try again at the next poll */ });
    }
    /* "Turn the console off when done": the auto-sleep of the manager (port 9092) with the power off action. */
    var power, powerArmed = false;
    function manager(path, body) {
        var o = body ? { method: 'POST', headers: { 'Content-Type': 'application/json' }, body: JSON.stringify(body) } : {};
        return fetch('http://' + location.hostname + ':9092' + path, o).then(function (r) { return r.json(); });
    }
    function powerState() {
        manager('/api/state').then(function (s) {
            powerArmed = !!(s.autosleep && s.autosleep.armed && s.config && s.config.autosleep_action === 'poweroff');
            power.checked = powerArmed;
            power.disabled = false;
        }).catch(function () { power.disabled = true; });
    }
    function powerChange() {
        var on = power.checked;
        power.disabled = true;
        if (on && !window.confirm(ps5t('The console will be turned off when all downloads finish, or after 24 hours at the latest. Other games and apps will not be closed properly: save your data first. Continue?'))) {
            power.checked = false;
            power.disabled = false;
            return;
        }
        var done = on
            ? manager('/api/config', { autosleep_action: 'poweroff', keep_awake: 'yes' }).then(function (r) {
                if (!r.ok) throw new Error((r.errors || []).join(' '));
                return manager('/api/autosleep', { action: 'arm', timeout_minutes: '1440' });
            })
            : manager('/api/autosleep', { action: 'disarm' });
        done.then(function (r) { if (!r.ok) window.alert(r.message); })
            .catch(function (e) { window.alert(e.message); })
            .then(powerState);
    }
    function powerItem() {
        var label = el('label', 'ps5-nav-item ps5-power');
        power = el('input'); power.type = 'checkbox'; power.disabled = true;
        power.addEventListener('change', powerChange);
        label.addEventListener('click', function (ev) { ev.stopPropagation(); });
        label.appendChild(power);
        label.appendChild(el('span', 'ps5-nav-text', ps5t('Turn off when done')));
        nav.appendChild(label);
    }
    function filesButton(row, t) {
        var b = row.querySelector('.ps5-files-btn');
        if (t.leftUntilDone > 0 || (t.status !== 0 && t.status !== 5 && t.status !== 6)) { if (b) b.remove(); return; }
        if (b) return;
        b = el('button', 'ps5-files-btn', ps5t('Show files'));
        b.type = 'button';
        b.addEventListener('click', function (ev) { ev.stopPropagation(); scan(t.hashString); });
        b.addEventListener('dblclick', function (ev) { ev.stopPropagation(); });
        row.appendChild(b);
    }
    function completed(list) {
        var changed = false;
        list.forEach(function (t) {
            var h = t.hashString;
            /* a magnet link without its metadata yet also has nothing left to download: progress tells them apart */
            if (t.leftUntilDone > 0) { if (!pending[h]) { pending[h] = 1; changed = true; } }
            else if (pending[h] && (t.status === 5 || t.status === 6 || t.status === 0)) { delete pending[h]; changed = true; scan(h); }
        });
        if (changed) { try { localStorage.setItem(PENDING, JSON.stringify(pending)); } catch (e) { /* see above */ } }
    }
    function update() {
        rpc().then(function (r) {
            var list = (r.arguments && r.arguments.torrents) || [];
            rows(list);
            completed(list);
            Object.keys(counts).forEach(function (k) { counts[k].badge.textContent = list.filter(TESTS[k]).length; });
        }).catch(function () { /* the daemon does not answer: the numbers stay as they were */ });
        mark();
    }
    function openFile() { /* the Add dialog, then its button that lists the .torrent files on the disks of the console */
        click('#toolbar-open');
        var tries = 0, timer = setInterval(function () {
            var b = document.getElementById('ps5-file-btn') || (/PlayStation/i.test(navigator.userAgent) ? null : document.querySelector('input[type="file"]'));
            if (b) b.click();
            if (b || ++tries > 20) clearInterval(timer);
        }, 100);
    }
    /* The person's own links to tracker sites. Kept in this browser only; the list starts empty. */
    function sites() {
        var KEY = 'ps5-tracker-sites', saved = [];
        try { saved = JSON.parse(localStorage.getItem(KEY)) || []; } catch (e) { /* no storage: the list lives until reload */ }
        var list = el('div'), form = el('form', 'ps5-site-form'), name = el('input'), url = el('input'), save = el('button', '', ps5t('Save'));
        nav.appendChild(el('div', 'ps5-nav-title ps5-nav-subtitle', ps5t('Tracker sites')));
        nav.appendChild(list);
        function store() { try { localStorage.setItem(KEY, JSON.stringify(saved)); } catch (e) { /* see above */ } render(); }
        function render() {
            list.textContent = '';
            saved.forEach(function (s, i) {
                var row = el('div', 'ps5-site'), a = el('a', 'ps5-nav-item', s.name), x = el('button', 'ps5-site-remove', '\u00d7');
                a.href = s.url; a.rel = 'noreferrer';
                x.type = 'button'; x.setAttribute('aria-label', ps5t('Delete'));
                x.addEventListener('click', function (ev) { ev.stopPropagation(); saved.splice(i, 1); store(); });
                row.appendChild(a); row.appendChild(x); list.appendChild(row);
            });
        }
        name.placeholder = ps5t('Name'); url.placeholder = ps5t('Site address'); save.type = 'submit';
        form.hidden = true; form.appendChild(name); form.appendChild(url); form.appendChild(save);
        /* typing here must not fire the client's keyboard shortcuts */
        ['keydown', 'keyup', 'click'].forEach(function (t) { form.addEventListener(t, function (ev) { ev.stopPropagation(); }); });
        form.addEventListener('submit', function (ev) {
            ev.preventDefault();
            var u = url.value.trim();
            if (!u) return;
            if (!/^[a-z][a-z0-9+.-]*:\/\//i.test(u)) u = 'https://' + u;
            if (!/^https?:\/\//i.test(u)) return;
            saved.push({ name: name.value.trim() || u.replace(/^https?:\/\//i, '').split('/')[0], url: u });
            name.value = url.value = ''; form.hidden = true; store();
        });
        item('add', 'Add a site', function () { form.hidden = !form.hidden; if (!form.hidden) { document.body.classList.add('ps5-nav-open'); url.focus(); } });
        nav.appendChild(form);
        render();
    }
    function start() {
        var sel = document.getElementById('filter-mode');
        if (!document.getElementById('mainwin')) return;
        nav = el('nav'); nav.id = 'ps5-nav';
        nav.appendChild(el('div', 'ps5-nav-title', 'ps5torent+'));
        item('add', 'Add torrent', function () { click('#toolbar-open'); });
        item('ps5', 'Open .torrent file', openFile);
        [['all', 'All torrents'], ['downloading', 'Downloading'], ['seeding', 'Seeding'], ['active', 'Active'], ['paused', 'Paused'], ['finished', 'Finished']].forEach(function (f) {
            var b = item(f[0], f[1], filter(f[0])), badge = el('span', 'ps5-nav-count');
            b.appendChild(badge);
            counts[f[0]] = { button: b, badge: badge };
        });
        nav.appendChild(el('div', 'ps5-nav-sep'));
        mirror(item('remove', 'Remove torrent only', function () { click('#toolbar-delete'); }), '#toolbar-delete');
        var trash = item('trash', 'Remove torrent and files', function () { click('#ps5-trash'); });
        trash.classList.add('danger');
        mirror(trash, '#ps5-trash');
        nav.appendChild(el('div', 'ps5-nav-sep'));
        powerItem();
        item('ps5', 'File manager', function () { location.href = 'http://' + location.hostname + ':9092/files?web=' + (location.port || '80'); });
        item('active', 'Speed test', function () { location.href = 'http://' + location.hostname + ':9092/speed?web=' + (location.port || '80'); });
        item('stats', 'Statistics', function () { fromMenu('show-statistics-dialog'); });
        item('settings', 'Preferences', function () { fromMenu('show-preferences-dialog'); });
        item('ps5', 'PS5 settings', function () { location.href = 'http://' + location.hostname + ':9092/'; });
        nav.appendChild(el('div', 'ps5-nav-sign', 'look198314'));
        nav.appendChild(el('div', 'ps5-nav-sep'));
        sites();
        var burger = el('button'); burger.id = 'ps5-burger'; burger.type = 'button'; burger.textContent = '\u2630';
        burger.setAttribute('aria-label', ps5t('Menu'));
        burger.addEventListener('click', function (ev) { ev.stopPropagation(); document.body.classList.toggle('ps5-nav-open'); });
        document.body.appendChild(nav);
        document.body.appendChild(burger);
        document.body.classList.add('ps5-has-nav');
        if (sel) sel.addEventListener('change', mark);
        powerState();
        setInterval(powerState, 10000);
        update();
        setInterval(update, 2000);
    }
    if (document.readyState === 'loading') document.addEventListener('DOMContentLoaded', start); else start();
})();
