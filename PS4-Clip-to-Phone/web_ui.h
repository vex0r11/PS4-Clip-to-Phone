 #ifndef WEB_UI_H
#define WEB_UI_H

const char* HTML_INDEX = R"rawliteral(
<!DOCTYPE html>
<html lang="en">
<head>
    <meta charset="UTF-8">
    <meta name="viewport" content="width=device-width, initial-scale=1.0">
    <title>PS4-Clip-to-Phone</title>
    <style>
        body { font-family: -apple-system, BlinkMacSystemFont, sans-serif; background: #090d16; color: #f8fafc; margin: 0; padding: 20px; text-align: center; }
        .header { background: linear-gradient(135deg, #1d4ed8, #0ea5e9); padding: 22px; border-radius: 16px; margin: 0 auto 20px; max-width: 480px; box-shadow: 0 4px 20px rgba(14,165,233,0.3); }
        h1 { margin: 0; font-size: 24px; letter-spacing: 0.5px; }
        p { color: #e2e8f0; font-size: 14px; margin-top: 6px; }
        .badge { display: inline-block; background: #22c55e; color: #052e16; font-weight: bold; padding: 4px 12px; border-radius: 99px; font-size: 12px; margin-top: 8px; }
        .search { width: 100%; max-width: 480px; padding: 12px 15px; margin-bottom: 15px; border-radius: 10px; border: 1px solid #334155; background: #1e293b; color: #fff; font-size: 14px; box-sizing: border-box; }
        .card { background: #1e293b; border-radius: 12px; padding: 15px; margin: 12px auto; max-width: 480px; display: flex; justify-content: space-between; align-items: center; border: 1px solid #334155; }
        .info { text-align: left; max-width: 68%; }
        .name { font-weight: 600; font-size: 14px; word-break: break-all; color: #f1f5f9; }
        .path { font-size: 11px; color: #94a3b8; margin-top: 4px; }
        .btn { background: #22c55e; color: #052e16; padding: 10px 18px; text-decoration: none; border-radius: 8px; font-weight: bold; font-size: 13px; }
        .btn:active { background: #16a34a; }
    </style>
</head>
<body>
    <div class="header">
        <h1>🎮 PS4-Clip-to-Phone</h1>
        <p>Wireless Media & Clip Transfer for Jailbroken PS4</p>
        <span class="badge">● CONNECTED TO PS4</span>
    </div>
    <input type="text" class="search" id="searchBox" onkeyup="filterList()" placeholder="Search clips or screenshots...">
    <div id="list">{{FILE_LIST}}</div>
    <script>
        function filterList() {
            let q = document.getElementById('searchBox').value.toLowerCase();
            let cards = document.getElementsByClassName('card');
            for (let c of cards) {
                c.style.display = c.innerText.toLowerCase().includes(q) ? 'flex' : 'none';
            }
        }
    </script>
</body>
</html>
)rawliteral";

#endif
