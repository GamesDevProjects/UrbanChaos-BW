-- Urban Chaos (OpenChaos: Basov Works) - Universal BWLauncher v1.12.2 manifest
-- Hub manifest, Additional Materials, clean-English base validator, Screen 0 Setup Wizard,
-- Localizations Content Manager (native split text/voice + Voice-Only Import wizard),
-- and Achievements showcase screen.

local exe_dir = bw.env.exe_dir()
local script_dir = bw.env.script_dir()

local STEAM_APP_ID = 243060
local GOG_PRODUCT_ID = "1207659106"
local BYTES_PER_MIB = 1024 * 1024
local INCOMPLETE_DIR_THRESHOLD = 3
local MAX_MISSING_DISPLAY = 6

local LOCALIZATIONS_DIR_NAME = "localizations"
local BW_CUSTOM_MOD_ID = "bw_custom"
local ORIGINAL_VALUE = "original"
local OPENCHAOS_CONFIG_FILENAME = "OpenChaos.config.json"
local MOD_MANIFEST_FILE = "mod.json"
local DEFAULT_TABLE_FILE = "strings.tsv"
local DEFAULT_CODEPAGE = "CP1251"
local VOICE_DIR_NAME = "voice"
local MAX_MOD_NAME_BYTES = 64
local MAX_VOICE_SLUG_LEN = 48
local MAX_VOICE_DISPLAY_NAME_LEN = 30
local MAX_OPTICAL_VOICE_DRIVES = 3

local ACHIEVEMENTS_CATALOG_FILE = "achievements_catalog.json"
local ACHIEVEMENTS_STATE_FILE = "achievements.json"
local ACHIEVEMENTS_ATLAS_FILE = "achievements_atlas.png"
local ACHIEVEMENTS_ATLAS_COLS = 16
local ACHIEVEMENTS_ATLAS_CELL_PX = 64
local ACHIEVEMENTS_ATLAS_LOCKED_ROW_OFFSET = 3

local URL_GITHUB_REPO = "https://github.com/GamesDevProjects/UrbanChaos-BW"
local URL_YOUTUBE = "https://www.youtube.com/@basovav"
local URL_BOOSTY = "https://boosty.to/gamesdev"
local URL_BASOV_WORKS = "https://works.basov.link"

local URL_STEAM_STORE = "https://store.steampowered.com/app/243060/Urban_Chaos/"
local URL_GOG_STORE = "https://www.gog.com/en/game/urban_chaos"
local URL_RU_LOCALIZATION = "https://github.com/GamesDevProjects/UrbanChaos-Russian/releases/latest"

local URL_MISSION_MAPS = "https://get-aide.org/public/urban-chaos-maps/"
local URL_BLOCK_EDITOR = "https://github.com/GamesDevProjects/OpenChaos-BlockEditor"
local URL_DARCIS_SHIELD = "https://github.com/SirSwish/Darcis-Shield"
local URL_MAPS_STAT_FIX = "https://community.pcgamingwiki.com/files/file/4262-urban-chaos-1999-maps-fix-which-allow-to-pick-most-stat-bonuses-without-using-glitches/"

-- Required retail asset directories (checked case-insensitively).
local REQUIRED_DIRS = {
  "bink",
  "clumps",
  "data",
  "levels",
  "Meshes",
  "server",
  "stars",
  "talk2",
  "text",
  "Textures",
}

-- Asset directory include list when copying from an unpacked retail installation.
local ASSET_COPY_INCLUDES = {
  "bink/",
  "clumps/",
  "data/",
  "levels/",
  "Meshes/",
  "server/",
  "stars/",
  "talk2/",
  "text/",
  "Textures/",
}

-- Required retail marker files relative to game root.
local REQUIRED_MARKERS = {
  { dir = "clumps", file = "frontend.txc" },
  { dir = "data",   file = "DARCI1.all" },
  { dir = "data",   file = "urban.sty" },
  { dir = "text",   file = "lang_english.txt" },
}

-- Unmodified 1999 retail English control lines from text/lang_english.txt.
local EXPECTED_LANG_ENGLISH_LINES = {
  "English",
  "Press |16 to continue.",
  "- G A M E   O V E R -",
  "The car is locked.",
  "Ammo",
  "Gun",
  "Health +50",
}

-- Strict allowlist for retail CAB base extraction: only the 10 asset subtrees + config.ini.
local ISCAB_BASE_INCLUDES = {
  "bink/",
  "clumps/",
  "data/",
  "levels/",
  "Meshes/",
  "server/",
  "stars/",
  "talk2/",
  "text/",
  "Textures/",
  "config.ini",
}

-- Strict allowlist for voice-only audio import (from CAB or loose folders).
local VOICE_IMPORT_INCLUDES = {
  "talk2/",
  "data/sfx/1622/",
  "bink/",
}

-- Exact English word tokens for InstallShield File Group classification.
local ENGLISH_GROUP_TOKENS = {
  english = true,
  eng = true,
}

-- Exact non-English language word tokens for InstallShield File Group classification.
local OTHER_LANG_EXACT_TOKENS = {
  russian = true,
  rus = true,
  french = true,
  francais = true,
  german = true,
  deutsch = true,
  spanish = true,
  espanol = true,
  italian = true,
  italiano = true,
  polish = true,
  polski = true,
  czech = true,
}

-- Language prefixes matched strictly at the start of a word token (never mid-word).
local OTHER_LANG_PREFIX_TOKENS = {
  "fran",
  "espan",
  "ital",
  "polsk",
}

-- Word tokens identifying candidate audio File Groups during voice-only CAB import.
local VOICE_GROUP_TOKENS = {
  sound = true,
  sounds = true,
  voice = true,
  voices = true,
  speech = true,
  audio = true,
}

-- Companion CD root folders copied only when a file was not already extracted from DATA1.CAB.
local COMPANION_DISC_DIRS = {
  { src_name = "BINK",   dst_name = "bink" },
  { src_name = "clumps", dst_name = "clumps" },
}

-- ============================================================================
-- Path, Language, and Case-Insensitive Filesystem Helpers
-- ============================================================================

local function is_ru_context()
  return bw.env.system_lang() == "ru" or bw.env.lang() == "ru"
end

local function normalize_dir_key(path)
  if type(path) ~= "string" then return "" end
  local norm = string.lower(string.gsub(path, "\\", "/"))
  norm = string.gsub(norm, "/+$", "")
  return norm
end

local function find_child_ci(parent_dir, target_name, want_dir)
  local direct = bw.fs.join(parent_dir, target_name)
  if want_dir then
    if bw.fs.is_dir(direct) then
      return direct
    end
  else
    if bw.fs.is_file(direct) then
      return direct
    end
  end

  local entries = bw.fs.list_dir(parent_dir)
  if type(entries) ~= "table" then
    return nil
  end
  local target_low = string.lower(target_name)
  for i = 1, #entries do
    local entry = entries[i]
    if type(entry) == "table" and type(entry.name) == "string"
      and string.lower(entry.name) == target_low
    then
      local candidate = bw.fs.join(parent_dir, entry.name)
      if want_dir then
        if bw.fs.is_dir(candidate) then
          return candidate
        end
      else
        if bw.fs.is_file(candidate) then
          return candidate
        end
      end
    end
  end
  return nil
end

local function find_rel_file_ci(base_dir, sub_dir, file_name)
  local dir_path = find_child_ci(base_dir, sub_dir, true)
  if not dir_path then
    return nil
  end
  return find_child_ci(dir_path, file_name, false)
end

-- ============================================================================
-- Clean-English Structural Validator
-- ============================================================================

