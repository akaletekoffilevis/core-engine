# AGENTS.md — CORE ENGINE handover & remaining work

> **Note (FR) :** Ce fichier contient l'état complet du projet, les conventions à respecter et **tout ce qui reste à faire** pour qu'un autre agent puisse reprendre sans perdre de contexte. Les instructions techniques sont en anglais pour compatibilité avec tout outil ; la section « Ce qui reste à faire » est aussi résumée en français.

---

## 1. Project identity

- **Repository:** `https://github.com/akaletekoffilevis/core-engine` (public, `origin`, `gh` authenticated as `akaletekoffilevis`)
- **Local path:** `C:\Users\hp\Desktop\core-engine`
- **License:** MIT · **Version:** `0.1.0` · **C ABI version:** `CORE_ENGINE_C_ABI_VERSION = 1`
- **Nature:** Domain-agnostic native **C++20** library providing the generic mechanics of an execution system (events, queues, states, resources, decisions, scheduling, execution, concurrency, monitoring). **Not** an app, **not** a framework, **no** business/domain logic in the core, **no** language bridges inside the core.
- **Docs site (GitHub Pages):** `https://akaletekoffilevis.github.io/core-engine/` — deployed directly on every push to `main` by `.github/workflows/pages.yml` (Pages source: `build_type: workflow`, artifact path `docs/site`).
- **Language:** The user speaks **French**. Reply in French unless asked otherwise. Bilingual EN/FR is required for user-facing documentation.

## 2. Current verified state

- All CI workflows green on `fce4dc4` (7 runs: `Docs`, `C/C++ CI`, `build`, `static-analysis`, `CI`, `tests`, plus `build`/`tests` matrices): MSVC + GCC + Clang, static + shared, 37/37 tests pass locally in both `build/dev` and `build/dev-shared`.
- Public `main` branch pushed; tag `v0.1.0` currently points to `9e5a91c` (earlier commit, before C ABI v1 extensions / shared builds / docs site).
- `.gitignore` ignores `/docs/superpowers/` (local planning notes remain on disk but **not** in Git).
- Documentation site `docs/site/` delivered with:
  - Tailwind CSS **via Play CDN** (`https://cdn.tailwindcss.com`) — explicitly requested by the user instead of local install. Keep the CDN; ignore the production warning it logs.
  - Full **EN/FR** i18n dictionary (`assets/i18n.js`, 196 paired keys, `data-i18n` / `data-i18n-html` / `data-i18n-placeholder` / `data-i18n-aria`, `{{code.cmt.*}}` tokens for localized comments in code).
  - **Light/dark mode** with `localStorage` (`ce-docs-theme`) and `prefers-color-scheme` fallback, class-based `dark` on `<html>`.
  - **Responsive**: desktop sticky sidebar + right TOC (2xl), mobile drawer, 10 quickstart tabs, 6 cookbook groups, 34 filterable use cases, filterable ABI function groups, 14 status codes, CMake options, FAQ/glossary, ⌘K search palette, copy buttons, reading progress bar, architecture SVG.
  - Verified in headless Chrome: 0 console errors, no horizontal overflow at 1440 / 1024 / 768 / 390 px, EN/FR + light/dark toggles working.
- Markdown docs: `README.md`, `README.fr.md`, `docs/QUICKSTART.md`, `docs/C_ABI_GUIDE.md`, `docs/LANGUAGE_BINDINGS.md`, plus existing per-module docs, `docs/PUBLIC_API.md`, `docs/ARCHITECTURE.md`, ADRs, roadmap, changelog.

## 3. Architecture & key files

