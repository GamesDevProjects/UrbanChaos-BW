OpenChaos v{{VERSION}} (Basov Works Fork)
=========

Unofficial modernization of Urban Chaos (1999, Mucky Foot Productions).

Basov Works fork & community:
- GitHub:   https://github.com/GamesDevProjects/OpenChaos
- Launcher: https://github.com/GamesDevProjects/bw-launcher (open-source BWLauncher)
- Editor (casual): https://github.com/GamesDevProjects/OpenChaos-BlockEditor
- Darcis Shield (full editor suite): https://github.com/SirSwish/Darcis-Shield
- YouTube:  https://www.youtube.com/@basovav
- Boosty:   https://boosty.to/gamesdev

Key features:
- Open-source BWLauncher (fallen.exe, MIT): lightweight hub launcher with an
  EN | RU launcher language switcher, SHA-256-verified GitHub Releases
  auto-updates (atomic apply with rollback, preserves config.ini), clean-room
  Setup Wizard (auto-detects Steam, GOG, retail 1999 CDs via DATA1.CAB +
  data1.hdr, or a selected clean English folder while skipping legacy
  .exe/.dll/disc protection files), dedicated Localizations Hub menu
  (independent native Text and Voice selection via OpenChaos.config.json plus
  Import Voice... wizard for audio from another disc or folder), dedicated
  Achievements Hub menu (41 achievements with All / Missions / General /
  Unlocked tabs, progress bars, atlas icons, and live localization from the
  active text mod), and Additional Materials links (Interactive Mission Maps,
  OpenChaos Block Editor, Darcis Shield, and Russian Localization on Russian
  Windows). For direct launch with no launcher, run OpenChaos.exe directly.
- Unified in-game Settings menu (accessible from both Main Menu > Options and
  Pause Menu > Settings) with 5 tabs (Video, Graphics, Controls, Audio, Game):
  live Field of View (0.75x-1.40x), optional Ultrawide aspect unlock (removes
  18:9 cap), FPS limit (30-300 or Unlimited), Render Scale, VSync, FXAA, CRT
  effect, 11 Graphics detail toggles, Control Scheme (Modern / Classic 1999),
  Key Bindings, Mouse/Gamepad sensitivity, Y-invert and stick deadzones, live
  Audio volumes (SFX, Ambient, Music), Game > About screen (version info and
  clickable project/source links), plus staged Apply & Restart in the Main
  Menu for 4 Display Modes on Windows (Borderless, Borderless (Live) for
  screenshots & live capture, Fullscreen, Windowed), independent Resolution
  (hardware modes in Fullscreen, hardware modes + presets in Windowed), and
  Language.
  Config file: %APPDATA%\OpenChaos\OpenChaos.config.json
  Tip (Win11 + NVIDIA): pick "Borderless (Live)" for live OS PrintScreen /
  Snipping Tool / Discord capture without changing driver settings, or keep
  clean "Borderless" and set "Vulkan/OpenGL present method" to "Prefer layered
  on DXGI Swapchain" in NVIDIA Control Panel.
- Key Rebinding & Authentic Classic 1999 Controls (Settings > Controls >
  Key Bindings, 3-column screen with read-only Xbox/PlayStation icons that
  replaces the removed Pause Menu Help screen): live rebinding of 24 Modern
  KBM actions (18 On-Foot + 6 independent In-Vehicle actions with decoupled
  vehicle steering, Mouse 4/5 and ISO <>| key support, context-scoped swap,
  and Reset to Defaults) plus an authentic 1999 PC Classic mode with 16
  rebindable keyboard keys (including F5/F6/F7 camera presets), tank movement,
  auto-follow camera, unified Action button, 1st-person arrow look, body-cone
  melee targeting, Enter inventory cycle, digital car steering, and combined
  brake-to-reverse pedal, with seamless gamepad hot-switching
- Native in-game Achievements system (41 curated gameplay and campaign secret
  achievements, including Bench Sit and Flying Kick, with custom Field
  Manual / PS Magazine icons, unlock chime, bottom-right unlock toast, Main
  Menu and Pause Menu browser with Current Mission filter, quicksave support,
  and cheat protection)
- Extra Mission & custom campaign pack selector (main menu), supporting both
  pack.json manifests and drop-in native .sty storyboard campaigns (Darcis
  Shield format, played on the Union City district map with clean briefings,
  custom World22..255 textures, sky.tga, soundfx.ini, .map roofs, and .prm
  overrides). Bundled with the custom Counter Strike pack (counter_strike) and
  all 63 hidden/cut retail levels (hidden_missions), with isolated saves and
  quicksaves
