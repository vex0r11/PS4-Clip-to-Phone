#ifndef WEB_UI_H
#define WEB_UI_H

const char* HTML_INDEX = R"rawliteral(
<!DOCTYPE html>
<html lang="sq">
<head>
    <meta charset="UTF-8">
    <meta name="viewport" content="width=device-width, initial-scale=1.0">
    <title>PS4 Clip-to-Phone</title>
    <style>
        body { font-family: -apple-system, sans-serif; background: #0b0f19; color: #f8fafc; margin: 0; padding: 20px; text-align: center; }
        .header { background: linear-gradient(135deg, #1d4ed8, #3b82f6); padding: 20px; border-radius: 16px; margin-bottom: 20px; box-shadow: 0 4px 15px rgba(59,130,246,0.3); }
        h1 { margin: 0; font-size: 22px; }
        p { color: #cbd5e1; font-size: 14px; }
        .card { background: #1e293b; border-radius: 12px; padding: 15px; margin: 12px auto; max-width: 450px; display: flex; justify-content: space-between; align-items: center; border: 1px solid #334155; }
        .name { font-weight: 600; font-size: 14px; text-align: left; word-break: break-all; max-width: 65%; }
        .btn { background: #22c55e; color: #052e16; padding: 10px 16px; text-decoration: none; border-radius: 8px; font-weight: bold; font-size: 13px; }
    </style>
</head>
<body>
    <div class="header">
        <h1>🎮 PS4 Clip-to-Phone</h1>
        <p>Videot dhe fotot e tua nga PS4 janë gati për shkarkim</p>
    </div>
    <div id="list">{{FILE_LIST}}</div>
</body>
</html>
)rawliteral";

#endif
