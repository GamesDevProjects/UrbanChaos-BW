RELEASE_DIR := release
DIST_DIR    := $(RELEASE_DIR)/dist

ifeq ($(UNAME_S),Darwin)
    ifeq ($(UNAME_M),arm64)
        PLATFORM := macos-arm64
    else
        PLATFORM := macos-x64
    endif
    RELEASE_ASSETS := $(RELEASE_DIR)/assets/macos-arm64
else ifeq ($(UNAME_S),Linux)
    PLATFORM := linux-x64
    RELEASE_ASSETS := $(RELEASE_DIR)/assets/linux-x64
else
    PLATFORM := windows-x64
    RELEASE_ASSETS := $(RELEASE_DIR)/assets/windows-x64
endif

# Windows builds use the x64-windows-static vcpkg triplet, so all libraries are
# linked into OpenChaos.exe — there are no DLLs to ship alongside it.

# Usage: make release-package VERSION=0.1.0
# Output: release/dist/OpenChaos-v<VERSION>-<platform>.zip + SHA256SUMS.txt
# Requires: make configure && make build-release (run beforehand)
release-package:
ifndef VERSION
	$(error Usage: make release-package VERSION=0.1.0)
endif
	@if [ ! -f "$(BUILD_DIR)/Release/$(EXE_NAME)" ]; then \
	  echo "ERROR: Release build not found. Run 'make build-release' first." >&2; \
	  exit 1; \
	fi
	@if [ "$(PLATFORM)" = "windows-x64" ]; then \
	  for req in \
	    bw_launcher/bw_launcher.exe \
	    bw_launcher/bw_launcher.lua \
	    bw_launcher/backdrop.jpg \
	    bw_launcher/achievements_catalog.json \
	    new_game/resources/achievements/achievements_atlas.png \
	    tools/export_achievements_catalog.py; do \
	    if [ ! -f "$$req" ]; then \
	      echo "ERROR: Required BWLauncher file not found: $$req" >&2; \
	      exit 1; \
	    fi; \
	  done; \
	  PY_BIN="python"; \
	  command -v python >/dev/null 2>&1 || PY_BIN="python3"; \
	  echo "Checking achievements catalog parity..."; \
	  "$$PY_BIN" tools/export_achievements_catalog.py --check || exit 1; \
	  GATE_SCRIPT=""; \
	  for cand in "../../../../tools/bw_launcher_gate.py" "../../tools/bw_launcher_gate.py"; do \
	    if [ -f "$$cand" ]; then \
	      GATE_SCRIPT="$$cand"; \
	      break; \
	    fi; \
	  done; \
	  if [ -n "$$GATE_SCRIPT" ]; then \
	    echo "Running BWLauncher release gate ($$GATE_SCRIPT)..."; \
	    "$$PY_BIN" "$$GATE_SCRIPT" check --launcher bw_launcher/bw_launcher.exe --no-run-check || exit 1; \
	  else \
	    echo "NOTE: Studio bw_launcher_gate.py not found in parent workspace; skipping BWLauncher version gate."; \
	  fi; \
	fi
	@rm -rf "$(DIST_DIR)"
	@set -e; \
	ARCHIVE="OpenChaos-v$(VERSION)-$(PLATFORM)"; \
	STAGING="$(DIST_DIR)/$$ARCHIVE"; \
	mkdir -p "$$STAGING"; \
	echo "Packaging $$ARCHIVE..."; \
	cp "$(BUILD_DIR)/Release/$(EXE_NAME)" "$$STAGING/"; \
	if [ "$(PLATFORM)" = "windows-x64" ]; then \
	  cp "bw_launcher/bw_launcher.exe" "$$STAGING/fallen.exe"; \
	  mkdir -p "$$STAGING/bw_launcher"; \
	  cp "bw_launcher/bw_launcher.lua" "$$STAGING/bw_launcher/"; \
	  cp "bw_launcher/backdrop.jpg" "$$STAGING/bw_launcher/"; \
	  cp "bw_launcher/achievements_catalog.json" "$$STAGING/bw_launcher/"; \
	  cp "new_game/resources/achievements/achievements_atlas.png" "$$STAGING/bw_launcher/achievements_atlas.png"; \
	fi; \
	sed 's/{{VERSION}}/$(VERSION)/g' "$(RELEASE_ASSETS)/README.txt" > "$$STAGING/OpenChaos-readme.txt"; \
	for extra in "$(RELEASE_ASSETS)"/*.command "$(RELEASE_ASSETS)"/*.sh; do \
	  if [ -f "$$extra" ]; then cp "$$extra" "$$STAGING/"; fi; \
	done; \
	if [ -d "$(RELEASE_DIR)/assets/mission" ]; then \
	  cp -r "$(RELEASE_DIR)/assets/mission" "$$STAGING/"; \
	fi; \
	if [ -d "$(RELEASE_DIR)/assets/localizations" ]; then \
	  cp -r "$(RELEASE_DIR)/assets/localizations" "$$STAGING/"; \
	fi; \
	if [ "$(PLATFORM)" = "windows-x64" ]; then \
	  PY_BIN="python"; \
	  command -v python >/dev/null 2>&1 || PY_BIN="python3"; \
	  "$$PY_BIN" -c 'import os, sys, zipfile; src, dst = sys.argv[1], sys.argv[2]; zf = zipfile.ZipFile(dst, "w", compression=zipfile.ZIP_DEFLATED, compresslevel=9); [zf.write(os.path.join(r, f), os.path.relpath(os.path.join(r, f), src).replace(chr(92), "/")) for r, ds, fs in os.walk(src) for _ in (ds.sort(), fs.sort())[:1] for f in fs]; zf.close()' "$$STAGING" "$(DIST_DIR)/$$ARCHIVE.zip"; \
	  rm -rf "$$STAGING"; \
	else \
	  (cd "$$STAGING" && zip -r "../$$ARCHIVE.zip" .); \
	  rm -rf "$$STAGING"; \
	fi; \
	if command -v sha256sum >/dev/null 2>&1; then \
	  HASH=$$(sha256sum "$(DIST_DIR)/$$ARCHIVE.zip" | awk '{print tolower($$1)}'); \
	elif command -v shasum >/dev/null 2>&1; then \
	  HASH=$$(shasum -a 256 "$(DIST_DIR)/$$ARCHIVE.zip" | awk '{print tolower($$1)}'); \
	else \
	  HASH=$$(powershell -NoProfile -Command "(Get-FileHash -Algorithm SHA256 '$(DIST_DIR)/$$ARCHIVE.zip').Hash.ToLowerInvariant()" | tr -d '\r\n'); \
	fi; \
	if [ -z "$$HASH" ]; then \
	  echo "ERROR: Failed to compute SHA-256 checksum for $(DIST_DIR)/$$ARCHIVE.zip" >&2; \
	  exit 1; \
	fi; \
	printf '%s  %s\n' "$$HASH" "$$ARCHIVE.zip" > "$(DIST_DIR)/SHA256SUMS.txt"; \
	echo ""; \
	echo "Done: $(DIST_DIR)/$$ARCHIVE.zip"; \
	echo "SHA256: $(DIST_DIR)/SHA256SUMS.txt ($$HASH)"