- In-mission quick save and load (pause menu, separate slots per level/pack)
- Localization mod support (unpack mods into localizations/, select under
  Options > Game > Language in-game or pick Text and Voice independently in
  fallen.exe > Localizations; no translation is included)
- Restored broken/cut-off campaign cutscenes and dialogue chains (police1
  witness argument and Deeks opener, police2 rooftop ending and park lines,
  police4 basketball argument and fight, factory1 intro and fleeing cop,
  mission2 99% crime fail line, Gangorder2 rat-surrender and ending dialogue)
- Vanilla 1999 melee combat restored: deterministic combo timing (COMBO_ACCURACY
  300 ms, no random combo drops), 100% grapple throws, no grapple/arrest/block
  cooldowns, unlimited hold-back block, and fight-step attack cancels (keeping
  OpenChaos camera-relative targeting, forgiving grabs/stomps, and KICK_COMBO3
  finisher fix)

Fixes & minor improvements:
- AI firearm handling, weapon-draw ownership, playable cop arrest support, and
  HAS_DOUBLE_HEALTH custom-mission NPC health flag
- Varied looks for street pedestrians, camera-facing falling snowflakes, and
  conversation voice cutoff fix
- CLI flags: --windowed, --fullscreen, --width <W>, --height <H>,
  --extra-mission <pack_id>:<mission_id>

How to run
----------

1. Get a legal, unmodified original English copy of Urban Chaos (Steam, GOG,
   or a retail English disc / disc image). Game assets are not included in
   this archive. An unmodified original English base is required so all
   modernized menus, achievements, and non-destructive localization mods
   render properly.
2. This archive uses a flat root layout (no top-level wrapper folder, so both
   manual extraction and in-launcher auto-updates work directly). Extract ALL
   contents (fallen.exe, OpenChaos.exe, OpenChaos-readme.txt, bw_launcher/,
   mission/, localizations/) into either:
   - Your existing clean English Urban Chaos game folder, replacing fallen.exe
     (back up the original fallen.exe first if you want to keep the 1999
     executable). Default Steam location:
     C:\Program Files (x86)\Steam\steamapps\common\Urban Chaos\
   - OR any empty folder of your choice, then run fallen.exe: the Setup Wizard
     will copy or extract clean English assets from Steam, GOG, or an original
     retail CD.
3. Launch the game via Steam, GOG, or fallen.exe to open BWLauncher (auto-
   updates, Setup Wizard, Localizations Text+Voice manager, Achievements
   browser, EN | RU switcher, Additional Materials), or run OpenChaos.exe
   directly to launch the game with no launcher.

Note: asset mods for the original game generally work; mods that patch the
original .exe or inject .dll files are not used by OpenChaos (removing
leftover mod .dll files from the game folder is recommended). Translations
and alternate voice-overs should be added on top of the clean English base
as localization mods (or imported as voice-only mods via fallen.exe >
Localizations > Import Voice...).

Controls
--------

- Keyboard & Mouse: Modern WASD + Mouse (24 rebindable actions, Mouse 1-5) or
  Classic 1999 keyboard-only tank controls (16 rebindable keys) via
  Settings > Controls
- Xbox controller (XInput, modern analog controls with instant hot-switch)
- DualSense controller (PS5, modern analog controls with instant hot-switch)

Issues
------

Report bugs at: https://github.com/GamesDevProjects/OpenChaos/issues

Legal
-----

Urban Chaos is a trademark of My Little Planet Ltd.
Original game (c) 1999 Mucky Foot Productions Ltd.
This project is an unofficial fan-made modernization and is not affiliated
with or endorsed by My Little Planet Ltd.
Game assets are not included - a legally obtained copy of Urban Chaos is required.

Licenses
--------

OpenChaos is licensed under MIT: https://github.com/GamesDevProjects/OpenChaos/blob/gamesdev/build/LICENSE
BWLauncher (bundled as fallen.exe) is licensed under MIT: https://github.com/GamesDevProjects/bw-launcher
Third-party library licenses: https://github.com/GamesDevProjects/OpenChaos/blob/gamesdev/build/THIRD_PARTY_LICENSES.md

Based on (historical sources)
-----------------------------

- Upstream OpenChaos by UltimaBeaR: https://github.com/UltimaBeaR/OpenChaos
- Original 1999 source by Mike Diskett: https://github.com/dizzy2003/MuckyFoot-UrbanChaos
