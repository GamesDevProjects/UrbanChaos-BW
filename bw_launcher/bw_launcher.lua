-- Urban Chaos (OpenChaos: Basov Works) - Universal BWLauncher manifest
-- Hub manifest, Additional Materials, clean-English base validator, and Screen 0 Setup Wizard.

local exe_dir = bw.env.exe_dir()

local STEAM_APP_ID = 243060
local GOG_PRODUCT_ID = "1207659106"
local BYTES_PER_MIB = 1024 * 1024
local INCOMPLETE_DIR_THRESHOLD = 3
local MAX_MISSING_DISPLAY = 6

local URL_GITHUB_REPO = "https://github.com/GamesDevProjects/OpenChaos"
local URL_YOUTUBE = "https://www.youtube.com/@basovav"
local URL_BOOSTY = "https://boosty.to/gamesdev"
local URL_BASOV_WORKS = "https://works.basov.link"

local URL_STEAM_STORE = "https://store.steampowered.com/app/243060/Urban_Chaos/"
local URL_GOG_STORE = "https://www.gog.com/en/game/urban_chaos"
local URL_RU_LOCALIZATION = "https://github.com/GamesDevProjects/UrbanChaos-Russian/releases/latest"

local URL_MISSION_MAPS = "https://get-aide.org/public/urban-chaos-maps/"
local URL_BLOCK_EDITOR = "https://github.com/GamesDevProjects/OpenChaos-BlockEditor"
local URL_DARCIS_SHIELD = "https://github.com/SirSwish/Darcis-Shield"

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

-- Generic language tokens used to classify non-English InstallShield File Groups.
local OTHER_LANG_TOKENS = {
  "russian",
  "rus",
  "french",
  "fran",
  "german",
  "deutsch",
  "spanish",
  "espan",
  "italian",
  "ital",
  "polish",
  "polsk",
  "czech",
}

-- Legacy binaries, runtime DLLs, DRM drivers, and installer extras skipped during CAB extraction.
local ISCAB_SKIP_LIST = {
  "DirectX/",
  "AutoRun/",
  "EIDOSNET/",
  "Internet/",
  "license/",
  "setupdir/",
  "fallen.exe",
  "a3dapi.dll",
  "binkw32.dll",
  "mss16.dll",
  "mss32.dll",
  "MSPDB50.DLL",
  "QMDX.DLL",
  "QMIXER.DLL",
  "secdrv.sys",
  "clcd16.dll",
  "clcd32.dll",
  "clokspl.exe",
  "dplayerx.dll",
  "drvmgt.dll",
  "DSETUP.DLL",
  "DSETUP16.DLL",
  "DSETUP32.DLL",
  "AutoRun.exe",
  "Setup.exe",
  "_ISDel.exe",
  "_Setup.dll",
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
    return {
      status = "empty",
      missing_dirs = REQUIRED_DIRS,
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

local function contains_other_lang_token(lower_name)
  for i = 1, #OTHER_LANG_TOKENS do
    if string.find(lower_name, OTHER_LANG_TOKENS[i], 1, true) then
      return true
    end
  end
  return false
end

local function classify_iscab_groups(groups)
  local shared = {}
  local english = {}
  local other_lang = {}

  if type(groups) == "table" then
    for i = 1, #groups do
      local g = groups[i]
      if type(g) == "table" and type(g.name) == "string" then
        local low = string.lower(g.name)
        if string.find(low, "english", 1, true) then
          english[#english + 1] = g.name
        elseif contains_other_lang_token(low) then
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

  local opts = {
    skip = ISCAB_SKIP_LIST,
    on_progress = make_progress_callback("Extracting", "Распаковка"),
  }
  if plan.selected_groups ~= nil then
    opts.groups = plan.selected_groups
  end

  local cab_stats, cab_err = bw.unpack.iscab(hdr_path, exe_dir, opts)
  if not cab_stats then
    show_install_error_step(
      "Disc Extraction Failed",
      "Ошибка распаковки диска",
      cab_err
    )
    return false
  end

  local extra_stats, extra_err = copy_missing_companion_dirs(disc_root)
  if not extra_stats then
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
    show_modified_text_step(true)
    return false
  end
  if verify_res.status ~= "valid" then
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
-- Manifest
-- ============================================================================

-- Show Russian localization extra whenever OS language is Russian OR active launcher language is Russian.
local ru_localization_extra_lang = (bw.env.system_lang() == "ru") and "all" or "ru"

return {
  id = "urban-chaos-bw",
  title = "URBAN CHAOS",
  window_title = "Urban Chaos: Basov Works",
  version = "1.0.2-gd.19",

  backdrop = "backdrop.jpg",
  appdata_dir = "OpenChaos",
  news = true,
  autostart_option = false,

  update = {
    repo = "GamesDevProjects/OpenChaos",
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
