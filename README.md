 🎮 PS4-Clip-to-Phone

Created by vex0r11
PS4-Clip-to-Phone is a lightweight, open-source PS4 homebrew application that allows you to transfer your gameplay video clips (.mp4) and screenshots (.jpg/.png) directly from a jailbroken PlayStation 4 to your iPhone or Android smartphone over local Wi-Fi — no PSN account, no USB drive, and no PC required.

✨ Features

• Automatic IP Detection: Automatically detects your PS4's local network IP address (Wi-Fi or LAN) using sceNetCtl.
• Instant TV QR Code: Generates a high-contrast QR Code directly on your TV screen (http://<PS4-IP>:8080). Simply point your phone's camera at the TV to open the transfer page in Safari or Chrome.
• Fast Local Transfer: Hosts a built-in HTTP server directly on the PS4 to stream and download full-resolution clips and screenshots at local Wi-Fi speeds.
• Clean Mobile Web UI: Browse, search, and select individual video clips or screenshots to save straight to your phone's gallery.
• 100% Offline & Plug-and-Play: Works on any jailbroken PS4 firmware (e.g., 9.00, 11.00+) with GoldHEN.

🛠️ How It Works

1. Sandbox Escape (libjbc): Upon launch, the app safely escapes the PS4 application sandbox to gain read access to the system's media directories (/user/av_contents/photo and /user/av_contents/video) as well as connected USB drives (/mnt/usb0).
2. Network Discovery & QR Generation: It queries the PS4 network interface for its local IP address, builds the local server URL (http://<PS4-IP>:8080), and renders an ISO-standard QR Code on screen using SDL2.
3. Embedded HTTP File Server: A background thread runs a lightweight C++ socket server on port 8080 that dynamically scans your media folders, serves a responsive web interface to your phone, and streams selected .mp4 / .jpg / .png files directly to your mobile browser.

📥 Installation & Usage

1. Download the latest PS4-Clip-to-Phone.pkg from the Releases section.
2. Copy the .pkg file to the root of a USB drive (exFAT/FAT32) or send it via Remote Package Installer.
3. Enable GoldHEN on your PS4, go to GoldHEN -> Package Installer, and install PS4-Clip-to-Phone.pkg.
4. Make sure your PS4 and smartphone are connected to the same Wi-Fi network.
5. Launch PS4-Clip-to-Phone from the PS4 home screen.
6. Point your smartphone camera at the QR Code displayed on your TV screen and tap the link to open it in Safari or Chrome.
7. Tap Download next to any clip or screenshot to save it directly to your phone!

🧰 Built With

• OpenOrbis PS4 Toolchain (C++ / LLVM)
• SDL2 (On-screen rendering)
• ps4-libjbc (Sandbox escape & filesystem access)
• Nayuki QR Code Generator (Offline QR rendering)

 ## 👤 Author & Community

* **vex0r11** — [GitHub Profile](https://github.com)
* **Discord Server:** Join our [Discord Community](https://discord.gg/YSTtA4YYv) for support, updates, and upcoming PS4 homebrew projects!


⚠️ Disclaimer

This software is intended for personal and educational use on jailbroken PlayStation 4 consoles running custom firmware/payloads such as GoldHEN.
