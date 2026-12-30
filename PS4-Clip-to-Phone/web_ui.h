#ifndef WEB_UI_H
#define WEB_UI_H

const char* HTML_INDEX = R"rawliteral(
<!DOCTYPE html>
<html lang="en">
<head>
    <meta charset="UTF-8">
    <meta name="viewport" content="width=device-width, initial-scale=1.0">
    <title>PS4-Clip-to-Phone v1.2.0</title>
    <style>
        body { font-family: -apple-system, BlinkMacSystemFont, sans-serif; background: #090d16; color: #f8fafc; margin: 0; padding: 16px; text-align: center; }
        .header { background: linear-gradient(135deg, #1d4ed8, #0ea5e9); padding: 20px; border-radius: 16px; margin: 0 auto 16px; max-width: 520px; box-shadow: 0 4px 20px rgba(14,165,233,0.3); }
        h1 { margin: 0; font-size: 22px; }
        p { color: #e2e8f0; font-size: 13px; margin: 5px 0 0; }
        .badge { display: inline-block; background: #22c55e; color: #052e16; font-weight: bold; padding: 4px 12px; border-radius: 99px; font-size: 11px; margin-top: 8px; }
        .update-bar { display: none; background: #16a34a; color: #fff; padding: 14px; border-radius: 12px; margin: 0 auto 14px; max-width: 520px; font-weight: bold; font-size: 14px; cursor: pointer; }
        .controls { max-width: 520px; margin: 0 auto 14px; }
        .search { width: 100%; padding: 12px 14px; border-radius: 10px; border: 1px solid #334155; background: #1e293b; color: #fff; font-size: 14px; box-sizing: border-box; margin-bottom: 10px; }
        .tabs { display: flex; gap: 8px; justify-content: center; }
        .tab { flex: 1; padding: 9px; border-radius: 8px; border: 1px solid #334155; background: #1e293b; color: #cbd5e1; font-weight: 600; font-size: 13px; cursor: pointer; }
        .tab.active { background: #0ea5e9; color: #090d16; border-color: #0ea5e9; }
        .card { background: #1e293b; border-radius: 14px; padding: 14px; margin: 12px auto; max-width: 520px; border: 1px solid #334155; text-align: left; }
        .top-row { display: flex; justify-content: space-between; align-items: center; gap: 10px; }
        .info { max-width: 62%; }
        .name { font-weight: 600; font-size: 14px; word-break: break-all; color: #f1f5f9; }
        .meta { font-size: 11px; color: #38bdf8; margin-top: 4px; font-weight: 500; }
        .actions { display: flex; gap: 6px; }
        .btn { background: #22c55e; color: #052e16; padding: 9px 14px; text-decoration: none; border-radius: 8px; font-weight: bold; font-size: 12px; border: none; cursor: pointer; }
        .btn-prev { background: #334155; color: #f8fafc; }
        .preview-box { margin-top: 12px; display: none; border-radius: 10px; overflow: hidden; background: #000; }
        video, img { width: 100%; max-height: 280px; display: block; object-fit: contain; }
    .star-btn { cursor: pointer; font-size: 18px; color: #facc15; margin-right: 4px; }
        .btn-ren { background: #6366f1; color: #fff; }
        .btn-del { background: #ef4444; color: #fff; }
        .actions { flex-wrap: wrap; justify-content: flex-end; }
    
        body.light { background: #f1f5f9; color: #0f172a; }
        body.light .card { background: #ffffff; border-color: #cbd5e1; }
        body.light .name { color: #0f172a; }
        body.light .tab, body.light .sort-sel { background: #e2e8f0; color: #1e293b; border-color: #cbd5e1; }
        body.light .tab.active { background: #0284c7; color: #fff; }
        body.light input[type="text"] { background: #fff; color: #0f172a; border-color: #cbd5e1; }
        .top-tools { display: flex; justify-content: center; gap: 8px; margin-top: 10px; }
        .theme-btn, .sort-sel { background: rgba(15,23,42,0.55); color: #fff; border: 1px solid rgba(255,255,255,0.25); padding: 6px 12px; border-radius: 99px; font-size: 12px; font-weight: bold; cursor: pointer; }
    
        .stats-bar { font-size: 12px; color: #cbd5e1; margin-top: 8px; font-weight: bold; }
        body.light .stats-bar { color: #334155; }
        .batch-bar { display: none; position: fixed; bottom: 16px; left: 50%; transform: translateX(-50%); background: #0f172a; border: 1px solid #38bdf8; padding: 10px 18px; border-radius: 99px; gap: 12px; align-items: center; z-index: 999; box-shadow: 0 10px 25px rgba(0,0,0,0.5); }
        .sel-chk { width: 18px; height: 18px; margin-right: 8px; accent-color: #38bdf8; cursor: pointer; vertical-align: middle; }
        .up-btn { background: #10b981; color: #052e16; border: none; padding: 6px 14px; border-radius: 99px; font-size: 12px; font-weight: bold; cursor: pointer; }
    .btn-shr { background: #0ea5e9; color: #fff; }
    
        .lb-modal { display: none; position: fixed; inset: 0; background: rgba(0,0,0,0.95); z-index: 9999; flex-direction: column; justify-content: center; align-items: center; padding: 16px; }
        .lb-modal img, .lb-modal video { max-width: 100%; max-height: 82vh; border-radius: 12px; box-shadow: 0 10px 30px rgba(0,0,0,0.8); }
        .lb-close { position: absolute; top: 18px; right: 20px; background: #ef4444; color: #fff; border: none; padding: 10px 18px; border-radius: 99px; font-weight: bold; font-size: 14px; cursor: pointer; }
    
        .lb-modal { display: none; position: fixed; inset: 0; background: rgba(0,0,0,0.95); z-index: 9999; flex-direction: column; justify-content: center; align-items: center; padding: 16px; }
        .lb-modal img, .lb-modal video { max-width: 100%; max-height: 82vh; border-radius: 12px; box-shadow: 0 10px 30px rgba(0,0,0,0.8); }
        .lb-close { position: absolute; top: 18px; right: 20px; background: #ef4444; color: #fff; border: none; padding: 10px 18px; border-radius: 99px; font-weight: bold; font-size: 14px; cursor: pointer; }
    </style>
</head>
<body>
    <div id="updateBanner" class="update-bar" onclick="startAutoUpdate()"></div>
    <div class="header">
        <h1>🎮 PS4-Clip-to-Phone <small>v1.2.0</small></h1>
        <p>By vex0r11 • Universal PS4 Wireless Media Hub</p>
        <span class="badge">● {{COUNT}} FILES READY</span>
    <div class="stats-bar" id="statsBar">Calculating media...</div>
        <div class="top-tools">
            <button class="theme-btn" id="themeBtn" onclick="toggleTheme()">☀️ Light Mode</button>
            <select class="sort-sel" onchange="sortCards(this.value)">
                <option value="newest">Sort: Newest</option>
                <option value="oldest">Sort: Oldest</option>
                <option value="largest">Sort: Largest (MB)</option>
                <option value="smallest">Sort: Smallest (MB)</option>
            </select>
        </div>
    </div>
    <div class="controls">
        <input type="text" class="search" id="searchBox" onkeyup="applyFilter()" placeholder="Search clips or screenshots...">
        <div class="tabs">
            <button class="tab active" onclick="setType('all', this)">All</button><button class='tab' onclick="filterFav(this)">★ Favorites</button>
            <button class="tab" onclick="setType('video', this)">🎬 Videos</button>
            <button class="tab" onclick="setType('photo', this)">📸 Photos</button>
        </div>
    </div>
    <div id="list">{{FILE_LIST}}</div>
    <script>
        const CURRENT_VER = "v1.2.0";
        let latestPkgUrl = "", latestTag = "";

        fetch("https://github.com")
            .then(r => r.json())
            .then(data => {
                if (data.tag_name && data.tag_name !== CURRENT_VER && data.assets && data.assets.length > 0) {
                    latestTag = data.tag_name;
                    latestPkgUrl = data.assets[0].browser_download_url;
                    let banner = document.getElementById("updateBanner");
                    banner.style.display = "block";
                    banner.innerText = "🚀 Update Available (" + latestTag + ") — Tap to Auto-Install on PS4";
                }
            }).catch(() => {});

        async function startAutoUpdate() {
            if (!latestPkgUrl) return;
            let banner = document.getElementById("updateBanner");
            banner.innerText = "⏳ Downloading " + latestTag + "...";
            try {
                let res = await fetch(latestPkgUrl);
                let blob = await res.blob();
                banner.innerText = "📲 Installing on PS4...";
                let up = await fetch("/auto_update", { method: "POST", body: blob });
                banner.innerText = "✅ " + await up.text();
            } catch (e) {
                window.location.href = latestPkgUrl;
            }
        }

        let currentType = 'all';
        function setType(type, el) {
            currentType = type;
            document.querySelectorAll('.tab').forEach(t => t.classList.remove('active'));
            el.classList.add('active');
            applyFilter();
        }
        function applyFilter() {
            let q = document.getElementById('searchBox').value.toLowerCase();
            document.querySelectorAll('.card').forEach(c => {
                let matchText = c.innerText.toLowerCase().includes(q);
                let matchType = (currentType === 'all') || (c.dataset.type === currentType);
                c.style.display = (matchText && matchType) ? 'block' : 'none';
            });
        }
        function togglePreview(id, isVideo) {
            let box = document.getElementById('prev-' + id);
            if (box.style.display === 'block') {
                box.style.display = 'none';
                box.innerHTML = '';
            } else {
                document.querySelectorAll('.preview-box').forEach(b => { b.style.display = 'none'; b.innerHTML = ''; });
                box.style.display = 'block';
                let url = '/stream?id=' + id;
                box.innerHTML = isVideo
                    ? '<video controls playsinline preload="metadata" src="' + url + '"></video>'
                    : '<img src="' + url + '" />';
            }
        }
    
        function getFavs() { try { return JSON.parse(localStorage.getItem('ps4_favs') || '[]'); } catch(e) { return []; } }
        function toggleFav(fn, el) {
            let favs = getFavs();
            if (favs.includes(fn)) { favs = favs.filter(x => x !== fn); el.innerText = '☆'; }
            else { favs.push(fn); el.innerText = '★'; }
            localStorage.setItem('ps4_favs', JSON.stringify(favs));
        }
        function filterFav(btn) {
            document.querySelectorAll('.tab').forEach(t => t.classList.remove('active'));
            if (btn) btn.classList.add('active');
            let favs = getFavs();
            document.querySelectorAll('.card').forEach(c => {
                let fn = c.getAttribute('data-fn');
                c.style.display = (fn && favs.includes(fn)) ? 'block' : 'none';
            });
        }
        function renameItem(id, oldName) {
            let clean = oldName.replace(/\.[^/.]+$/, "");
            let next = prompt("Enter new name for " + oldName + ":", clean);
            if (!next || next.trim() === "" || next === clean) return;
            fetch('/rename?id=' + id + '&name=' + encodeURIComponent(next.trim())).then(r => r.text()).then(() => location.reload());
        }
        function deleteItem(id, fn) {
            if (!confirm("Delete " + fn + " from PS4 permanently?")) return;
            fetch('/delete?id=' + id).then(r => r.text()).then(() => location.reload());
        }
        window.addEventListener('DOMContentLoaded', () => {
            let favs = getFavs();
            document.querySelectorAll('.card').forEach(c => {
                let fn = c.getAttribute('data-fn');
                if (fn && favs.includes(fn)) {
                    let s = c.querySelector('.star-btn');
                    if (s) s.innerText = '★';
                }
            });
        });
    
        function toggleTheme() {
            document.body.classList.toggle('light');
            let isLight = document.body.classList.contains('light');
            localStorage.setItem('ps4_theme', isLight ? 'light' : 'dark');
            document.getElementById('themeBtn').innerText = isLight ? '🌙 Dark Mode' : '☀️ Light Mode';
        }
        function sortCards(mode) {
            let box = document.querySelector('.card')?.parentElement;
            if (!box) return;
            let cards = Array.from(document.querySelectorAll('.card'));
            cards.sort((a, b) => {
                let ia = parseInt(a.getAttribute('data-idx') || '0');
                let ib = parseInt(b.getAttribute('data-idx') || '0');
                let sa = parseFloat(a.getAttribute('data-size') || '0');
                let sb = parseFloat(b.getAttribute('data-size') || '0');
                if (mode === 'newest') return ia - ib;
                if (mode === 'oldest') return ib - ia;
                if (mode === 'largest') return sb - sa;
                if (mode === 'smallest') return sa - sb;
                return 0;
            });
            cards.forEach(c => box.appendChild(c));
        }
        if (localStorage.getItem('ps4_theme') === 'light') {
            document.body.classList.add('light');
            setTimeout(() => { let b = document.getElementById('themeBtn'); if (b) b.innerText = '🌙 Dark Mode'; }, 50);
        }
    
        
        
        function openFull(id, fn, isVid) {
            let m = document.getElementById('lbModal');
            let c = document.getElementById('lbContent');
            if (isVid) {
                c.innerHTML = `<video src="/stream?id=${id}" controls autoplay playsinline></video>`;
            } else {
                c.innerHTML = `<img src="/download?id=${id}" alt="${fn}">`;
            }
            m.style.display = 'flex';
        }
        function closeFull() {
            let m = document.getElementById('lbModal');
            document.getElementById('lbContent').innerHTML = '';
            m.style.display = 'none';
        }

        
        function openFull(id, fn, isVid) {
            let m = document.getElementById('lbModal');
            let c = document.getElementById('lbContent');
            if (isVid) {
                c.innerHTML = `<video src="/stream?id=${id}" controls autoplay playsinline></video>`;
            } else {
                c.innerHTML = `<img src="/download?id=${id}" alt="${fn}">`;
            }
            m.style.display = 'flex';
        }
        function closeFull() {
            let m = document.getElementById('lbModal');
            document.getElementById('lbContent').innerHTML = '';
            m.style.display = 'none';
        }

        async function shareItem(id, fn, isVid) {
            let btn = event.target;
            let orig = btn.innerText;
            btn.innerText = '⏳...';
            try {
                let res = await fetch('/download?id=' + id);
                let blob = await res.blob();
                let mime = isVid ? 'video/mp4' : 'image/jpeg';
                let file = new File([blob], fn, { type: mime });
                if (navigator.canShare && navigator.canShare({ files: [file] })) {
                    await navigator.share({ files: [file], title: fn });
                } else {
                    let a = document.createElement('a');
                    a.href = URL.createObjectURL(blob);
                    a.download = fn;
                    a.click();
                }
            } catch (e) {}
            btn.innerText = orig;
        }

        function updateStats() {
            let cards = document.querySelectorAll('.card[data-idx]');
            let vids = 0, pics = 0, totalMB = 0;
            cards.forEach(c => {
                if (c.getAttribute('data-type') === 'video') vids++; else pics++;
                totalMB += parseFloat(c.getAttribute('data-size') || '0');
            });
            let totalStr = totalMB >= 1024 ? (totalMB / 1024).toFixed(2) + ' GB' : totalMB.toFixed(1) + ' MB';
            let sb = document.getElementById('statsBar');
            if (sb) sb.innerText = `🎬 ${vids} Videos  •  📸 ${pics} Photos  •  💾 ${totalStr} Total`;
        }
        function uploadToPS4(input) {
            if (!input.files || !input.files[0]) return;
            let file = input.files[0];
            let btn = document.querySelector('.up-btn');
            btn.innerText = '⏳ Optimizing JPEG...';

            let img = new Image();
            let objUrl = URL.createObjectURL(file);
            img.onload = function() {
                let maxW = 1920, maxH = 1080;
                let w = img.width, h = img.height;
                if (w > maxW || h > maxH) {
                    let ratio = Math.min(maxW / w, maxH / h);
                    w = Math.round(w * ratio);
                    h = Math.round(h * ratio);
                }
                let canvas = document.createElement('canvas');
                canvas.width = w;
                canvas.height = h;
                let ctx = canvas.getContext('2d');
                ctx.fillStyle = '#000000';
                ctx.fillRect(0, 0, w, h);
                ctx.drawImage(img, 0, 0, w, h);
                URL.revokeObjectURL(objUrl);

                canvas.toBlob(function(blob) {
                    btn.innerText = '⏳ Uploading...';
                    let cleanName = file.name.replace(/\.[^/.]+$/, "") + ".jpg";
                    fetch('/upload', {
                        method: 'POST',
                        headers: { 'X-Filename': cleanName },
                        body: blob
                    }).then(r => r.text()).then(msg => {
                        alert(msg + '\nNow open PS4 Settings -> Themes -> Select Theme -> Custom -> USB Storage Device!');
                        location.reload();
                    }).catch(() => {
                        alert('Upload failed');
                        btn.innerText = '📤 Upload Photo to PS4';
                    });
                }, 'image/jpeg', 0.92);
            };
            img.onerror = function() {
                URL.revokeObjectURL(objUrl);
                alert('Could not decode image format on phone');
                btn.innerText = '📤 Upload Photo to PS4';
            };
            img.src = objUrl;
        }
        function updateBatchBar() {
            let chks = document.querySelectorAll('.sel-chk:checked');
            let bar = document.getElementById('batchBar');
            if (chks.length > 0) {
                bar.style.display = 'flex';
                document.getElementById('selCount').innerText = chks.length + ' selected';
            } else {
                bar.style.display = 'none';
            }
        }
        function clearSelection() {
            document.querySelectorAll('.sel-chk:checked').forEach(c => c.checked = false);
            updateBatchBar();
        }
        async function downloadSelected() {
            let chks = Array.from(document.querySelectorAll('.sel-chk:checked'));
            for (let c of chks) {
                let id = c.value;
                let a = document.createElement('a');
                a.href = '/download?id=' + id;
                a.download = '';
                document.body.appendChild(a);
                a.click();
                document.body.removeChild(a);
                await new Promise(r => setTimeout(r, 900));
            }
            clearSelection();
        }
        window.addEventListener('DOMContentLoaded', () => {
            document.querySelectorAll('.card[data-idx]').forEach(c => {
                let id = c.getAttribute('data-idx');
                let info = c.querySelector('.name');
                if (info) {
                    let cb = document.createElement('input');
                    cb.type = 'checkbox';
                    cb.className = 'sel-chk';
                    cb.value = id;
                    cb.onchange = updateBatchBar;
                    info.prepend(cb);
                }
            });
            updateStats();
        });
    </script>
<div class="batch-bar" id="batchBar">
        <span id="selCount" style="color:#fff;font-size:13px;font-weight:bold;">0 selected</span>
        <button class="btn" onclick="downloadSelected()">⬇️ Download Selected</button>
        <button class="btn btn-del" onclick="clearSelection()">✕</button>
    </div>
<div class="lb-modal" id="lbModal">
        <button class="lb-close" onclick="closeFull()">✕ Close</button>
        <div id="lbContent"></div>
    </div>
<div class="lb-modal" id="lbModal">
        <button class="lb-close" onclick="closeFull()">✕ Close</button>
        <div id="lbContent"></div>
    </div>
</body>
</html>
)rawliteral";

#endif
 
