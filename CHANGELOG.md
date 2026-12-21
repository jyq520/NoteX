# Changelog

## 1.0.0 (2026-12-21) — 正式版第一版
- 全自绘界面（UpdateLayeredWindow 32 位位图）：透明背景 alpha=2（几乎全透明、不穿透）＋「深色」模式
- 文字用 RichEdit 后端 + EM_FORMATRANGE 按控件自身客户区尺寸渲染（换行/坐标完全对齐）
- 蓝色选区高亮、光标、B/I/U、颜色、字号、字体；拖标题栏移动；拖右下角按整行对齐缩放
- 全局热键（默认 ALT+N，读取/实时同步 Nexus InputBinds.json）
- 文字输入/粘贴前会校正不可见光标到文本末尾
## 3.9.3 (2026-12-21)
- Fix caret/selection misalignment after the text area scrolls: EM_POSFROMCHAR coordinates are relative to the control's scrolled view; subtract the first-visible-line y offset before drawing.
- Caret height now follows the character format height (1px wide).
## 3.9.2 (2026-12-21)
- Fix: global hotkey was registered in AddonLoad before the UI window existed (g_wnd == NULL); RegisterHotKey then bound to the wrong thread so WM_HOTKEY never reached the addon. After each restart the shortcut looked dead until re-set in Nexus.
- setup_global_hotkey() now runs on the UI thread after the window is created (with a g_wnd guard), and logs the registered combo.
## 3.9.1 (2026-12-21)
- Full self-drawn UI (UpdateLayeredWindow 32-bit DIB): background alpha=2 (nearly invisible, still clickable), content alpha=255.
- Transparent background; optional 深色 mode (checkbox) fills dark background incl. text area.
- Self-drawn title bar (drag to move, × close), border, owner-drawn buttons, checkboxes, combos, edits.
- Rich text via hidden RichEdit + EM_FORMATRANGE; selection highlight (blue), caret blink.
- B / I / U buttons to toggle bold/italic/underline on selection.
- Removed 透明 slider. Resize by dragging bottom-right corner.
- Hotkey: default ALT+N, keeps Nexus binding (no Deregister on unload), re-reads InputBinds.json every second, global hotkey via RegisterHotKey.
- Chinese addon description.


## 2.6.0 (2026-12-21)
- The window no longer auto-hides when you switch to another app: it stays open until the X button or the toggle hotkey.
- 置顶 unchecked: while GW2 is the foreground app the window is kept above the game; when another app comes to the front the window simply drops topmost (stays open, gets covered normally) and returns above the game when you come back.
- Flicker with transparency: no background erase (WM_ERASEBKGND -> 1), WS_EX_COMPOSITED (double-buffered painting), SetLayeredWindowAttributes only when the alpha value actually changes.

## 2.5.6 (2026-12-21)
- Flicker: when opacity is 100, WS_EX_LAYERED is removed (no layered blending over the game).

## 2.5.5 (2026-12-21)
- Fix flickering: the 500ms visibility timer no longer calls SetWindowPos(HWND_TOPMOST) when the window is already topmost.

## 2.5.4 (2026-12-21)
- 置顶 checkbox is functional again: checked = window stays above ALL windows; unchecked = window only shows while GW2 is the foreground app (still above the game), closes with X / hotkey.

## 2.5.3 (2026-12-21)
- Window is now only shown while Guild Wars 2 is the foreground process: it stays above the game, but hides when you switch to another app (Chrome etc.) and reappears when you come back to the game.

## 2.5.2 (2026-12-21)
- Window is now ALWAYS on top (clicking into the game no longer hides it); the 置顶 checkbox is forced on.

## 2.5.1 (2026-12-21)
- Fix: default text color no longer follows the last picked selection color (was making ALL text red after restart).
- New setting 提醒字号 (reminder font size in px, 20-300, default 96).

## 2.5.0 (2026-12-21)
- RichEdit: right-click context menu restored (剪切 / 复制 / 粘贴 / 全选 / 清空) via subclassed WndProc.
- (2.4.3) Removed Nexus GUI_SendAlert call that produced garbled small CJK text.

## 2.4.3 (2026-12-21)
- Reminder: no longer calls Nexus GUI_SendAlert (Nexus alert font lacks CJK glyphs -> garbled small text above the big text). Big centered text + SAPI voice + sound only.

## 2.4.2 (2026-12-21)
- Fix partial/garbled send when text has multiple lines: normalize CRLF -> CR so indices match RichEdit cp positions (EM_EXGETSEL).
- Reminder overlay: transparent background (LWA_COLORKEY + non-antialiased font) - no more big black box, only the big yellow text.

## 2.4.1 (2026-12-21)
- Auto-pick a Chinese SAPI voice (Huihui/Chinese/中文) when the user leaves 音色 on 系统默认.
- Voice list is enumerated from the user's own registry (portable, no bundled assets).

## 2.4.0 (2026-12-21)
- 提醒: big center-screen text overlay (8s) + in-process SAPI voice (ISpVoice via COM), no more PowerShell spawn (security software blocked hidden PowerShell).
- Voice settings: on/off, volume (0-100, default 55), rate (-10..10), voice picker (default / David / Zira / Huihui).
- Removed EM_STREAMOUT/EM_STREAMIN RTF streams (CFG blocked the callback -> 0xC0000409 crash). Notes persist as plain UTF-8 text; rich formatting is session-only.
- SendInput now fills wScan (MapVirtualKey) for Enter/Ctrl/V.

## 2.2.0 (2026-12-20)
- 字体/字号/颜色 now apply ONLY to the selected text (RichEdit 4.1, CHARFORMAT per selection); saved as notes.rtf.
- Send: slower SendInput timing (90ms holds, Ctrl+V pressed in separate steps) + Nexus log lines 'send: ...' for debugging.
- Reminder: GUI_SendAlert now receives UTF-8 text (was passing wide string), plays Windows Notify.wav (winmm PlaySoundW) + beep; countdown resets when enabling the checkbox.

## 2.1.0 (2026-12-20)
- 保存 button: flush notes/settings to disk AND write a timestamped backup to addons/NoteX/backup/notes_YYYYMMDD_HHMMSS.txt.
- Channel list now uses the CN client commands: /公会 /公会1..6 /说 /地图 /队伍 /团队 /战队 /私聊.
- Send now auto-sends: Enter (open chat) -> Ctrl+V paste (clipboard) -> Enter.
- Fixed 颜色 button (CHOOSECOLORW struct must be the 72-byte layout; 88-byte made ChooseColor fail).
- Old settings prefix (/s, /m...) auto-migrated to CN channel names.

## 2.0.0 (2026-12-20)
- UI overhaul to a "游戏记事本" style: 保存 / 设置 / 发公屏 toolbar.
- Channel picker (editable combo): /s 说话 /m 地图 /p 队伍 /g 公会 /d 团队 /w 密语, or type any custom prefix.
- Font family combo, font size, text color picker (颜色), window opacity (透明).
- Send: selects text in the editor -> sends ONLY the selected lines; no selection -> sends everything (newlines become spaces).
- Labels for every field; settings panel can be collapsed with 设置.
- Fix: window now lives on its own message-pumping thread, keybind handler posts a message (fixes hotkey not working).

## 1.0.0 (2026-12-20)
- First release: floating notepad, autosave, send with prefix, copy/clear, reminder, opacity, topmost, font size, ALT+N toggle.