```text
include/core/                       public C++20 API (contracts, core/core.hpp umbrella)
src/                                internal implementation (per module)
interoperability/c/include/core_engine/core_engine.h   authoritative C ABI v1 header
interoperability/c/src/             C ABI facade implementation (core::engine_c)
interoperability/README.md          facade overview
tests/                              37 tests incl. tests/c_api + tests/install_smoke.cmake
cmake/core_engineConfig.cmake.in    package config (enable_language(CXX) + CXX link interface)
CMakePresets.json                   dev, dev-shared, release, ci presets
.github/workflows/ci.yml            static + shared matrix (ubuntu/windows/macos)
.github/workflows/c-cpp.yml         CMake configure/build/ctest (replaced Autotools template)
.github/workflows/pages.yml         deploy docs/site on push to main
docs/site/index.html                single-page bilingual site
docs/site/assets/site.css           light/dark tokens, Tailwind theme layer, responsive/code styles
docs/site/assets/i18n.js            EN/FR dictionary
docs/site/assets/content.js         10 quickstarts, 16 cookbook snippets, full ABI tables, 34 use cases
docs/site/assets/site.js            i18n, theme, tabs, syntax highlighting, search, filters, TOC, copy
AGENTS.md                           this handover file
```

**CMake options:** `CORE_ENGINE_BUILD_TESTS=ON`, `CORE_ENGINE_BUILD_EXAMPLES=ON`, `CORE_ENGINE_BUILD_BENCHMARKS=OFF`, `CORE_ENGINE_BUILD_C_ABI=ON`, `CORE_ENGINE_BUILD_SHARED=OFF`.

## 4. Build, test & verification commands

PowerShell uses `;` (not `&&`). Examples:

```powershell
cmake --preset dev; cmake --build --preset dev; ctest --preset dev --output-on-failure
cmake --preset dev-shared; cmake --build --preset dev-shared; ctest --preset dev-shared --output-on-failure
cmake -S . -B build/shared -DCORE_ENGINE_BUILD_SHARED=ON; cmake --build build/shared --config Release
ctest --test-dir build/shared -C Release --output-on-failure
git status --short
gh run list --limit 6
```

Local headless Chrome verification helper used previously: `C:\Users\hp\AppData\Local\Temp\opencode\ce-verify.mjs` (CDP script asserting dynamic rendering, i18n, dark mode, filters, search, responsive widths, 0 console errors) and `ce-i18n-check.js` (asserts 0 missing/unpaired i18n keys and code comment tokens). Recreate these in temp if absent.

## 5. Non-negotiable constraints

1. **Push only when the user explicitly asks.** Commit locally is fine; never `git push` unprompted.
2. Keep the **core domain-independent** and free of language bridges. All FFI lives in `interoperability/c/` or external consumers.
3. **C ABI v1 is additive/stable:** no C++ types, exceptions, RTTI or templates across the boundary; opaque handles; `core_engine_status_t` with `CORE_ENGINE_OK == 0`; caller-provided buffers `(char*, size_t)` returning needed length excluding NUL; static `const char*` never freed. Breaking changes require bumping `CORE_ENGINE_C_ABI_VERSION`.
4. **Pure-C static consumers** must link with the C++ linker (`LINKER_LANGUAGE CXX` / `-lstdc++` / `-lc++`). Already fixed in `cmake/core_engineConfig.cmake.in` and `tests/install_smoke.cmake` — do not regress.
5. **Tailwind via CDN** on the docs site (user explicitly requested), not local install.
6. **Bilingual EN/FR + light/dark + responsive** must stay intact on the docs site; any new UI copy needs paired keys in `i18n.js`.
7. When editing `docs/site/assets/content.js` template literals, escape `${` as `\${` inside Go/Dart/Node code samples (otherwise JS evaluates it and breaks the script). Verified fix applied for `${SRCDIR}`, `${versionString()...}`, `${version()}`, `${abiVersion()}`.
8. Every behavior change comes with tests; document architectural choices in ADRs.

---

## 6. Ce qui reste à faire / Remaining work (prioritized)

### A. Immediate / explicitly pending with the user