local function check_lang_english_lines(lang_path)
  local content = bw.fs.read_text(lang_path)
  if type(content) ~= "string" then
    -- File exists on disk but is not valid UTF-8/ASCII (for example, legacy 8-bit remapped text).
    return false
  end

  local collected = {}
  local pos = 1
  local len = #content
  while pos <= len and #collected < #EXPECTED_LANG_ENGLISH_LINES do
    local nl = string.find(content, "\n", pos, true)
    local line
    if nl then
      line = string.sub(content, pos, nl - 1)
      pos = nl + 1
    else
      line = string.sub(content, pos)
      pos = len + 1
    end
    line = string.gsub(line, "\r$", "")
    if line ~= "" then
      collected[#collected + 1] = line
    end
  end

  if #collected < #EXPECTED_LANG_ENGLISH_LINES then
    return false
  end
  for i = 1, #EXPECTED_LANG_ENGLISH_LINES do
    if collected[i] ~= EXPECTED_LANG_ENGLISH_LINES[i] then
      return false
    end
  end
  return true
end

local function validate_clean_english(dir)
  if type(dir) ~= "string" or dir == "" or not bw.fs.is_dir(dir) then
    local missing = {}
    for i = 1, #REQUIRED_DIRS do
      missing[i] = REQUIRED_DIRS[i] .. "/"
    end
    return {
      status = "empty",
      missing_dirs = missing,
      missing_files = {},
    }
  end

  local missing_dirs = {}
  local present_dirs = 0
  for i = 1, #REQUIRED_DIRS do
    local name = REQUIRED_DIRS[i]
    if find_child_ci(dir, name, true) then
      present_dirs = present_dirs + 1
    else
      missing_dirs[#missing_dirs + 1] = name .. "/"
    end
  end

  local missing_files = {}
  local present_markers = 0
  local lang_path = nil
  for i = 1, #REQUIRED_MARKERS do
    local m = REQUIRED_MARKERS[i]
    local p = find_rel_file_ci(dir, m.dir, m.file)
    local sz = p and bw.fs.file_size(p) or nil
    if p and sz and sz > 0 then
      present_markers = present_markers + 1
      if m.dir == "text" and m.file == "lang_english.txt" then
        lang_path = p
      end
    else
      missing_files[#missing_files + 1] = m.dir .. "/" .. m.file
    end
  end

  local lang_ok = false
  if lang_path then
    lang_ok = check_lang_english_lines(lang_path)
  end

  if #missing_dirs == 0 and #missing_files == 0 and lang_ok then
    return {
      status = "valid",
      missing_dirs = {},
      missing_files = {},
    }
  end

  if lang_path and not lang_ok then
    return {
      status = "modified_text",
      missing_dirs = missing_dirs,
      missing_files = missing_files,
    }
  end

  if present_markers > 0 or present_dirs >= INCOMPLETE_DIR_THRESHOLD then
    return {
      status = "incomplete",
      missing_dirs = missing_dirs,
      missing_files = missing_files,
    }
  end

  return {
    status = "empty",
    missing_dirs = missing_dirs,
    missing_files = missing_files,
  }
end

-- ============================================================================
-- InstallShield 5/6 File Group Classification & Companion Copy Helpers
-- ============================================================================

local function tokenize_group_name(name)
  if type(name) ~= "string" then
    return {}
  end
  -- Normalize common accented Latin letters (e.g. Francais / Espanol) before ASCII tokenization.
  local normalized = name
  normalized = string.gsub(normalized, "\195\167", "c")
  normalized = string.gsub(normalized, "\195\135", "C")
  normalized = string.gsub(normalized, "\195\177", "n")
  normalized = string.gsub(normalized, "\195\145", "N")

  -- Split CamelCase boundaries (e.g. RussianInterface -> Russian Interface, USRussian -> US Russian).
  local spaced = string.gsub(normalized, "([%l%d])(%u)", "%1 %2")
  spaced = string.gsub(spaced, "(%u+)(%u%l)", "%1 %2")

  local tokens = {}
  for tok in string.gmatch(string.lower(spaced), "[%a]+") do
    tokens[#tokens + 1] = tok
  end
  return tokens
end

local function is_other_lang_token(tok)
  if OTHER_LANG_EXACT_TOKENS[tok] then
    return true
  end
  for i = 1, #OTHER_LANG_PREFIX_TOKENS do
    local pref = OTHER_LANG_PREFIX_TOKENS[i]
    if string.sub(tok, 1, #pref) == pref then
      return true
    end
  end
  return false
end

local function classify_group_tokens(tokens)
  local has_english = false
  local has_other_lang = false
  for i = 1, #tokens do
    local tok = tokens[i]
    if ENGLISH_GROUP_TOKENS[tok] then
      has_english = true
    elseif is_other_lang_token(tok) then
      has_other_lang = true
    end
  end
  if has_english then
    return "english"
  end
  if has_other_lang then
    return "other_lang"
  end
  return "shared"
end

local function classify_iscab_groups(groups)
  local shared = {}
  local english = {}
  local other_lang = {}

  if type(groups) == "table" then
    for i = 1, #groups do
      local g = groups[i]
      if type(g) == "table" and type(g.name) == "string" then
        local kind = classify_group_tokens(tokenize_group_name(g.name))
        if kind == "english" then
          english[#english + 1] = g.name
        elseif kind == "other_lang" then
          other_lang[#other_lang + 1] = g.name
        else
          shared[#shared + 1] = g.name
        end
      end
    end
  end

  if #english > 0 and #other_lang > 0 then
    local selected = {}
    for i = 1, #shared do
      selected[#selected + 1] = shared[i]
    end
    for i = 1, #english do
      selected[#selected + 1] = english[i]
    end
    return {
      mode = "filtered_english",
      selected_groups = selected,
      skipped_other_languages = true,
    }
  end

  if #english == 0 and #other_lang > 0 then
    return {
      mode = "non_english_only",
      selected_groups = {},
      skipped_other_languages = false,
    }
  end

  return {
    mode = "all",
    selected_groups = nil,
    skipped_other_languages = false,
  }
end

local function collect_missing_files_recursive(src_dir, dst_dir, rel_prefix, out_list)
  local entries = bw.fs.list_dir(src_dir)
  if type(entries) ~= "table" then
    return
  end

  for i = 1, #entries do
    local entry = entries[i]
    if type(entry) == "table" and type(entry.name) == "string" then
      local src_child = bw.fs.join(src_dir, entry.name)
      local child_rel = (rel_prefix ~= "") and (rel_prefix .. "/" .. entry.name) or entry.name
      if bw.fs.is_dir(src_child) then
        local existing_dst_sub = find_child_ci(dst_dir, entry.name, true)
        local dst_sub = existing_dst_sub or bw.fs.join(dst_dir, entry.name)
        collect_missing_files_recursive(src_child, dst_sub, child_rel, out_list)
      elseif bw.fs.is_file(src_child) then
        local existing_dst_file = find_child_ci(dst_dir, entry.name, false)
        if not existing_dst_file then
          out_list[#out_list + 1] = {
            src = src_child,
            dst = bw.fs.join(dst_dir, entry.name),
            rel = child_rel,
            bytes = bw.fs.file_size(src_child) or 0,
          }
        end
      end
    end
  end
end

local function copy_missing_companion_dirs(disc_root)
  local missing_list = {}
  local total_bytes = 0

  for i = 1, #COMPANION_DISC_DIRS do
    local spec = COMPANION_DISC_DIRS[i]
    local src_sub = find_child_ci(disc_root, spec.src_name, true)
    if src_sub then
      local existing_dst = find_child_ci(exe_dir, spec.dst_name, true)
      local dst_sub = existing_dst or bw.fs.join(exe_dir, spec.dst_name)
      collect_missing_files_recursive(src_sub, dst_sub, spec.dst_name, missing_list)
    end
  end

  for i = 1, #missing_list do
    total_bytes = total_bytes + missing_list[i].bytes
  end

  local copied_files = 0
  local copied_bytes = 0
  local total_files = #missing_list
  for i = 1, total_files do
    local item = missing_list[i]
    local done_mb = copied_bytes / BYTES_PER_MIB
    local total_mb = total_bytes / BYTES_PER_MIB
    bw.ui.progress(i, total_files, {
      en = string.format("Copying companion disc media %s (%.1f / %.1f MB)", item.rel, done_mb, total_mb),
      ru = string.format("Копирование медиафайлов диска %s (%.1f / %.1f МБ)", item.rel, done_mb, total_mb),
    })
    local ok, err = bw.fs.copy_file(item.src, item.dst)
    if not ok then
      return nil, string.format("Failed copying %s: %s", item.rel, tostring(err))
    end
    copied_files = copied_files + 1
    copied_bytes = copied_bytes + item.bytes
  end

  return { files = copied_files, bytes = copied_bytes }, nil
end

-- ============================================================================
-- Setup Wizard Dialogs & Install Flows
-- ============================================================================

local function cancel_setup()
  bw.ui.exit()
  return false
end

local function make_progress_callback(verb_en, verb_ru)
  return function(done_files, total_files, done_bytes, total_bytes, current_name)
    local total = (total_files and total_files > 0) and total_files or 1
    local name = (type(current_name) == "string" and current_name ~= "") and current_name or "..."
    if total_bytes and total_bytes > 0 then
      local done_mb = done_bytes / BYTES_PER_MIB
      local total_mb = total_bytes / BYTES_PER_MIB
      bw.ui.progress(done_files, total, {
        en = string.format("%s %s (%.1f / %.1f MB)", verb_en, name, done_mb, total_mb),
        ru = string.format("%s %s (%.1f / %.1f МБ)", verb_ru, name, done_mb, total_mb),
      })
    else
      bw.ui.progress(done_files, total, {
        en = string.format("%s %s", verb_en, name),
        ru = string.format("%s %s", verb_ru, name),
      })
    end
  end
end

local function show_modified_text_step(for_selected_source)
  while true do
    local actions = {}
    if for_selected_source then
      actions[#actions + 1] = {
        id = "back",
        label = { en = "Back", ru = "Назад" },
        primary = true,
      }
    else
      actions[#actions + 1] = {
        id = "choose_other",
        label = { en = "Install...", ru = "Установить..." },
        primary = true,
      }
    end
    actions[#actions + 1] = { id = "open_steam", label = "Steam" }
    actions[#actions + 1] = { id = "open_gog", label = "GOG" }
    if is_ru_context() then
      actions[#actions + 1] = {
        id = "open_ru_loc",
        label = { en = "RU Mod", ru = "Русификатор" },
      }
    end
    actions[#actions + 1] = {
      id = "exit",
      label = { en = "Exit", ru = "Выход" },
    }

    local act = bw.ui.wizard_step({
      kind = "error",
      title = {
        en = "Clean English Retail Base Required",
        ru = "Требуется чистая английская база игры",
      },
      body = {
        en = "Detected modified text or font data in text/lang_english.txt. OpenChaos requires an unmodified original 1999 English base (Steam, GOG, or retail English CD) so all modernized menus, achievements, and non-destructive localization mods render properly.\n\nUse a clean English copy of Urban Chaos (available on Steam or GOG). Translations and voice-overs are installed cleanly on top as localization mods without replacing original files.",
        ru = "В файле text/lang_english.txt обнаружены изменённые тексты или переназначенный шрифт. Для корректной работы обновлённых меню, достижений и модульных локализаций OpenChaos требует чистую оригинальную английскую базу 1999 года (Steam, GOG или оригинальный английский диск).\n\nИспользуйте чистую английскую копию Urban Chaos (доступна в Steam или GOG), а русский перевод и озвучку подключайте отдельно как чистый мод локализации поверх оригинала.",
      },
      status = {
        en = "text/lang_english.txt did not match original English control lines.",
        ru = "Файл text/lang_english.txt не совпадает с оригинальными английскими контрольными строками.",
      },
      actions = actions,
    })

    if act == "open_steam" then
      bw.ui.open_url(URL_STEAM_STORE)
    elseif act == "open_gog" then
      bw.ui.open_url(URL_GOG_STORE)
    elseif act == "open_ru_loc" then
      bw.ui.open_url(URL_RU_LOCALIZATION)
    elseif act == "exit" then
      cancel_setup()
    else
      return
    end
  end
end

local function show_non_english_disc_step()
  while true do
    local actions = {
      { id = "back", label = { en = "Back", ru = "Назад" }, primary = true },
      { id = "open_steam", label = "Steam" },
      { id = "open_gog", label = "GOG" },
    }
    if is_ru_context() then
      actions[#actions + 1] = {
        id = "open_ru_loc",
        label = { en = "RU Mod", ru = "Русификатор" },
      }
    end
    actions[#actions + 1] = {
      id = "exit",
      label = { en = "Exit", ru = "Выход" },
    }

    local act = bw.ui.wizard_step({
      kind = "error",
      title = {
        en = "Non-English Disc Not Supported for Base Install",
        ru = "Диск без английской базы не подходит для установки",
      },
      body = {
        en = "This installation disc only contains non-English language groups and does not include an original English base. OpenChaos requires a clean original English retail copy (Steam, GOG, or an English disc) as the base installation.\n\nTranslations and voice-overs can be added cleanly on top afterwards via the localization mod system.",
        ru = "Этот установочный диск содержит только неанглоязычные языковые группы и не включает оригинальную английскую базу. Для базовой установки OpenChaos требуется чистая оригинальная английская версия (Steam, GOG или английский диск).\n\nПеревод и озвучку можно аккуратно подключить поверх чистой базы через систему модов локализации.",
      },
      actions = actions,
    })

    if act == "open_steam" then
      bw.ui.open_url(URL_STEAM_STORE)
    elseif act == "open_gog" then
      bw.ui.open_url(URL_GOG_STORE)
    elseif act == "open_ru_loc" then
      bw.ui.open_url(URL_RU_LOCALIZATION)
    elseif act == "exit" then
      cancel_setup()
    else
      return
    end
  end
end

local function format_missing_summary(res)
  local items = {}
  for i = 1, #res.missing_dirs do
    items[#items + 1] = res.missing_dirs[i]
  end
  for i = 1, #res.missing_files do
    items[#items + 1] = res.missing_files[i]
  end
  if #items == 0 then
    return ""
  end
  local shown = {}
  local limit = math.min(#items, MAX_MISSING_DISPLAY)
  for i = 1, limit do
    shown[#shown + 1] = items[i]
  end
  local summary = table.concat(shown, ", ")
  if #items > limit then
    summary = summary .. string.format(" (+%d)", #items - limit)
  end
  return summary
end

local function show_incomplete_step(res, for_selected_source)
  local summary = format_missing_summary(res)
  local actions
  if for_selected_source then
    actions = {
      { id = "back", label = { en = "Choose Another Source", ru = "Выбрать другой источник" }, primary = true },
      { id = "exit", label = { en = "Exit", ru = "Выход" } },
    }
  else
    actions = {
      { id = "install", label = { en = "Install from Source", ru = "Установить из источника" }, primary = true },
      { id = "exit", label = { en = "Exit", ru = "Выход" } },
    }
  end

  local act = bw.ui.wizard_step({
    kind = "warning",
    title = {
      en = "Incomplete Urban Chaos Game Files",
      ru = "Неполный набор файлов Urban Chaos",
    },
    body = {
      en = "Some required Urban Chaos retail asset folders or core data files are missing. Select a complete clean English installation (Steam, GOG, or retail CD) to copy the required assets.",
      ru = "Отсутствуют некоторые обязательные папки или файлы данных Urban Chaos. Выберите полную чистую английскую установку (Steam, GOG или оригинальный диск), чтобы скопировать недостающие ресурсы.",
    },
    status = (summary ~= "") and {
      en = "Missing: " .. summary,
      ru = "Отсутствуют: " .. summary,
    } or nil,
    actions = actions,
  })
  if act == "exit" then
    cancel_setup()
  end
end

local function show_skipped_langs_notice(stats)
  local status = nil
  if type(stats) == "table" and (stats.files or 0) > 0 then
    local mb = (stats.bytes or 0) / BYTES_PER_MIB
    status = {
      en = string.format("Installed %d files (%.0f MB)", stats.files, mb),
      ru = string.format("Установлено файлов: %d (%.0f МБ)", stats.files, mb),
    }
  end

  while true do
    local actions = {
      { id = "continue", label = { en = "Continue", ru = "Продолжить" }, primary = true },
    }
    if is_ru_context() then
      actions[#actions + 1] = {
        id = "open_ru_loc",
        label = { en = "Russian Localization", ru = "Русская локализация" },
      }
    end

    local act = bw.ui.wizard_step({
      kind = "info",
      title = {
        en = "Clean English Base Installed",
        ru = "Установлена чистая английская база",
      },
      body = {
        en = "The clean English game files were extracted from the disc and verified. Non-English text groups found on the disc were skipped automatically because legacy modified text and fonts are not compatible with the modernized interface.\n\nIf you want to play in another language, install a clean localization mod on top of this base.",
        ru = "Чистые английские файлы игры успешно распакованы с диска и проверены. Неанглоязычные текстовые группы на диске были автоматически пропущены, так как старые модифицированные тексты и шрифты несовместимы с обновлённым интерфейсом.\n\nДля игры на русском языке установите нашу чистую русскую локализацию с озвучкой поверх этой базы.",
      },
      status = status,
      actions = actions,
    })

    if act == "open_ru_loc" then
      bw.ui.open_url(URL_RU_LOCALIZATION)
    else
      return
    end
  end
end

local function show_install_error_step(title_en, title_ru, err_msg)
  local act = bw.ui.wizard_step({
    kind = "error",
    title = { en = title_en, ru = title_ru },
    body = {
      en = "Could not finish preparing game assets: " .. tostring(err_msg),
      ru = "Не удалось завершить подготовку файлов игры: " .. tostring(err_msg),
    },
    actions = {
      { id = "back", label = { en = "Back", ru = "Назад" }, primary = true },
      { id = "exit", label = { en = "Exit", ru = "Выход" } },
    },
  })
  if act == "exit" then
    cancel_setup()
  end
end

local function install_from_folder(src_dir)
  if normalize_dir_key(src_dir) == normalize_dir_key(exe_dir) then
    local res = validate_clean_english(exe_dir)
    if res.status == "valid" then
      return true
    elseif res.status == "modified_text" then
      show_modified_text_step(true)
      return false
    else
      show_incomplete_step(res, true)
      return false
    end
  end

  bw.ui.progress(0, 1, {
    en = "Checking selected Urban Chaos folder...",
    ru = "Проверка выбранной папки Urban Chaos...",
  })
  local src_res = validate_clean_english(src_dir)
  if src_res.status == "modified_text" then
    show_modified_text_step(true)
    return false
  end
  if src_res.status ~= "valid" then
    show_incomplete_step(src_res, true)
    return false
  end

  local stats, err = bw.unpack.copy_dir(src_dir, exe_dir, {
    include = ASSET_COPY_INCLUDES,
    on_progress = make_progress_callback("Copying", "Копирование"),
  })
  if not stats then
    show_install_error_step(
      "Copy Failed",
      "Ошибка копирования",
      err
    )
    return false
  end

  bw.ui.progress(1, 1, {
    en = "Verifying copied clean English game files...",
    ru = "Проверка скопированных файлов игры...",
  })
  local verify_res = validate_clean_english(exe_dir)
  if verify_res.status == "valid" then
    bw.ui.log(string.format("Copied %d files (%d bytes) from %s", stats.files or 0, stats.bytes or 0, src_dir))
    return true
  elseif verify_res.status == "modified_text" then
    show_modified_text_step(true)
    return false
  else
    show_incomplete_step(verify_res, true)
    return false
  end
end

local function install_from_iscab_disc(disc_root, hdr_path)
  bw.ui.progress(0, 1, {
    en = "Inspecting InstallShield archive header...",
    ru = "Анализ заголовка архива InstallShield...",
  })
  local info, info_err = bw.unpack.iscab_info(hdr_path)
  if not info then
    show_install_error_step(
      "Archive Read Failed",
      "Не удалось прочитать архив диска",
      info_err
    )
    return false
  end

  local plan = classify_iscab_groups(info.groups)
  if plan.mode == "non_english_only" then
    show_non_english_disc_step()
    return false
  end

  local absent_dirs = {}
  for i = 1, #REQUIRED_DIRS do
    local name = REQUIRED_DIRS[i]
    if not find_child_ci(exe_dir, name, true) then
      absent_dirs[#absent_dirs + 1] = name
    end
  end
  local config_ini_was_absent = (find_child_ci(exe_dir, "config.ini", false) == nil)

  local function rollback_new_extract()
    for i = 1, #absent_dirs do
      local created_dir = find_child_ci(exe_dir, absent_dirs[i], true)
      if created_dir then
        bw.fs.remove_dir(created_dir)
      end
    end
    if config_ini_was_absent then
      local created_cfg = find_child_ci(exe_dir, "config.ini", false)
      if created_cfg then
        bw.fs.remove_file(created_cfg)
      end
    end
  end

  local opts = {
    include = ISCAB_BASE_INCLUDES,
    on_progress = make_progress_callback("Extracting", "Распаковка"),
  }
  if plan.selected_groups ~= nil then
    opts.groups = plan.selected_groups
  end

  local cab_stats, cab_err = bw.unpack.iscab(hdr_path, exe_dir, opts)
  if not cab_stats then
    rollback_new_extract()
    show_install_error_step(
      "Disc Extraction Failed",
      "Ошибка распаковки диска",
      cab_err
    )
    return false
  end

  local extra_stats, extra_err = copy_missing_companion_dirs(disc_root)
  if not extra_stats then
    rollback_new_extract()
    show_install_error_step(
      "Companion Media Copy Failed",
      "Ошибка копирования файлов диска",
      extra_err
    )
    return false
  end

  bw.ui.progress(1, 1, {
    en = "Verifying extracted clean English game files...",
    ru = "Проверка распакованных файлов игры...",
  })
  local verify_res = validate_clean_english(exe_dir)
  if verify_res.status == "modified_text" then
    rollback_new_extract()
    show_modified_text_step(true)
    return false
  end
  if verify_res.status ~= "valid" then
    rollback_new_extract()
    show_incomplete_step(verify_res, true)
    return false
  end

  local total_stats = {
    files = (cab_stats.files or 0) + (extra_stats.files or 0),
    bytes = (cab_stats.bytes or 0) + (extra_stats.bytes or 0),
  }
  bw.ui.log(string.format(
    "Extracted disc %s (%d files, %d bytes, skipped_other_langs=%s)",
    disc_root,
    total_stats.files,
    total_stats.bytes,
    tostring(plan.skipped_other_languages)
  ))

  if plan.skipped_other_languages then
    show_skipped_langs_notice(total_stats)
  end
  return true
end

-- ============================================================================
-- Store & Optical Drive Discovery
-- ============================================================================

local function inspect_cdrom_drive(drive)
  local hdr_path = find_child_ci(drive.path, "data1.hdr", false)
  if hdr_path and bw.unpack.is_iscab(hdr_path) then
    return {
      kind = "iscab",
      path = drive.path,
      hdr_path = hdr_path,
      label = drive.label or "",
    }
  end

  local res = validate_clean_english(drive.path)
  if res.status == "valid" or res.status == "modified_text" then
    return {
      kind = "folder",
      path = drive.path,
      label = drive.label or "",
    }
  end
  return nil
end

local function detect_sources()
  local found = {
    steam_dir = nil,
    gog_dir = nil,
    cd = nil,
  }

  local steam_dir = bw.steam.find_app(STEAM_APP_ID)
  if type(steam_dir) == "string" and steam_dir ~= ""
    and normalize_dir_key(steam_dir) ~= normalize_dir_key(exe_dir)
    and bw.fs.is_dir(steam_dir)
  then
    found.steam_dir = steam_dir
  end

  local gog_dir = bw.gog.find_game(GOG_PRODUCT_ID)
  if type(gog_dir) == "string" and gog_dir ~= ""
    and normalize_dir_key(gog_dir) ~= normalize_dir_key(exe_dir)
    and bw.fs.is_dir(gog_dir)
  then
    found.gog_dir = gog_dir
  end

  local drives = bw.env.drives()
  if type(drives) == "table" then
    for i = 1, #drives do
      local d = drives[i]
      if type(d) == "table" and d.kind == "cdrom" and d.ready == true and type(d.path) == "string" then
        local cd_info = inspect_cdrom_drive(d)
        if cd_info then
          found.cd = cd_info
          break
        end
      end
    end
  end

  return found
end

local function handle_picked_folder(picked)
  local hdr_path = find_child_ci(picked, "data1.hdr", false)
  if hdr_path and bw.unpack.is_iscab(hdr_path) then
    return install_from_iscab_disc(picked, hdr_path)
  end

  local res = validate_clean_english(picked)
  if res.status == "valid" then
    return install_from_folder(picked)
  elseif res.status == "modified_text" then
    show_modified_text_step(true)
    return false
  elseif res.status == "incomplete" then
    show_incomplete_step(res, true)
    return false
  end

  -- Check common nested folder name if the user picked a parent directory.
  local nested = find_child_ci(picked, "Urban Chaos", true)
  if nested then
    local nested_hdr = find_child_ci(nested, "data1.hdr", false)
    if nested_hdr and bw.unpack.is_iscab(nested_hdr) then
      return install_from_iscab_disc(nested, nested_hdr)
    end
    local nested_res = validate_clean_english(nested)
    if nested_res.status == "valid" then
      return install_from_folder(nested)
    elseif nested_res.status == "modified_text" then
      show_modified_text_step(true)
      return false
    end
  end

  local act = bw.ui.wizard_step({
    kind = "warning",
    title = {
      en = "Game Files Not Found",
      ru = "Файлы игры не найдены",
    },
    body = {
      en = "The selected folder does not contain an Urban Chaos installation or InstallShield disc archive (data1.hdr + DATA1.CAB).",
      ru = "В выбранной папке не найдена установленная копия Urban Chaos или архив диска InstallShield (data1.hdr + DATA1.CAB).",
    },
    actions = {
      { id = "back", label = { en = "Back", ru = "Назад" }, primary = true },
      { id = "exit", label = { en = "Exit", ru = "Выход" } },
    },
  })
  if act == "exit" then
    cancel_setup()
  end
  return false
end

local function run_setup_wizard()
  local current = validate_clean_english(exe_dir)
  if current.status == "valid" then
    return
  elseif current.status == "modified_text" then
    show_modified_text_step(false)
  elseif current.status == "incomplete" then
    show_incomplete_step(current, false)
  end

  while true do
    local sources = detect_sources()
    local source_count = (sources.cd and 1 or 0)
      + (sources.steam_dir and 1 or 0)
      + (sources.gog_dir and 1 or 0)
    local compact = (source_count >= 2)

    local actions = {}
    local lines_en = {}
    local lines_ru = {}
    local primary_assigned = false

    if sources.cd then
      local cd_desc = sources.cd.path
      if sources.cd.label ~= "" then
        cd_desc = string.format("%s (%s)", sources.cd.path, sources.cd.label)
      end
      lines_en[#lines_en + 1] = "Disc detected: " .. cd_desc
      lines_ru[#lines_ru + 1] = "Обнаружен диск: " .. cd_desc
      actions[#actions + 1] = {
        id = "use_cd",
        label = compact
          and { en = "CD " .. sources.cd.path, ru = "Диск " .. sources.cd.path }
          or { en = "Extract from " .. sources.cd.path, ru = "С диска " .. sources.cd.path },
        primary = not primary_assigned,
      }
      primary_assigned = true
    end

    if sources.steam_dir then
      lines_en[#lines_en + 1] = "Steam detected: " .. sources.steam_dir
      lines_ru[#lines_ru + 1] = "Найден Steam: " .. sources.steam_dir
      actions[#actions + 1] = {
        id = "use_steam",
        label = compact
          and "Steam"
          or { en = "Copy from Steam", ru = "Из Steam" },
        primary = not primary_assigned,
      }
      primary_assigned = true
    end

    if sources.gog_dir then
      lines_en[#lines_en + 1] = "GOG detected: " .. sources.gog_dir
      lines_ru[#lines_ru + 1] = "Найден GOG: " .. sources.gog_dir
      actions[#actions + 1] = {
        id = "use_gog",
        label = compact
          and "GOG"
          or { en = "Copy from GOG", ru = "Из GOG" },
        primary = not primary_assigned,
      }
      primary_assigned = true
    end

    actions[#actions + 1] = {
      id = "pick_folder",
      label = compact
        and { en = "Folder...", ru = "Папка..." }
        or { en = "Select Folder...", ru = "Выбрать папку..." },
      primary = not primary_assigned,
    }
    actions[#actions + 1] = {
      id = "exit",
      label = { en = "Exit", ru = "Выход" },
    }

    local title, body, status
    if source_count > 0 then
      title = {
        en = "Urban Chaos Game Files Detected",
        ru = "Найдены файлы игры Urban Chaos",
      }
      body = {
        en = "Choose a clean English source below to copy or extract the original game assets into this folder. Legacy executables, DLLs, and disc copy-protection files are skipped automatically.",
        ru = "Выберите чистый английский источник ниже, чтобы скопировать или распаковать оригинальные ресурсы игры в эту папку. Старые исполняемые файлы, DLL и драйверы дисковой защиты пропускаются автоматически.",
      }
      status = {
        en = table.concat(lines_en, " | "),
        ru = table.concat(lines_ru, " | "),
      }
    else
      title = {
        en = "Urban Chaos Game Files Required",
        ru = "Требуются файлы игры Urban Chaos",
      }
      body = {
        en = "Original English Urban Chaos assets were not found in this folder. Insert an original retail CD (or mount a disc image) for automatic detection, or select an installed Steam, GOG, or unpacked English game folder.\n\nYou can also copy these launcher files directly into an existing clean English Urban Chaos folder for instant launch.",
        ru = "Оригинальные английские файлы Urban Chaos не найдены в этой папке. Вставьте оригинальный диск (или смонтируйте образ) для автоматического обнаружения либо укажите папку с установленной английской версией Steam, GOG или распакованного диска.\n\nВы также можете распаковать файлы OpenChaos прямо в существующую чистую английскую папку игры для мгновенного запуска.",
      }
      status = {
        en = "Waiting for optical disc or folder selection...",
        ru = "Ожидание диска в приводе или выбора папки...",
      }
    end

    local act = bw.ui.wizard_step({
      kind = "info",
      poll_drives = true,
      title = title,
      body = body,
      status = status,
      actions = actions,
    })

    if act == "__drives_changed__" then
      -- Re-scan optical drives on next iteration.
    elseif act == "exit" then
      cancel_setup()
    elseif act == "use_cd" and sources.cd then
      if sources.cd.kind == "iscab" then
        if install_from_iscab_disc(sources.cd.path, sources.cd.hdr_path) then
          return
        end
      else
        if install_from_folder(sources.cd.path) then
          return
        end
      end
    elseif act == "use_steam" and sources.steam_dir then
      if install_from_folder(sources.steam_dir) then
        return
      end
    elseif act == "use_gog" and sources.gog_dir then
      if install_from_folder(sources.gog_dir) then
        return
      end
    elseif act == "pick_folder" then
      local picked = bw.ui.pick_folder({
        en = "Select your English Urban Chaos game or disc folder",
        ru = "Выберите папку с английской версией Urban Chaos или диском",
      })
      if picked then
        if handle_picked_folder(picked) then
          return
        end
      end
    end
  end
end

-- ============================================================================
-- Native Split Localization Discovery & OpenChaos.config.json Sync
-- ============================================================================

local function is_valid_single_component_name(name)
  if type(name) ~= "string" or name == "" or #name > MAX_MOD_NAME_BYTES then
    return false
  end
  if name == "." or string.find(name, "..", 1, true) then
    return false
  end
  for i = 1, #name do
    local b = string.byte(name, i)
    if b < 0x20 or b == string.byte("/") or b == string.byte("\\") or b == string.byte(":") then
      return false
    end
  end
  return true
end

local function trim_whitespace(s)
  if type(s) ~= "string" then
    return ""
  end
  local out = string.gsub(s, "^[%s]+", "")
  out = string.gsub(out, "[%s]+$", "")
  return out
end

local function normalize_config_mod_id(raw)
  local trimmed = trim_whitespace(raw)
  if string.lower(trimmed) == BW_CUSTOM_MOD_ID then
    return ""
  end
  return trimmed
end

local function to_ascii_label(raw, fallback)
  local out = {}
  if type(raw) == "string" then
    for i = 1, #raw do
      local b = string.byte(raw, i)
      if b >= 0x20 and b <= 0x7E then
        out[#out + 1] = string.char(b)
      end
    end
  end
  local cleaned = string.gsub(table.concat(out), "%s+", " ")
  cleaned = string.gsub(cleaned, "^%s+", "")
  cleaned = string.gsub(cleaned, "%s+$", "")
  if cleaned ~= "" then
    return cleaned
  end
  return fallback or "Custom"
end

local function get_openchaos_config_path()
  local ad = bw.env.appdata_dir()
  if type(ad) ~= "string" or ad == "" then
    return nil
  end
  return bw.fs.join(ad, OPENCHAOS_CONFIG_FILENAME)
end

local function table_has_active_translations(table_path)
  local content = bw.fs.read_text(table_path)
  if type(content) ~= "string" or content == "" then
    return false
  end
  -- Strip optional UTF-8 BOM.
  if string.sub(content, 1, 3) == "\239\187\191" then
    content = string.sub(content, 4)
  end

  local pos = 1
  local len = #content
  while pos <= len do
    local nl = string.find(content, "\n", pos, true)
    local line
    if nl then
      line = string.sub(content, pos, nl - 1)
      pos = nl + 1
    else
      line = string.sub(content, pos)
      pos = len + 1
    end
    line = string.gsub(line, "\r$", "")
    if line ~= "" and string.sub(line, 1, 1) ~= "#" then
      local tab1 = string.find(line, "\t", 1, true)
      if tab1 and tab1 > 1 then
        local tab2 = string.find(line, "\t", tab1 + 1, true)
        local val = tab2 and string.sub(line, tab1 + 1, tab2 - 1) or string.sub(line, tab1 + 1)
        if val ~= "" then
          return true
        end
      end
    end
  end
  return false
end

local function scan_localizations_root(root_dir, is_user_root, seen_ids, out_mods)
  if type(root_dir) ~= "string" or root_dir == "" or not bw.fs.is_dir(root_dir) then
    return
  end
  local entries = bw.fs.list_dir(root_dir)
  if type(entries) ~= "table" then
    return
  end

  for i = 1, #entries do
    local entry = entries[i]
    if type(entry) == "table" and type(entry.name) == "string" then
      local mod_id = entry.name
      local mod_low = string.lower(mod_id)
      local mod_dir = bw.fs.join(root_dir, mod_id)
      if mod_low ~= BW_CUSTOM_MOD_ID and bw.fs.is_dir(mod_dir) and not seen_ids[mod_low] then
        -- Appdata root wins on name clash even if broken, matching loc_config.cpp precedence.
        seen_ids[mod_low] = true
        if is_valid_single_component_name(mod_id) then
          local manifest_path = bw.fs.join(mod_dir, MOD_MANIFEST_FILE)
          local j = bw.fs.is_file(manifest_path) and bw.config.read_json(manifest_path) or nil
          if type(j) == "table"
            and type(j.display_name) == "string" and j.display_name ~= ""
            and is_valid_single_component_name(j.table)
            and type(j.codepage) == "string" and j.codepage ~= ""
          then
            local table_path = bw.fs.join(mod_dir, j.table)
            if bw.fs.is_file(table_path) then
              local voice_dir = find_child_ci(mod_dir, VOICE_DIR_NAME, true)
              local has_voice = (j.voice == true) and (voice_dir ~= nil)
              local has_text = table_has_active_translations(table_path)
              out_mods[#out_mods + 1] = {
                id = mod_id,
                dir = mod_dir,
                user_folder = is_user_root,
                display_name = j.display_name,
                table = j.table,
                table_path = table_path,
                codepage = j.codepage,
                voice = (j.voice == true),
                voice_dir = voice_dir,
                has_text = has_text,
                has_voice = has_voice,
              }
            end
          end
        end
      end
    end
  end
end

local function scan_localizations()
  local mods = {}
  local seen_ids = {}

  -- Scan appdata first so user-folder mods win over install-folder mods on ID clash.
  local ad = bw.env.appdata_dir()
  if type(ad) == "string" and ad ~= "" then
    scan_localizations_root(bw.fs.join(ad, LOCALIZATIONS_DIR_NAME), true, seen_ids, mods)
  end
  scan_localizations_root(bw.fs.join(exe_dir, LOCALIZATIONS_DIR_NAME), false, seen_ids, mods)

  table.sort(mods, function(a, b)
    local la = string.lower(a.id)
    local lb = string.lower(b.id)
    if la ~= lb then
      return la < lb
    end
    return a.id < b.id
  end)
  return mods
end

local function find_mod_ci(mods, mod_id)
  if type(mod_id) ~= "string" or mod_id == "" then
    return nil
  end
  local target_low = string.lower(mod_id)
  for i = 1, #mods do
    if string.lower(mods[i].id) == target_low then
      return mods[i]
    end
  end
  return nil
end

local function read_localization_config()
  local cfg_path = get_openchaos_config_path()
  if not cfg_path or not bw.fs.is_file(cfg_path) then
    return "", ""
  end
  local cfg = bw.config.read_json(cfg_path)
  if type(cfg) ~= "table" or type(cfg.localization) ~= "table" then
    return "", ""
  end
  local loc = cfg.localization
  local legacy = (type(loc.mod) == "string") and loc.mod or ""
  -- Match REQ-9 C++ semantics: missing key inherits legacy mod, explicit "" selects English.
  local raw_text = (type(loc.text_mod) == "string") and loc.text_mod or legacy
  local raw_voice = (type(loc.voice_mod) == "string") and loc.voice_mod or legacy
  return normalize_config_mod_id(raw_text), normalize_config_mod_id(raw_voice)
end

local function write_localization_config(new_text, new_voice)
  local cfg_path = get_openchaos_config_path()
  if not cfg_path then
    return false, "OpenChaos appdata directory is unavailable"
  end

  local cfg
  if bw.fs.is_file(cfg_path) then
    cfg = bw.config.read_json(cfg_path)
    if type(cfg) ~= "table" then
      return false, "OpenChaos.config.json exists but could not be parsed as JSON; refusing to overwrite existing settings"
    end
  else
    cfg = {}
  end

  if type(cfg.localization) ~= "table" then
    cfg.localization = {}
  end

  local text_val = normalize_config_mod_id(new_text)
  local voice_val = normalize_config_mod_id(new_voice)

  if string.lower(text_val) == string.lower(voice_val) then
    cfg.localization.mod = text_val
    cfg.localization.text_mod = nil
    cfg.localization.voice_mod = nil
  else
    cfg.localization.mod = text_val
    cfg.localization.text_mod = text_val
    cfg.localization.voice_mod = voice_val
  end

  local ok, err = bw.config.write_json(cfg_path, cfg)
  if not ok then
    return false, tostring(err)
  end
  return true, nil
end

local function resolve_active_localization(mods)
  local raw_text, raw_voice = read_localization_config()

  local cur_text = ""
  local text_mod = nil
  if raw_text ~= "" then
    local found = find_mod_ci(mods, raw_text)
    if found and found.has_text then
      cur_text = found.id
      text_mod = found
    end
  end

  local cur_voice = ""
  local voice_mod = nil
  if raw_voice ~= "" then
    local found = find_mod_ci(mods, raw_voice)
    if found and found.has_voice then
      cur_voice = found.id
      voice_mod = found
    end
  end

  return cur_text, cur_voice, text_mod, voice_mod
end

local function build_display_name_counts(mods)
  local counts = {}
  for i = 1, #mods do
    local key = string.lower(mods[i].display_name)
    counts[key] = (counts[key] or 0) + 1
  end
  return counts
end

local function format_mod_display_label(mod_entry, name_counts)
  if not mod_entry then
    return { en = "Original (English)", ru = "Оригинал (English)" }
  end
  if name_counts and (name_counts[string.lower(mod_entry.display_name)] or 0) > 1 then
    return string.format("%s (%s)", mod_entry.display_name, mod_entry.id)
  end
  return mod_entry.display_name
end

local function is_russian_codepage(codepage)
  if type(codepage) ~= "string" then
    return false
  end
  local low = string.lower(trim_whitespace(codepage))
  return low == "cp1251" or low == "windows-1251"
end

local function detect_launcher_lang()
  local mods = scan_localizations()
  local cur_text, _, text_mod = resolve_active_localization(mods)
  if cur_text ~= "" then
    local low = string.lower(cur_text)
    if string.sub(low, 1, 7) == "russian" then
      return "ru"
    end
    if text_mod and is_russian_codepage(text_mod.codepage) then
      return "ru"
    end
  end
  return bw.env.system_lang()
end

local function build_localization_slots()
  local mods = scan_localizations()
  local _, _, text_mod, voice_mod = resolve_active_localization(mods)
  local name_counts = build_display_name_counts(mods)

  return {
    {
      id = "text",
      label = { en = "Text source", ru = "Источник текста" },
      value = format_mod_display_label(text_mod, name_counts),
      tone = "emerald",
    },
    {
      id = "voice",
      label = { en = "Voice source", ru = "Источник озвучки" },
      value = format_mod_display_label(voice_mod, name_counts),
      tone = "emerald",
    },
  }
end

local function build_localization_items()
  local mods = scan_localizations()
  local cur_text, cur_voice = resolve_active_localization(mods)
  local name_counts = build_display_name_counts(mods)

  local orig_unified = (cur_text == "" and cur_voice == "")
  local items = {
    {
      id = ORIGINAL_VALUE,
      title = { en = "Original (English)", ru = "Оригинал (English)" },
      subtitle = {
        en = "Built-in 1999 English text and voice-over",
        ru = "Оригинальный английский текст и озвучка 1999 года",
      },
      actions = {
        { id = "all",   label = { en = "Use All", ru = "Целиком" }, active = orig_unified },
        { id = "text",  label = { en = "Text",    ru = "Текст"   }, active = (not orig_unified) and (cur_text == "") },
        { id = "voice", label = { en = "Voice",   ru = "Озвучка" }, active = (not orig_unified) and (cur_voice == "") },
      },
    },
  }

  for i = 1, #mods do
    local m = mods[i]
    if m.has_text or m.has_voice then
      local has_all = m.has_text and m.has_voice
      local is_unified = has_all and (cur_text == m.id and cur_voice == m.id)
      local actions = {}

      if has_all then
        actions[#actions + 1] = {
          id = "all",
          label = { en = "Use All", ru = "Целиком" },
          active = is_unified,
        }
      end
      if m.has_text then
        actions[#actions + 1] = {
          id = "text",
          label = { en = "Text", ru = "Текст" },
          active = (not is_unified) and (cur_text == m.id),
        }
      end
      if m.has_voice then
        actions[#actions + 1] = {
          id = "voice",
          label = { en = "Voice", ru = "Озвучка" },
          active = (not is_unified) and (cur_voice == m.id),
        }
      end

      local cap_en, cap_ru
      if m.has_text and m.has_voice then
        cap_en = "Text + Voice"
        cap_ru = "Текст + озвучка"
      elseif m.has_text then
        cap_en = "Text only"
        cap_ru = "Только текст"
      else
        cap_en = "Voice only"
        cap_ru = "Только озвучка"
      end

      local loc_hint = m.user_folder
        and ("AppData/" .. LOCALIZATIONS_DIR_NAME .. "/" .. m.id)
        or (LOCALIZATIONS_DIR_NAME .. "/" .. m.id)

      items[#items + 1] = {
        id = m.id,
        title = format_mod_display_label(m, name_counts),
        subtitle = {
          en = cap_en .. " | " .. loc_hint,
          ru = cap_ru .. " | " .. loc_hint,
        },
        actions = actions,
      }
    end
  end

  return items
end

local function handle_localization_item_action(item_id, action_id)
  local mods = scan_localizations()
  local cur_text, cur_voice = resolve_active_localization(mods)

  local target_id = ""
  local target_mod = nil
  if item_id ~= ORIGINAL_VALUE then
    target_mod = find_mod_ci(mods, item_id)
    if not target_mod then
      error("Localization mod is no longer available: " .. tostring(item_id))
    end
    target_id = target_mod.id
  end

  local new_text = cur_text
  local new_voice = cur_voice

  if action_id == "all" then
    if target_mod and not (target_mod.has_text and target_mod.has_voice) then
      error("Selected mod does not provide both text and voice: " .. target_id)
    end
    new_text = target_id
    new_voice = target_id
  elseif action_id == "text" then
    if target_mod and not target_mod.has_text then
      error("Selected mod does not provide text translations: " .. target_id)
    end
    new_text = target_id
  elseif action_id == "voice" then
    if target_mod and not target_mod.has_voice then
      error("Selected mod does not provide voice-over files: " .. target_id)
    end
    new_voice = target_id
  else
    error("Unknown localization action: " .. tostring(action_id))
  end

  local ok, err = write_localization_config(new_text, new_voice)
  if not ok then
    error("Failed saving localization configuration: " .. tostring(err))
  end
end

-- ============================================================================
-- Achievements Showcase (Synced Catalog + Active Mod UTF-8 TSV + Atlas Crops)
-- ============================================================================

local function popcount32(mask)
  if type(mask) ~= "number" or mask <= 0 then
    return 0
  end
  local v = math.floor(mask) & 0xFFFFFFFF
  local count = 0
  while v ~= 0 do
    v = v & (v - 1)
    count = count + 1
  end
  return count
end

local function unescape_tsv_field(raw)
  if not string.find(raw, "\\", 1, true) then
    return raw
  end
  local out = {}
  local i = 1
  local n = #raw
  while i <= n do
    local ch = string.sub(raw, i, i)
    if ch == "\\" then
      if i + 1 > n then
        return nil
      end
      local esc = string.sub(raw, i + 1, i + 1)
      if esc == "\\" then
        out[#out + 1] = "\\"
        i = i + 2
      elseif esc == "t" then
        out[#out + 1] = "\t"
        i = i + 2
      elseif esc == "r" then
        out[#out + 1] = "\r"
        i = i + 2
      elseif esc == "n" then
        out[#out + 1] = "\n"
        i = i + 2
      elseif esc == "x" then
        local hex = string.sub(raw, i + 2, i + 3)
        local byte = (#hex == 2 and string.match(hex, "^%x%x$")) and tonumber(hex, 16) or nil
        if not byte or byte < 0x20 then
          return nil
        end
        out[#out + 1] = string.char(byte)
        i = i + 4
      else
        return nil
      end
    else
      out[#out + 1] = ch
      i = i + 1
    end
  end
  return table.concat(out)
end

local function load_loc_tsv_tables(table_path)
  local content = bw.fs.read_text(table_path)
  if type(content) ~= "string" or content == "" then
    return nil
  end
  -- Strip optional UTF-8 BOM.
  if string.sub(content, 1, 3) == "\239\187\191" then
    content = string.sub(content, 4)
  end

  local tables = {
    own = {},
    any = {},
    sty = {},
  }

  local pos = 1
  local len = #content
  while pos <= len do
    local nl = string.find(content, "\n", pos, true)
    local line
    if nl then
      line = string.sub(content, pos, nl - 1)
      pos = nl + 1
    else
      line = string.sub(content, pos)
      pos = len + 1
    end
    line = string.gsub(line, "\r$", "")

    if line ~= "" and string.sub(line, 1, 1) ~= "#" then
      local tab1 = string.find(line, "\t", 1, true)
      if tab1 and tab1 > 1 then
        local tab2 = string.find(line, "\t", tab1 + 1, true)
        local tab3 = tab2 and string.find(line, "\t", tab2 + 1, true) or nil
        if not tab3 then
          local raw_key = string.sub(line, 1, tab1 - 1)
          local raw_val = tab2 and string.sub(line, tab1 + 1, tab2 - 1) or string.sub(line, tab1 + 1)
          local raw_ctx = tab2 and trim_whitespace(string.sub(line, tab2 + 1)) or ""

          local ctx = nil
          if raw_ctx == "" then
            ctx = "any"
          elseif raw_ctx == "own" or raw_ctx == "sty" then
            ctx = raw_ctx
          end

          if ctx and raw_key ~= "" and raw_val ~= "" then
            local key = unescape_tsv_field(raw_key)
            local val = unescape_tsv_field(raw_val)
            if key and key ~= "" and val then
              -- First-row-wins matches loc_table.cpp try_emplace semantics.
              if tables[ctx][key] == nil then
                tables[ctx][key] = val
              end
            end
          end
        end
      end
    end
  end

  return tables
end

local function translate_own(tables, text)
  if not tables or type(text) ~= "string" or text == "" then
    return text
  end
  return tables.own[text] or tables.any[text] or text
end

local function translate_mission_piece(tables, piece)
  if not tables or type(piece) ~= "string" or piece == "" then
    return piece
  end
  return tables.own[piece] or tables.any[piece] or tables.sty[piece] or piece
end

local function translate_mission_label(tables, label)
  if not tables or type(label) ~= "string" or label == "" then
    return label
  end
  local direct = tables.own[label] or tables.any[label] or tables.sty[label]
  if direct then
    return direct
  end
  if not string.find(label, " / ", 1, true) then
    return label
  end
  local parts = {}
  local pos = 1
  while true do
    local sep = string.find(label, " / ", pos, true)
    if sep then
      parts[#parts + 1] = translate_mission_piece(tables, string.sub(label, pos, sep - 1))
      pos = sep + 3
    else
      parts[#parts + 1] = translate_mission_piece(tables, string.sub(label, pos))
      break
    end
  end
  return table.concat(parts, " / ")
end

local function load_achievements_view()
  local catalog_path = bw.fs.join(script_dir, ACHIEVEMENTS_CATALOG_FILE)
  local catalog_json = bw.fs.is_file(catalog_path) and bw.config.read_json(catalog_path) or nil
  if type(catalog_json) ~= "table" or type(catalog_json.achievements) ~= "table" then
    bw.ui.log("achievements: catalog missing or invalid at " .. tostring(catalog_path))
    return { unlocked = 0, total = 0, items = {} }
  end

  local state_map = {}
  local ad = bw.env.appdata_dir()
  if type(ad) == "string" and ad ~= "" then
    local state_path = bw.fs.join(ad, ACHIEVEMENTS_STATE_FILE)
    if bw.fs.is_file(state_path) then
      local state_json = bw.config.read_json(state_path)
      if type(state_json) == "table" and type(state_json.achievements) == "table" then
        state_map = state_json.achievements
      end
    end
  end

  -- Translate achievement strings ONLY when an active text_mod is configured.
  -- When text_mod == "", strictly keep English catalog strings (zero bundled RU fallback).
  local loc_tables = nil
  local mods = scan_localizations()
  local cur_text, _, text_mod = resolve_active_localization(mods)
  if cur_text ~= "" and text_mod and bw.fs.is_file(text_mod.table_path) then
    loc_tables = load_loc_tsv_tables(text_mod.table_path)
  end

  local has_atlas = bw.fs.is_file(bw.fs.join(script_dir, ACHIEVEMENTS_ATLAS_FILE))
  local entries = catalog_json.achievements
  local items = {}
  local unlocked_total = 0

  for i = 1, #entries do
    local entry = entries[i]
    if type(entry) == "table" and type(entry.id) == "string" and entry.id ~= "" then
      local rec = state_map[entry.id]
      local unlocked = (type(rec) == "table" and rec.unlocked == true)
      if unlocked then
        unlocked_total = unlocked_total + 1
      end

      local progress_max = (type(entry.progress_max) == "number" and entry.progress_max >= 1)
        and math.floor(entry.progress_max)
        or 1
      local raw_progress = (type(rec) == "table" and type(rec.progress) == "number")
        and math.floor(rec.progress)
        or 0
      local mask_pop = (type(rec) == "table" and type(rec.mask) == "number")
        and popcount32(rec.mask)
        or 0
      local progress = math.max(raw_progress, mask_pop)
      if unlocked and progress < progress_max then
        progress = progress_max
      end
      if progress < 0 then
        progress = 0
      elseif progress > progress_max then
        progress = progress_max
      end

      local unlocked_at = nil
      if unlocked and type(rec) == "table" and type(rec.unlocked_unix) == "number" and rec.unlocked_unix > 0 then
        unlocked_at = math.floor(rec.unlocked_unix)
      end

      local item_tabs = { "all" }
      if entry.category == "missions" then
        item_tabs[#item_tabs + 1] = "missions"
      else
        item_tabs[#item_tabs + 1] = "general"
      end
      if unlocked then
        item_tabs[#item_tabs + 1] = "unlocked"
      end

      local tag_text
      if type(entry.mission_label) == "string" and entry.mission_label ~= "" then
        tag_text = translate_mission_label(loc_tables, entry.mission_label)
      else
        tag_text = translate_own(loc_tables, "General")
      end

      local icon = nil
      if has_atlas and type(entry.icon_index) == "number" and entry.icon_index >= 0 then
        local icon_idx = math.floor(entry.icon_index)
        local col = icon_idx % ACHIEVEMENTS_ATLAS_COLS
        local row = math.floor(icon_idx / ACHIEVEMENTS_ATLAS_COLS)
          + (unlocked and 0 or ACHIEVEMENTS_ATLAS_LOCKED_ROW_OFFSET)
        icon = {
          atlas = ACHIEVEMENTS_ATLAS_FILE,
          x = col * ACHIEVEMENTS_ATLAS_CELL_PX,
          y = row * ACHIEVEMENTS_ATLAS_CELL_PX,
          w = ACHIEVEMENTS_ATLAS_CELL_PX,
          h = ACHIEVEMENTS_ATLAS_CELL_PX,
        }
      end

      items[#items + 1] = {
        id = entry.id,
        title = translate_own(loc_tables, entry.title_en or entry.id),
        desc = translate_own(loc_tables, entry.hint_en or ""),
        tag = tag_text,
        tabs = item_tabs,
        unlocked = unlocked,
        unlocked_at = unlocked_at,
        progress = progress,
        max = progress_max,
        icon = icon,
      }
    end
  end

  return {
    unlocked = unlocked_total,
    total = #items,
    items = items,
  }
end

-- ============================================================================
-- Voice-Only Audio Import Action (Localizations Content Manager)
-- ============================================================================

local function sanitize_ascii_slug_part(raw)
  if type(raw) ~= "string" then
    return "imported"
  end
  local spaced = string.gsub(raw, "([%l%d])(%u)", "%1_%2")
  spaced = string.gsub(spaced, "(%u+)(%u%l)", "%1_%2")
  local lower = string.lower(spaced)
  local slug = string.gsub(lower, "[^a-z0-9]+", "_")
  slug = string.gsub(slug, "^_+", "")
  slug = string.gsub(slug, "_+$", "")
  if slug == "" then
    return "imported"
  end
  return slug
end

local function slug_exists_in_root(loc_dir, slug)
  if not bw.fs.is_dir(loc_dir) then
    return false
  end
  if bw.fs.exists(bw.fs.join(loc_dir, slug)) then
    return true
  end
  local entries = bw.fs.list_dir(loc_dir)
  if type(entries) ~= "table" then
    return false
  end
  local target_low = string.lower(slug)
  for i = 1, #entries do
    local e = entries[i]
    if type(e) == "table" and type(e.name) == "string" and string.lower(e.name) == target_low then
      return true
    end
  end
  return false
end

local function slug_exists_in_localizations(slug)
  if slug_exists_in_root(bw.fs.join(exe_dir, LOCALIZATIONS_DIR_NAME), slug) then
    return true
  end
  local ad = bw.env.appdata_dir()
  if type(ad) == "string" and ad ~= "" then
    if slug_exists_in_root(bw.fs.join(ad, LOCALIZATIONS_DIR_NAME), slug) then
      return true
    end
  end
  return false
end

local function allocate_unique_voice_slug(raw_source_name)
  local part = sanitize_ascii_slug_part(raw_source_name)
  local base = "voice_" .. part
  if #base > MAX_VOICE_SLUG_LEN then
    base = string.gsub(string.sub(base, 1, MAX_VOICE_SLUG_LEN), "_+$", "")
  end
  if base == "" or base == "voice" then
    base = "voice_imported"
  end

  if not slug_exists_in_localizations(base) then
    return base, 1
  end

  local n = 2
  while n < 1000 do
    local suffix = "_" .. tostring(n)
    local prefix_max = MAX_VOICE_SLUG_LEN - #suffix
    local prefix = string.gsub(string.sub(base, 1, prefix_max), "_+$", "")
    local candidate = prefix .. suffix
    if not slug_exists_in_localizations(candidate) then
      return candidate, n
    end
    n = n + 1
  end
  return base .. "_" .. tostring(os.time()), n
end

local function build_voice_display_name(raw_label, slug, dedup_index)
  local ascii = to_ascii_label(raw_label, slug)
  local suffix = (dedup_index and dedup_index > 1) and (" #" .. tostring(dedup_index)) or ""
  local prefix = "Voice: "
  local max_core = MAX_VOICE_DISPLAY_NAME_LEN - #prefix - #suffix
  if max_core < 4 then
    max_core = 4
  end
  if #ascii > max_core then
    ascii = string.gsub(string.sub(ascii, 1, max_core), "%s+$", "")
  end
  return prefix .. ascii .. suffix
end

local function basename_of_path(path)
  if type(path) ~= "string" or path == "" then
    return ""
  end
  local norm = string.gsub(path, "\\", "/")
  norm = string.gsub(norm, "/+$", "")
  local last = string.match(norm, "([^/]+)$") or ""
  -- Ignore bare Windows drive letters like "E:" as a source name.
  if string.match(last, "^%a:$") then
    return ""
  end
  return last
end

local function collect_voice_candidate_groups(groups)
  local audio_groups = {}
  local lang_groups = {}
  local non_empty_groups = {}

  if type(groups) == "table" then
    for i = 1, #groups do
      local g = groups[i]
      if type(g) == "table" and type(g.name) == "string" and (g.files or 0) > 0 then
        non_empty_groups[#non_empty_groups + 1] = g
        local tokens = tokenize_group_name(g.name)
        local is_audio = false
        local has_local = false
        local has_media = false
        for ti = 1, #tokens do
          local tok = tokens[ti]
          if VOICE_GROUP_TOKENS[tok] then
            is_audio = true
          end
          if tok == "local" then
            has_local = true
          elseif tok == "media" then
            has_media = true
          end
        end
        if has_local and has_media then
          is_audio = true
        end

        if is_audio then
          audio_groups[#audio_groups + 1] = g
        else
          local lang_kind = classify_group_tokens(tokens)
          if lang_kind == "english" or lang_kind == "other_lang" then
            lang_groups[#lang_groups + 1] = g
          end
        end
      end
    end
  end

  if #audio_groups > 0 then
    return audio_groups, false
  end
  if #lang_groups > 0 then
    return lang_groups, true
  end
  return non_empty_groups, true
end

local function detect_voice_optical_drives()
  local found = {}
  local drives = bw.env.drives()
  if type(drives) ~= "table" then
    return found
  end
  for i = 1, #drives do
    local d = drives[i]
    if type(d) == "table" and d.kind == "cdrom" and d.ready == true and type(d.path) == "string" then
      local hdr_path = find_child_ci(d.path, "data1.hdr", false)
      if hdr_path and bw.unpack.is_iscab(hdr_path) then
        found[#found + 1] = {
          kind = "iscab",
          path = d.path,
          hdr_path = hdr_path,
          label = d.label or "",
        }
      elseif find_child_ci(d.path, "talk2", true) or find_child_ci(d.path, "bink", true) then
        found[#found + 1] = {
          kind = "folder",
          path = d.path,
          label = d.label or "",
        }
      end
      if #found >= MAX_OPTICAL_VOICE_DRIVES then
        break
      end
    end
  end
  return found
end

local function dir_has_loose_voice_dirs(dir)
  return find_child_ci(dir, "talk2", true) ~= nil or find_child_ci(dir, "bink", true) ~= nil
end

local function resolve_voice_source_dir(picked)
  if type(picked) ~= "string" or picked == "" or not bw.fs.is_dir(picked) then
    return nil
  end
  local hdr_path = find_child_ci(picked, "data1.hdr", false)
  if hdr_path and bw.unpack.is_iscab(hdr_path) then
    return { kind = "iscab", path = picked, hdr_path = hdr_path }
  end
  if dir_has_loose_voice_dirs(picked) then
    return { kind = "folder", path = picked }
  end

  local voice_sub = find_child_ci(picked, VOICE_DIR_NAME, true)
  if voice_sub and dir_has_loose_voice_dirs(voice_sub) then
    return { kind = "folder", path = voice_sub }
  end

  local nested = find_child_ci(picked, "Urban Chaos", true)
  if nested then
    local nested_hdr = find_child_ci(nested, "data1.hdr", false)
    if nested_hdr and bw.unpack.is_iscab(nested_hdr) then
      return { kind = "iscab", path = nested, hdr_path = nested_hdr }
    end
    if dir_has_loose_voice_dirs(nested) then
      return { kind = "folder", path = nested }
    end
  end

  return nil
end

local function show_voice_import_error(title_en, title_ru, msg_en, msg_ru)
  bw.ui.wizard_step({
    kind = "error",
    title = { en = title_en, ru = title_ru },
    body = { en = msg_en, ru = msg_ru },
    actions = {
      { id = "back", label = { en = "Back", ru = "Назад" }, primary = true },
    },
  })
end

local function pick_iscab_voice_group(candidates, is_fallback)
  if #candidates == 1 then
    return candidates[1].name
  end

  local actions = {}
  local lines_en = {}
  local lines_ru = {}
  for i = 1, #candidates do
    local g = candidates[i]
    local mb = (g.bytes or 0) / BYTES_PER_MIB
    actions[#actions + 1] = {
      id = "grp_" .. tostring(i),
      label = g.name,
      primary = (i == 1),
    }
    lines_en[#lines_en + 1] = string.format("%s (%d files, %.1f MB)", g.name, g.files or 0, mb)
    lines_ru[#lines_ru + 1] = string.format("%s (%d файлов, %.1f МБ)", g.name, g.files or 0, mb)
  end
  actions[#actions + 1] = {
    id = "back",
    label = { en = "Back", ru = "Назад" },
  }

  local body_en = is_fallback
    and "No dedicated audio-only group name was recognized in this archive. Choose the group that holds spoken dialogue (usually the larger media or language group with talk2/ or bink/ audio, rather than small interface/text groups)."
    or "Multiple audio or language groups were found in this disc archive. Choose which group's speech and cutscene audio to import as a voice-only mod."
  local body_ru = is_fallback
    and "В этом архиве не нашлось группы с явным звуковым названием. Выберите группу, содержащую речевую озвучку (обычно это более крупная медиа- или языковая группа с файлами talk2/ или bink/, а не небольшая группа текста/интерфейса)."
    or "В архиве диска найдено несколько звуковых или языковых групп. Выберите группу, озвучку из которой нужно импортировать как отдельный голосовой мод."

  local act = bw.ui.wizard_step({
    kind = "info",
    title = {
      en = "Select Audio Group to Import",
      ru = "Выберите звуковую группу для импорта",
    },
    body = {
      en = body_en,
      ru = body_ru,
    },
    status = {
      en = table.concat(lines_en, " | "),
      ru = table.concat(lines_ru, " | "),
    },
    actions = actions,
  })

  if act == "back" then
    return nil
  end
  local idx = tonumber(string.match(act or "", "^grp_(%d+)$"))
  if idx and candidates[idx] then
    return candidates[idx].name
  end
  return nil
end

local function finalize_voice_only_mod(mod_dir, slug, display_name, stats)
  local table_path = bw.fs.join(mod_dir, DEFAULT_TABLE_FILE)
  local t_ok, t_err = bw.fs.write_text(table_path, "# Voice-only localization (imported by BWLauncher)\n")
  if not t_ok then
    bw.fs.remove_dir(mod_dir)
    show_voice_import_error(
      "Voice Import Failed",
      "Ошибка импорта озвучки",
      "Could not write strings.tsv: " .. tostring(t_err),
      "Не удалось записать strings.tsv: " .. tostring(t_err)
    )
    return false
  end

  local manifest_obj = {
    display_name = display_name,
    table = DEFAULT_TABLE_FILE,
    codepage = DEFAULT_CODEPAGE,
    voice = true,
  }
  local m_ok, m_err = bw.config.write_json(bw.fs.join(mod_dir, MOD_MANIFEST_FILE), manifest_obj)
  if not m_ok then
    bw.fs.remove_dir(mod_dir)
    show_voice_import_error(
      "Voice Import Failed",
      "Ошибка импорта озвучки",
      "Could not write mod.json: " .. tostring(m_err),
      "Не удалось записать mod.json: " .. tostring(m_err)
    )
    return false
  end

  local files_count = (type(stats) == "table" and stats.files) or 0
  local mb = ((type(stats) == "table" and stats.bytes) or 0) / BYTES_PER_MIB
  bw.ui.log(string.format(
    "Imported voice-only mod '%s' (%s): %d files (%.1f MB)",
    slug,
    display_name,
    files_count,
    mb
  ))

  bw.ui.wizard_step({
    kind = "info",
    title = {
      en = "Voice-Over Imported",
      ru = "Озвучка импортирована",
    },
    body = {
      en = string.format(
        "Voice-over files were imported into localizations/%s as '%s'. You can now select its Voice button in Localizations.",
        slug,
        display_name
      ),
      ru = string.format(
        "Файлы озвучки импортированы в папку localizations/%s под именем '%s'. Теперь её можно выбрать кнопкой «Озвучка» в меню «Локализации».",
        slug,
        display_name
      ),
    },
    status = {
      en = string.format("Imported %d audio files (%.1f MB)", files_count, mb),
      ru = string.format("Импортировано аудиофайлов: %d (%.1f МБ)", files_count, mb),
    },
    actions = {
      { id = "done", label = { en = "Done", ru = "Готово" }, primary = true },
    },
  })
  return true
end

local function import_voice_from_iscab(hdr_path)
  bw.ui.progress(0, 1, {
    en = "Inspecting InstallShield archive header...",
    ru = "Анализ заголовка архива InstallShield...",
  })
  local info, info_err = bw.unpack.iscab_info(hdr_path)
  if not info then
    show_voice_import_error(
      "Archive Read Failed",
      "Не удалось прочитать архив",
      "Could not inspect data1.hdr: " .. tostring(info_err),
      "Не удалось прочитать data1.hdr: " .. tostring(info_err)
    )
    return false
  end

  local candidates, is_fallback = collect_voice_candidate_groups(info.groups)
  if #candidates == 0 then
    show_voice_import_error(
      "No Audio Files Found",
      "Аудиофайлы не найдены",
      "This archive does not contain any non-empty file groups to import.",
      "Этот архив не содержит непустых файловых групп для импорта."
    )
    return false
  end
  local chosen_group = pick_iscab_voice_group(candidates, is_fallback)
  if not chosen_group then
    return false
  end

  local slug, dedup_idx = allocate_unique_voice_slug(chosen_group)
  local display_name = build_voice_display_name(chosen_group, slug, dedup_idx)

  local mod_dir = bw.fs.join(exe_dir, LOCALIZATIONS_DIR_NAME, slug)
  local voice_dst = bw.fs.join(mod_dir, VOICE_DIR_NAME)
  local mk_ok, mk_err = bw.fs.mkdir_all(voice_dst)
  if not mk_ok then
    show_voice_import_error(
      "Voice Import Failed",
      "Ошибка импорта озвучки",
      "Could not create target folder: " .. tostring(mk_err),
      "Не удалось создать папку назначения: " .. tostring(mk_err)
    )
    return false
  end

  local opts = {
    groups = { chosen_group },
    include = VOICE_IMPORT_INCLUDES,
    on_progress = make_progress_callback("Importing voice", "Импорт озвучки"),
  }

  local stats, err = bw.unpack.iscab(hdr_path, voice_dst, opts)
  if not stats then
    bw.fs.remove_dir(mod_dir)
    show_voice_import_error(
      "Extraction Failed",
      "Ошибка распаковки",
      "Could not extract voice files from archive: " .. tostring(err),
      "Не удалось распаковать файлы озвучки из архива: " .. tostring(err)
    )
    return false
  end

  if (stats.files or 0) <= 0 then
    bw.fs.remove_dir(mod_dir)
    show_voice_import_error(
      "No Audio Files Found",
      "Аудиофайлы не найдены",
      "The selected archive group did not contain any talk2/, data/sfx/1622/, or bink/ audio files.",
      "Выбранная группа архива не содержит аудиофайлов в папках talk2/, data/sfx/1622/ или bink/."
    )
    return false
  end

  return finalize_voice_only_mod(mod_dir, slug, display_name, stats)
end

local function import_voice_from_folder(src_dir, source_label)
  local slug_seed = (type(source_label) == "string" and source_label ~= "")
    and source_label
    or basename_of_path(src_dir)
  local slug, dedup_idx = allocate_unique_voice_slug(slug_seed)
  local display_name = build_voice_display_name(slug_seed, slug, dedup_idx)

  local mod_dir = bw.fs.join(exe_dir, LOCALIZATIONS_DIR_NAME, slug)
  local voice_dst = bw.fs.join(mod_dir, VOICE_DIR_NAME)
  local mk_ok, mk_err = bw.fs.mkdir_all(voice_dst)
  if not mk_ok then
    show_voice_import_error(
      "Voice Import Failed",
      "Ошибка импорта озвучки",
      "Could not create target folder: " .. tostring(mk_err),
      "Не удалось создать папку назначения: " .. tostring(mk_err)
    )
    return false
  end

  local stats, err = bw.unpack.copy_dir(src_dir, voice_dst, {
    include = VOICE_IMPORT_INCLUDES,
    on_progress = make_progress_callback("Importing voice", "Импорт озвучки"),
  })
  if not stats then
    bw.fs.remove_dir(mod_dir)
    show_voice_import_error(
      "Voice Copy Failed",
      "Ошибка копирования озвучки",
      "Could not copy voice files from folder: " .. tostring(err),
      "Не удалось скопировать файлы озвучки из папки: " .. tostring(err)
    )
    return false
  end

  if (stats.files or 0) <= 0 then
    bw.fs.remove_dir(mod_dir)
    show_voice_import_error(
      "No Audio Files Found",
      "Аудиофайлы не найдены",
      "The selected folder did not contain any files under talk2/, data/sfx/1622/, or bink/.",
      "Выбранная папка не содержит файлов в подпапках talk2/, data/sfx/1622/ или bink/."
    )
    return false
  end

  return finalize_voice_only_mod(mod_dir, slug, display_name, stats)
end

local function run_import_voice_wizard()
  while true do
    local optical = detect_voice_optical_drives()
    local actions = {}
    local lines_en = {}
    local lines_ru = {}

    for i = 1, #optical do
      local d = optical[i]
      local desc = (d.label ~= "") and string.format("%s (%s)", d.path, d.label) or d.path
      lines_en[#lines_en + 1] = "Disc detected: " .. desc
      lines_ru[#lines_ru + 1] = "Обнаружен диск: " .. desc
      actions[#actions + 1] = {
        id = "cd_" .. tostring(i),
        label = { en = "Import from " .. d.path, ru = "С диска " .. d.path },
        primary = (i == 1),
      }
    end

    actions[#actions + 1] = {
      id = "pick_folder",
      label = { en = "Browse for folder...", ru = "Выбрать папку..." },
      primary = (#optical == 0),
    }
    actions[#actions + 1] = {
      id = "back",
      label = { en = "Back", ru = "Назад" },
    }

    local status
    if #optical > 0 then
      status = {
        en = table.concat(lines_en, " | "),
        ru = table.concat(lines_ru, " | "),
      }
    else
      status = {
        en = "Insert a disc or choose a folder containing talk2/, bink/, or data1.hdr.",
        ru = "Вставьте диск или выберите папку с talk2/, bink/ или data1.hdr.",
      }
    end

    local act = bw.ui.wizard_step({
      kind = "info",
      poll_drives = true,
      title = {
        en = "Import Voice-Over from Edition",
        ru = "Импорт озвучки с другого издания",
      },
      body = {
        en = "Extract spoken audio (talk2/, data/sfx/1622/, bink/) from another disc or unpacked Urban Chaos folder into a standalone voice-only localization mod. Your clean English base files are never modified.",
        ru = "Извлеките файлы озвучки (talk2/, data/sfx/1622/, bink/) с другого диска или из распакованной папки Urban Chaos в отдельный голосовой мод. Чистая английская база игры при этом не затрагивается.",
      },
      status = status,
      actions = actions,
    })

    if act == "__drives_changed__" then
      -- Re-scan optical drives on next iteration.
    elseif act == "back" then
      return
    elseif act == "pick_folder" then
      local picked = bw.ui.pick_folder({
        en = "Select a disc or game folder containing voice-over files",
        ru = "Выберите диск или папку с файлами озвучки",
      })
      if picked then
        local resolved = resolve_voice_source_dir(picked)
        if not resolved then
          show_voice_import_error(
            "Voice Files Not Found",
            "Файлы озвучки не найдены",
            "The selected folder does not contain data1.hdr or talk2/ / bink/ audio directories.",
            "В выбранной папке не найден архив data1.hdr и отсутствуют папки озвучки talk2/ или bink/."
          )
        elseif resolved.kind == "iscab" then
          if import_voice_from_iscab(resolved.hdr_path) then
            return
          end
        else
          if import_voice_from_folder(resolved.path, basename_of_path(picked)) then
            return
          end
        end
      end
    else
      local cd_idx = tonumber(string.match(act or "", "^cd_(%d+)$"))
      if cd_idx and optical[cd_idx] then
        local d = optical[cd_idx]
        if d.kind == "iscab" then
          if import_voice_from_iscab(d.hdr_path) then
            return
          end
        else
          if import_voice_from_folder(d.path, d.label) then
            return
          end
        end
      end
    end
  end
end

-- ============================================================================
-- Manifest
-- ============================================================================

-- Show Russian localization extra whenever OS language is Russian OR active launcher language is Russian.
local ru_localization_extra_lang = (bw.env.system_lang() == "ru") and "all" or "ru"

return {
  id = "urban-chaos-bw",
  title = "URBAN CHAOS",
  window_title = "Urban Chaos: Basov Works",
  version = "1.0.2-gd.22",
  min_launcher_version = "1.12.0",

  detect_lang = function()
    return detect_launcher_lang()
  end,
  lang_switcher = true,
  languages = { "en", "ru" },

  backdrop = "backdrop.jpg",
  appdata_dir = "OpenChaos",
  news = true,
  autostart_option = false,

  update = {
    repo = "GamesDevProjects/UrbanChaos-BW",
    asset = {
      windows = "OpenChaos-v*-windows-x64.zip",
    },
    install_root = ".",
    preserve = {
      "config.ini",
    },
  },

  about = {
    edition = function()
      if bw.env.lang() == "ru" then
        return "Оригинал EN · 1999"
      end
      return "Retail EN · 1999"
    end,
    description = {
      en = {
        "OpenChaos modernization by Alexander Basov's workshop (Basov Works), built on top of the open-source Urban Chaos engine and your own clean English 1999 retail assets.",
        "Includes a 64-bit OpenGL renderer, unified in-game Settings menu with configurable FOV and ultrawide support, full keyboard and mouse key rebinding, authentic 1999 Classic controls, 41 achievements, in-mission quick saves, Extra Missions, restored dialogues, and non-destructive localization mods.",
      },
      ru = {
        "Модернизация OpenChaos от мастерской Александра Басова (Basov Works) на базе открытого движка Urban Chaos и вашей чистой оригинальной английской копии 1999 года.",
        "Включает 64-битный OpenGL-рендер, единое меню настроек с FOV и поддержкой ультрашироких экранов, переназначение клавиш и классическое управление 1999 года, 41 достижение, быстрые сохранения в миссиях, дополнительные миссии, восстановленные диалоги и модульные локализации.",
      },
    },
    footer = {
      en = "Requires a legally owned English copy of Urban Chaos",
      ru = "Требуется лицензионная английская копия Urban Chaos",
    },
    links = {
      { label = "GitHub", url = URL_GITHUB_REPO },
      { label = "YouTube", url = URL_YOUTUBE },
      { label = "Boosty", url = URL_BOOSTY },
      { label = "Basov Works", url = URL_BASOV_WORKS },
    },
  },

  modes = {
    {
      id = "edition",
      label = "Urban Chaos",
      badge = "BW EDITION",
      style = "amber",
      primary = true,
      hint = {
        en = "64-bit OpenChaos modernization with settings menu, key rebinding, achievements, and extra missions",
        ru = "64-битная модернизация OpenChaos: меню настроек, переназначение клавиш, достижения и доп. миссии",
      },
      description = {
        en = "Full Basov Works modernization of Urban Chaos (1999) running natively on modern Windows with restored campaign scenes, authentic melee combat, and optional Classic 1999 controls.",
        ru = "Полная модернизация Urban Chaos (1999) от Basov Works для современной Windows с восстановленными сценами кампании, оригинальной боевой системой и классическим управлением 1999 года.",
      },
      features = {
        en = {
          "64-bit OpenGL renderer with unlocked framerate, ultrawide support, configurable FOV, and unified Settings menu",
          "Full keyboard and mouse key rebinding, authentic 1999 Classic controls, and Xbox / DualSense support",
          "41 curated achievements, in-mission quick saves, Extra Missions (63 cut levels + custom campaigns), and restored dialogues",
          "Non-destructive localization mod system with custom fonts and full voice-over support",
        },
        ru = {
          "64-битный OpenGL-рендер, разблокированный FPS, ультраширокие экраны, настройка FOV и единое меню настроек",
          "Полное переназначение клавиш и мыши, оригинальная раскладка 1999 года, поддержка геймпадов Xbox и DualSense",
          "41 достижение, быстрые сохранения в миссиях, 63 вырезанных уровня, пользовательские кампании и восстановленные диалоги",
          "Чистая система модов локализации с поддержкой пользовательских шрифтов и полной озвучки",
        },
      },
    },
  },

  extras = {
    label = {
      en = "Additional Materials",
      ru = "Дополнительные материалы",
    },
    title = {
      en = "Additional Materials",
      ru = "Дополнительные материалы",
    },
    description = {
      en = "Companion maps, mission editors, and community resources for Urban Chaos.",
      ru = "Интерактивные карты, редакторы миссий и дополнительные материалы для Urban Chaos.",
    },
    sections = {
      {
        items = {
          {
            title = {
              en = "Interactive Mission Maps",
              ru = "Интерактивные карты миссий",
            },
            desc = {
              en = "All 33 campaign missions with characters, dialogues, weapons, vehicles, and hidden badges.",
              ru = "Все 33 миссии кампании: персонажи, диалоги, оружие, транспорт и скрытые значки.",
            },
            url = URL_MISSION_MAPS,
            lang = "all",
          },
          {
            title = {
              en = "OpenChaos Block Editor",
              ru = "Редактор OpenChaos Block Editor",
            },
            desc = {
              en = "Lightweight 3D block editor for creating custom Extra Missions and campaign packs.",
              ru = "Лёгкий 3D-редактор блоков для быстрого создания пользовательских миссий и кампаний.",
            },
            url = URL_BLOCK_EDITOR,
            lang = "all",
          },
          {
            title = {
              en = "Russian Localization & Voice-Over",
              ru = "Русская локализация и озвучка",
            },
            desc = {
              en = "Clean Russian translation and full voice-over mod built specifically for OpenChaos.",
              ru = "Чистый русский перевод и полная озвучка, собранные специально для OpenChaos.",
            },
            url = URL_RU_LOCALIZATION,
            lang = ru_localization_extra_lang,
          },
        },
      },
      {
        title = {
          en = "Community",
          ru = "Сообщество",
        },
        items = {
          {
            title = {
              en = "Darcis Shield",
              ru = "Редактор Darcis Shield",
            },
            desc = {
              en = "Full-featured Urban Chaos modding suite for storyboards, maps, lighting, and custom worlds.",
              ru = "Полнофункциональный набор инструментов моддинга: кампании, карты, свет и миры.",
            },
            url = URL_DARCIS_SHIELD,
            lang = "all",
          },
          {
            title = {
              en = "Maps Fix: Stat Bonuses",
              ru = "Фикс карт: бонусы характеристик",
            },
            desc = {
              en = "Community map fixes allowing you to collect most stat bonuses without using glitches (PCGamingWiki).",
              ru = "Фанатские правки карт, позволяющие собрать большинство бонусов характеристик без глитчей (PCGamingWiki).",
            },
            url = URL_MAPS_STAT_FIX,
            lang = "all",
          },
        },
      },
    },
  },

  content_manager = {
    id = "localizations",
    label = { en = "Localizations", ru = "Локализации" },
    title = { en = "Localizations", ru = "Локализации" },
    hint = {
      en = "Choose text and voice localizations independently or import voice-over from another edition.",
      ru = "Независимый выбор текста и озвучки, а также импорт голосовой дорожки с другого издания.",
    },
    empty_text = {
      en = "No localization mods found.",
      ru = "Моды локализации не найдены.",
    },
    slots = function()
      return build_localization_slots()
    end,
    items = function()
      return build_localization_items()
    end,
    on_item_action = function(item_id, action_id)
      handle_localization_item_action(item_id, action_id)
    end,
    header_actions = {
      {
        id = "import_voice",
        label = { en = "Import Voice...", ru = "Импорт озвучки..." },
        desc = {
          en = "Import spoken audio (talk2, sfx, cutscenes) from another disc or folder as a voice-only mod.",
          ru = "Импортировать озвучку (talk2, sfx, ролики) с другого диска или из папки как отдельный голосовой мод.",
        },
        on_action = function()
          run_import_voice_wizard()
        end,
      },
    },
  },

  achievements = {
    id = "achievements",
    label = { en = "Achievements", ru = "Достижения" },
    title = { en = "Achievements", ru = "Достижения" },
    hint = {
      en = "View all 41 achievements, hints, and unlock progress.",
      ru = "Просмотр достижений, подсказок и прогресса открытия.",
    },
    empty_text = {
      en = "No achievements in this category yet.",
      ru = "В этой категории пока нет достижений.",
    },
    tabs = {
      { id = "all",      label = { en = "All",      ru = "Все"      } },
      { id = "missions", label = { en = "Missions", ru = "Миссии"   } },
      { id = "general",  label = { en = "General",  ru = "Общие"    } },
      { id = "unlocked", label = { en = "Unlocked", ru = "Открытые" } },
    },
    load = function()
      return load_achievements_view()
    end,
  },

  -- `settings` intentionally omitted: Hub Settings button stays hidden (in-game Settings handles game options).

  needs_setup = function()
    return validate_clean_english(exe_dir).status ~= "valid"
  end,

  setup = function()
    run_setup_wizard()
  end,

  launch = function(_mode_id, _settings)
    local args = {}
    local extra = bw.env.passthrough_args()
    if type(extra) == "table" then
      for i = 1, #extra do
        args[#args + 1] = extra[i]
      end
    end
    return {
      exe = bw.fs.join(exe_dir, "OpenChaos.exe"),
      args = args,
      cwd = exe_dir,
      wait = true,
    }
  end,
}