1. **[Ask user]** Delete the local ignored `C:\Users\hp\Desktop\core-engine\docs\superpowers\` directory from disk? It is **not tracked** and ignored by `.gitignore`, but the user previously reported still seeing `docs/superpowers/plans` locally. Do not delete without confirmation.
2. **[Ask user]** Move tag `v0.1.0` (currently at `9e5a91c`) to current `main`, or keep it as a historical tag and cut `v0.2.0` for the C ABI v1 / shared-libs / docs-site work? Ask before moving or creating tags.
3. **[Verify after push]** Confirm the `Docs` workflow on the latest commit deploys successfully and the live site `https://akaletekoffilevis.github.io/core-engine/` serves the new bilingual site (check EN/FR, dark mode, mobile, and the link to `docs/LANGUAGE_BINDINGS.md`).

### B. Quality hardening (recommended next)

4. **Compile-check every C++ snippet** in `docs/site/assets/content.js` (`quickstart[cpp]`, `cookbook` groups `foundation`, `events`, `state`, `decide`, `cabi` C samples) against the real headers in `include/core/` and `interoperability/c/include/`. Note: `executor.submit(...)` + `executor.run_one()` was already corrected from a non-existent `executor.run(...)`; `Metadata::set` returns `VoidResult` (checked). Keep snippets compile-accurate.
5. **Smoke-test every FFI snippet** in `docs/LANGUAGE_BINDINGS.md` / `docs/QUICKSTART.md` against an actual `CORE_ENGINE_BUILD_SHARED=ON` build when the corresponding runtime is available (Python `ctypes` is easiest on Windows/Linux).
6. **[Optional, small CI improvement]** Pass `-DCORE_ENGINE_BUILD_SHARED=${CORE_ENGINE_BUILD_SHARED}` into the inner configure in `tests/install_smoke.cmake` so installed shared packages are also smoke-tested, then re-run full matrix.
7. **Visual QA of the live site** (screenshots desktop/tablet/mobile, light/dark, EN/FR) — check contrast, code-block wrapping, table horizontal scroll on small screens, and the SVG architecture diagram.

### C. Feature extensions (only if the user asks)

8. **Real language binding packages** (e.g. `interoperability/python/core_engine/`, `interoperability/dotnet/`, `interoperability/node/`, `interoperability/rust/`) with packaging metadata, typed wrappers and tests. Keep them outside `src/` and `include/core/`; core stays bridge-free.
9. **Benchmark validation**: enable `CORE_ENGINE_BUILD_BENCHMARKS=ON`, run scenarios, document reproducible numbers in `docs/` or site.
10. **Expand site search index** to cover cookbook snippet bodies, glossary entries and FAQ answers (currently indexes section titles, ABI functions/statuses, use cases and cookbook file names).
11. **Add a "Changelog / Release notes" page** in the site mirroring `CHANGELOG.md`.

### D. Repository hygiene

12. Keep all 6+ GitHub workflows green after any change (`gh run list --limit 6`, then `gh run view <id>` on failure).
13. Keep `README.md` and `README.fr.md` links in sync with `docs/site/index.html` and `CHANGELOG.md`.
14. Update `CHANGELOG.md` when cutting a new version; never rewrite `v0.1.0` history without user approval.

---

## 7. Handover summary (FR)

Le projet est **terminé et fonctionnel** : ABI C v1 stable, bibliothèques partagées, 37 tests verts en statique et partagé, CI complète verte sur MSVC/GCC/Clang, site de documentation bilingue EN/FR jour/nuit responsive avec Tailwind CDN, GitHub Pages actif, et guides complets multi-langages (`docs/QUICKSTART.md`, `docs/C_ABI_GUIDE.md`, `docs/LANGUAGE_BINDINGS.md`).

**Il reste principalement :** (1) demander à l'utilisateur s'il faut supprimer le dossier local ignoré `docs/superpowers/`, (2) demander s'il faut déplacer le tag `v0.1.0` vers `main` ou créer `v0.2.0`, (3) vérifier le déploiement du site après le dernier push, (4) optionnellement valider la compilation de tous les extraits de code et ajouter un smoke test d'installation partagée. **Ne pusher que sur demande explicite de l'utilisateur.**
