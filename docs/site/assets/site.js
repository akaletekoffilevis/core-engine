/* CORE ENGINE documentation — interaction, i18n, highlighting, search */
(function () {
  "use strict";

  const I18N = window.CE_I18N;
  const CONTENT = window.CE_CONTENT;
  const REPO = "https://github.com/akaletekoffilevis/core-engine";
  const THEME_KEY = "ce-docs-theme";
  const LANG_KEY = "ce-docs-lang";

  let lang = localStorage.getItem(LANG_KEY) === "fr" ? "fr" : "en";
  const dict = () => I18N[lang];

  function t(key) {
    return (dict()[key] !== undefined ? dict()[key] : I18N.en[key] || key);
  }
  function stripTags(s) {
    return String(s).replace(/<[^>]+>/g, "");
  }
  function esc(s) {
    return String(s).replace(/&/g, "&amp;").replace(/</g, "&lt;")
      .replace(/>/g, "&gt;").replace(/"/g, "&quot;");
  }
  function resolveTokens(s) {
    return t(s); // code comment tokens are plain strings
  }
  function localizedCode(code) {
    return code.replace(/\{\{([a-zA-Z0-9._-]+)\}\}/g, (_, key) => resolveTokens(key));
  }

  /* -------------------------------------------------------- syntax highlight */
  const KEYWORDS = new Set([
    "auto","bool","break","case","catch","char","class","const","continue","default",
    "delete","do","double","else","enum","explicit","extern","false","final","float",
    "for","friend","if","import","in","inline","int","interface","internal","let",
    "long","namespace","new","not","nullptr","null","operator","override","package",
    "private","protected","public","return","short","signed","sizeof","static","struct",
    "switch","template","this","throw","true","try","typedef","typename","union",
    "unsigned","using","virtual","void","volatile","while","with","from","as","def",
    "assert","elif","None","True","False","func","fn","impl","unsafe","mut","pub",
    "var","val","defer","type","extends","implements","throw","throws","finally",
    "echo","foreach","require","yield","await","async","ref","out","static_assert"
  ]);
  const TYPES = new Set([
    "std","core","core_engine","uint8_t","uint16_t","uint32_t","uint64_t","int8_t",
    "int16_t","int32_t","int64_t","size_t","int","char","bool","void","float","double",
    "string","str","int64","uint64","int32","uint32","char_p","Pointer","LongByReference",
    "Library","Symbol","CString","CStr","Result","VoidResult","Error","EventBus",
    "ManualClock","SequentialIdGenerator","StateMachine","Executor","EventType",
    "TypedEventHandler","FifoQueue","LifoQueue","PriorityQueue","ResourceManager",
    "DecisionEngine","DependencyScheduler","EngineConfiguration","Executable",
    "core_engine_status_t","core_engine_state_machine_t","core_engine_config_t",
    "core_engine_manual_clock_t","core_engine_ids_t","core_engine_execution_mode_t",
    "core_engine_log_level_t","ctypes","FFI","dynamic","Object","Program"
  ]);

  function highlight(code) {
    // One-pass tokenizer: comments, strings, numbers, identifiers.
    const re = /(\/\/[^\n]*|#[^\n]*|\/\*[\s\S]*?\*\/)|("(?:\\.|[^"\\])*"|'(?:\\.|[^'\\])*'|`(?:\\.|[^`\\])*`)|(\b\d+(?:\.\d+)?(?:ULL|LL|u|f)?\b)|(\b[A-Za-z_][A-Za-z0-9_]*\b)/g;
    let out = "";
    let last = 0;
    let m;
    while ((m = re.exec(code)) !== null) {
      out += esc(code.slice(last, m.index));
      if (m[1]) {
        out += '<span class="tok-c">' + esc(m[1]) + "</span>";
      } else if (m[2]) {
        out += '<span class="tok-s">' + esc(m[2]) + "</span>";
      } else if (m[3]) {
        out += '<span class="tok-n">' + esc(m[3]) + "</span>";
      } else if (m[4]) {
        const w = m[4];
        if (KEYWORDS.has(w)) out += '<span class="tok-k">' + esc(w) + "</span>";
        else if (TYPES.has(w)) out += '<span class="tok-t">' + esc(w) + "</span>";
        else if (/^[A-Z0-9_]{3,}$/.test(w) || w.startsWith("core_engine_")) out += '<span class="tok-f">' + esc(w) + "</span>";
        else out += esc(w);
      }
      last = re.lastIndex;
    }
    out += esc(code.slice(last));
    return out;
  }

  function codeBlock(label, file, rawCode) {
    return '<div class="code-block" data-code="' + esc(file) + '">' +
      '<div class="code-head"><span>' + esc(file) + '</span>' +
      '<button type="button" class="copy-btn" data-copy>' +
      '<svg width="13" height="13" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2"><rect x="9" y="9" width="13" height="13" rx="2"/><path d="M5 15H4a2 2 0 0 1-2-2V4a2 2 0 0 1 2-2h9a2 2 0 0 1 2 2v1"/></svg>' +
      '<span>' + esc(t("copy")) + "</span></button></div>" +
      "<pre><code>" + highlight(localizedCode(rawCode)) + "</code></pre></div>";
  }

  /* -------------------------------------------------------- theme & language */
  function applyTheme(theme) {
    document.documentElement.classList.toggle("dark", theme === "dark");
    localStorage.setItem(THEME_KEY, theme);
    document.querySelectorAll("[data-theme-toggle]").forEach(btn => {
      btn.setAttribute("aria-label", theme === "dark" ? t("nav.themeLight") : t("nav.themeDark"));
      btn.setAttribute("title", theme === "dark" ? t("nav.themeLight") : t("nav.themeDark"));
      btn.innerHTML = theme === "dark"
        ? '<svg width="18" height="18" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.8"><circle cx="12" cy="12" r="4"/><path d="M12 2v2M12 20v2M4.93 4.93l1.41 1.41M17.66 17.66l1.41 1.41M2 12h2M20 12h2M6.34 17.66l-1.41 1.41M19.07 4.93l-1.41 1.41"/></svg>'
        : '<svg width="18" height="18" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.8"><path d="M21 12.79A9 9 0 1 1 11.21 3 7 7 0 0 0 21 12.79z"/></svg>';
    });
  }

  function applyLanguage(next) {
    lang = next;
    localStorage.setItem(LANG_KEY, lang);
    document.documentElement.lang = lang;
    document.title = t("meta.title");
    const meta = document.querySelector('meta[name="description"]');
    if (meta) meta.setAttribute("content", t("meta.description"));

    document.querySelectorAll("[data-i18n]").forEach(el => { el.textContent = t(el.dataset.i18n); });
    document.querySelectorAll("[data-i18n-html]").forEach(el => { el.innerHTML = t(el.dataset.i18nHtml); });
    document.querySelectorAll("[data-i18n-placeholder]").forEach(el => {
      el.setAttribute("placeholder", t(el.dataset.i18nPlaceholder));
    });
    document.querySelectorAll("[data-i18n-aria]").forEach(el => {
      el.setAttribute("aria-label", t(el.dataset.i18nAria));
    });
    document.querySelectorAll("[data-lang-btn]").forEach(btn => {
      btn.setAttribute("aria-pressed", String(btn.dataset.langBtn === lang));
    });
    renderDynamic();
    applyTheme(localStorage.getItem(THEME_KEY) || (window.matchMedia("(prefers-color-scheme: dark)").matches ? "dark" : "light"));
  }

  /* -------------------------------------------------------- dynamic sections */
  function renderQuickstart() {
    const tabs = document.getElementById("qs-tabs");
    const panel = document.getElementById("qs-panel");
    if (!tabs || !panel) return;
    const active = tabs.dataset.active || "cpp";
    tabs.innerHTML = CONTENT.quickstart.map(q =>
      '<button type="button" class="tab" role="tab" data-qs="' + q.id + '" aria-selected="' +
      (q.id === active) + '">' + esc(q.label) + '</button>').join("");
    const q = CONTENT.quickstart.find(x => x.id === active) || CONTENT.quickstart[0];
    panel.innerHTML = '<div class="flex flex-wrap items-center gap-2 mb-3">' +
      '<span class="chip chip-accent mono">' + esc(q.badge) + "</span>" +
      '<span class="text-xs muted">' + esc(t("quick.langs.desc")) + "</span></div>" +
      codeBlock(q.label, q.file, q.code);
    tabs.dataset.active = q.id;
    tabs.querySelectorAll("[data-qs]").forEach(btn => {
      btn.addEventListener("click", () => {
        tabs.dataset.active = btn.dataset.qs;
        renderQuickstart();
      });
    });
  }

  const COOK_GROUPS = [
    { id: "build", key: "cook.build" },
    { id: "foundation", key: "cook.foundation" },
    { id: "events", key: "cook.events" },
    { id: "state", key: "cook.state" },
    { id: "decide", key: "cook.decide" },
    { id: "cabi", key: "cook.cabi" }
  ];
  function renderCookbook() {
    const tabs = document.getElementById("cook-tabs");
    const panel = document.getElementById("cook-panel");
    if (!tabs || !panel) return;
    const active = tabs.dataset.active || "build";
    tabs.innerHTML = COOK_GROUPS.map(g =>
      '<button type="button" class="tab" role="tab" data-cook="' + g.id + '" aria-selected="' +
      (g.id === active) + '">' + esc(t(g.key)) + "</button>").join("");
    const items = CONTENT.cookbook.filter(s => s.group === active);
    panel.innerHTML = items.map(s => codeBlock(s.file, s.file, s.code)).join("");
    tabs.dataset.active = active;
    tabs.querySelectorAll("[data-cook]").forEach(btn => {
      btn.addEventListener("click", () => {
        tabs.dataset.active = btn.dataset.cook;
        renderCookbook();
      });
    });
  }

  function renderAbi() {
    const wrap = document.getElementById("abi-groups");
    const filterEl = document.getElementById("abi-filter");
    if (!wrap) return;
    const query = (filterEl ? filterEl.value : "").trim().toLowerCase();
    wrap.innerHTML = CONTENT.abiGroups.map(g => {
      const rows = g.functions.filter(f =>
        !query || (f.sig + " " + f.en + " " + f.fr).toLowerCase().includes(query));
      if (!rows.length) return "";
      return '<div class="mb-6">' +
        '<h3 class="text-base font-semibold mb-3 flex items-center gap-2">' +
        '<span class="w-1.5 h-1.5 rounded-full" style="background:var(--accent)"></span>' +
        esc(lang === "fr" ? g.fr : g.en) +
        '<span class="chip mono">' + rows.length + "</span></h3>" +
        '<div class="surface rounded-xl overflow-x-auto"><table class="doc-table">' +
        "<thead><tr><th>" + esc(t("abi.sig")) + "</th><th>" + esc(t("abi.desc")) + "</th></tr></thead><tbody>" +
        rows.map(f => "<tr><td><code>" + esc(f.sig) + "</code></td><td>" +
          esc(lang === "fr" ? f.fr : f.en) + "</td></tr>").join("") +
        "</tbody></table></div></div>";
    }).join("") || '<p class="muted text-sm">' + esc(t("search.empty")) + "</p>";

    const statusBody = document.getElementById("abi-status-body");
    if (statusBody) {
      statusBody.innerHTML = CONTENT.statuses.map(([name, code, en, fr]) =>
        "<tr><td><code>" + esc(name) + "</code></td><td class=\"mono\">" + code +
        "</td><td>" + esc(lang === "fr" ? fr : en) + "</td></tr>").join("");
    }
  }

  function renderCMakeOptions() {
    const body = document.getElementById("cmake-options-body");
    if (!body) return;
    body.innerHTML = CONTENT.cmakeOptions.map(([opt, def, where, desc]) =>
      "<tr><td><code>" + esc(opt) + "</code></td><td class=\"mono\">" + esc(def) +
      '</td><td class="mono muted">' + esc(where) + "</td><td>" +
      esc(lang === "fr" ? ({
        "Unit, integration, concurrency, regression and C ABI tests": "Tests unitaires, intégration, concurrence, régression et ABI C",
        "Four small standalone usage samples": "Quatre petits exemples autonomes",
        "Reproducible performance scenarios": "Scénarios de performance reproductibles",
        "Builds the stable C ABI facade core::engine_c": "Compile la façade ABI C stable core::engine_c",
        "OFF = static libraries (default); ON = shared libraries with CORE_ENGINE_API exports": "OFF = bibliothèques statiques (défaut) ; ON = bibliothèques partagées avec exports CORE_ENGINE_API"
      }[desc] || desc) : desc) + "</td></tr>").join("");
  }

  const USE_CATS = ["orchestration", "routing", "resources", "decisions", "simulation", "pipelines"];
  function renderUseCases() {
    const grid = document.getElementById("usecases-grid");
    const count = document.getElementById("usecases-count");
    const search = document.getElementById("usecases-filter");
    if (!grid) return;
    const cat = grid.dataset.cat || "all";
    const q = (search ? search.value : "").trim().toLowerCase();
    const items = CONTENT.useCases.filter(u =>
      (cat === "all" || u.cat === cat) &&
      (!q || (u.en + " " + u.fr + " " + u.modules).toLowerCase().includes(q)));
    grid.innerHTML = items.map(u =>
      '<article class="card card-hover p-4 flex flex-col justify-between gap-3">' +
      '<div><span class="chip chip-secondary">' + esc(t("use.cat." + u.cat)) + "</span>" +
      '<h3 class="text-sm font-semibold mt-2.5">' + esc(lang === "fr" ? u.fr : u.en) + "</h3></div>" +
      '<div class="text-xs muted"><span class="faint">' + esc(t("use.modules")) + ':</span> ' +
      esc(u.modules) + "</div></article>").join("") || '<p class="muted text-sm">' + esc(t("search.empty")) + "</p>";
    if (count) count.textContent = items.length + " / " + CONTENT.useCases.length + " " + t("use.count");
    grid.querySelectorAll("[data-usecat]").forEach(btn => {
      btn.setAttribute("aria-pressed", String(btn.dataset.usecat === cat));
    });
  }

  function renderChangelog() {
    const el = document.getElementById("changelog-list");
    if (!el || !CONTENT.changelog) return;
    el.innerHTML = CONTENT.changelog.map(c => {
      const items = (lang === "fr" ? c.fr : c.en) || [];
      return '<article class="surface rounded-xl p-5">' +
        '<div class="flex items-baseline gap-3 mb-3">' +
        '<span class="chip chip-accent mono">v' + esc(c.version) + '</span>' +
        '<span class="text-xs muted">' + esc(c.date) + '</span></div>' +
        '<ul class="text-sm space-y-1.5" style="color:var(--ink-soft)">' +
        items.map(i => '<li class="flex gap-2"><span style="color:var(--accent-ink)">•</span><span>' + esc(i) + '</span></li>').join("") +
        '</ul></article>';
    }).join("");
  }

  function renderStaticBlocks() {
    const blocks = {
      "qs-build": "terminal",
      "qs-shared": "terminal",
      "qs-install": "terminal",
      "build-presets": "presets"
    };
    const codes = {
      "qs-build": "# {{code.cmt.preset}}\ncmake --preset dev\ncmake --build --preset dev\nctest --preset dev --output-on-failure",
      "qs-shared": "# {{code.cmt.lib}}\ncmake -S . -B build/shared -DCORE_ENGINE_BUILD_SHARED=ON -DCMAKE_BUILD_TYPE=Release\ncmake --build build/shared --config Release\nctest --test-dir build/shared -C Release --output-on-failure",
      "qs-install": "cmake --install build --prefix /path/to/prefix\ncmake -S my_app -B my_app/build -DCMAKE_PREFIX_PATH=/path/to/prefix\ncmake --build my_app/build",
      "build-presets": "dev              # Debug + tests + examples + C ABI\ndev-shared       # Debug + shared libraries\nrelease          # Release optimized build\nci               # CI-oriented configure"
    };
    Object.keys(blocks).forEach(id => {
      const el = document.getElementById(id);
      if (el) el.innerHTML = codeBlock(id, blocks[id], codes[id]);
    });
  }

  function renderDynamic() {
    renderStaticBlocks();
    renderQuickstart();
    renderCookbook();
    renderAbi();
    renderCMakeOptions();
    renderUseCases();
    renderChangelog();
    applyTheme(localStorage.getItem(THEME_KEY) || (window.matchMedia("(prefers-color-scheme: dark)").matches ? "dark" : "light"));
  }

  /* -------------------------------------------------------- copy buttons */
  function copyCode(btn) {
    const block = btn.closest(".code-block");
    if (!block) return;
    const code = localizedCode(block.querySelector("code").textContent);
    const label = btn.querySelector("span");
    const done = () => {
      if (label) label.textContent = t("copied");
      setTimeout(() => { if (label) label.textContent = t("copy"); }, 1600);
    };
    if (navigator.clipboard && navigator.clipboard.writeText) {
      navigator.clipboard.writeText(code).then(done).catch(() => fallback(code, done));
    } else fallback(code, done);
  }
  function fallback(text, done) {
    const ta = document.createElement("textarea");
    ta.value = text;
    ta.style.position = "fixed";
    ta.style.opacity = "0";
    document.body.appendChild(ta);
    ta.select();
    try { document.execCommand("copy"); done(); } catch (_) {}
    document.body.removeChild(ta);
  }
  document.addEventListener("click", e => {
    const btn = e.target.closest("[data-copy]");
    if (btn) copyCode(btn);
  });

  /* -------------------------------------------------------- search palette */
  let searchIndex = [];
  function buildSearchIndex() {
    const entries = [];
    document.querySelectorAll("[data-search-title]").forEach(el => {
      entries.push({ title: el.dataset.searchTitle, group: t("nav.docs"), href: "#" + (el.closest("section")?.id || el.id || ""), text: stripTags(el.textContent).slice(0, 120) });
    });
    CONTENT.abiGroups.forEach(g => g.functions.forEach(f => {
      entries.push({ title: f.sig, group: lang === "fr" ? g.fr : g.en, href: "#abi", text: lang === "fr" ? f.fr : f.en });
    }));
    CONTENT.statuses.forEach(([name, code, en, fr]) => {
      entries.push({ title: name, group: t("abi.status.t"), href: "#abi", text: code + " — " + (lang === "fr" ? fr : en) });
    });
    CONTENT.useCases.forEach(u => {
      entries.push({ title: lang === "fr" ? u.fr : u.en, group: t("use.title"), href: "#usecases", text: u.modules });
    });
    CONTENT.cookbook.forEach(s => {
      entries.push({ title: s.file, group: t("cook.title"), href: "#cookbook", text: s.id + " " + stripTags(String(s.code || "")).slice(0, 240) });
    });
    if (CONTENT.changelog) {
      CONTENT.changelog.forEach(c => {
        const items = (lang === "fr" ? c.fr : c.en) || [];
        entries.push({ title: "v" + c.version, group: t("nav.changelog") || "Changelog", href: "#changelog", text: items.join(" ").slice(0, 240) });
      });
    }
    if (CONTENT.docs) {
      CONTENT.docs.forEach(d => {
        entries.push({ title: lang === "fr" ? d.fr : d.en, group: t("nav.docs") || "Docs", href: d.href, text: d.text });
      });
    }
    // FAQ questions + answers
    for (let i = 1; i <= 7; i++) {
      const q = t("faq.q" + i);
      const a = t("faq.a" + i);
      if (q && q !== "faq.q" + i) {
        entries.push({ title: q, group: t("nav.faq") || "FAQ", href: "#faq", text: stripTags(String(a || "")).slice(0, 240) });
      }
    }
    // Glossary terms + definitions
    for (let i = 1; i <= 6; i++) {
      const term = t("glossary." + i + ".t");
      const def = t("glossary." + i + ".d");
      if (term && term !== "glossary." + i + ".t") {
        entries.push({ title: term, group: t("nav.faq") || "Glossary", href: "#faq", text: stripTags(String(def || "")).slice(0, 240) });
      }
    }
    searchIndex = entries;
  }

  const modal = document.getElementById("search-modal");
  let selectedIndex = 0;
  let results = [];
  function openSearch() {
    if (!modal) return;
    buildSearchIndex();
    modal.classList.remove("hidden");
    const input = document.getElementById("search-input");
    if (input) { input.value = ""; input.focus(); }
    updateSearch("");
  }
  function closeSearch() {
    if (modal) modal.classList.add("hidden");
  }
  function updateSearch(q) {
    const box = document.getElementById("search-results");
    if (!box) return;
    const needle = q.trim().toLowerCase();
    results = needle
      ? searchIndex.filter(e => (e.title + " " + e.group + " " + e.text).toLowerCase().includes(needle)).slice(0, 20)
      : searchIndex.slice(0, 12);
    selectedIndex = 0;
    box.innerHTML = results.length
      ? results.map((r, i) => '<div class="search-item' + (i === 0 ? " selected" : "") + '" data-result="' + i + '">' +
          '<div class="min-w-0"><div class="text-sm font-semibold truncate mono">' + esc(r.title) + "</div>" +
          '<div class="text-xs muted truncate">' + esc(r.group) + " · " + esc(stripTags(r.text)) + "</div></div>" +
          '<span class="chip mono">' + esc(r.href) + "</span></div>").join("")
      : '<div class="p-6 text-center text-sm muted">' + esc(t("search.empty")) + "</div>";
    box.querySelectorAll("[data-result]").forEach(el => {
      el.addEventListener("click", () => goToResult(Number(el.dataset.result)));
    });
  }
  function goToResult(i) {
    const r = results[i];
    if (!r) return;
    closeSearch();
    if (r.href && r.href.startsWith("#")) {
      const target = document.querySelector(r.href);
      if (target) target.scrollIntoView({ behavior: "smooth" });
    }
  }
  document.addEventListener("keydown", e => {
    if ((e.ctrlKey || e.metaKey) && e.key.toLowerCase() === "k") {
      e.preventDefault(); openSearch(); return;
    }
    if (e.key === "Escape") { closeSearch(); closeDrawer(); return; }
    if (!modal || modal.classList.contains("hidden")) return;
    if (e.key === "ArrowDown") { e.preventDefault(); selectedIndex = Math.min(selectedIndex + 1, results.length - 1); }
    else if (e.key === "ArrowUp") { e.preventDefault(); selectedIndex = Math.max(selectedIndex - 1, 0); }
    else if (e.key === "Enter") { e.preventDefault(); goToResult(selectedIndex); return; }
    else return;
    document.querySelectorAll("#search-results [data-result]").forEach((el, i) => {
      el.classList.toggle("selected", i === selectedIndex);
    });
  });

  /* -------------------------------------------------------- navigation / TOC */
  function buildToc() {
    const toc = document.getElementById("toc-list");
    if (!toc) return;
    const heads = Array.from(document.querySelectorAll("main section h2[id]"));
    toc.innerHTML = heads.map(h =>
      '<a href="#' + h.id + '" class="block text-xs py-1 muted hover:opacity-100" style="color:var(--ink-soft)">' +
      esc(h.textContent) + "</a>").join("");
  }

  function setupNavObserver() {
    const sections = Array.from(document.querySelectorAll("main section[id]"));
    const links = Array.from(document.querySelectorAll("[data-nav-link]"));
    if (!("IntersectionObserver" in window) || !sections.length) return;
    const obs = new IntersectionObserver(entries => {
      entries.forEach(entry => {
        if (entry.isIntersecting) {
          const id = entry.target.id;
          links.forEach(a => a.classList.toggle("active", a.getAttribute("href") === "#" + id));
        }
      });
    }, { rootMargin: "-20% 0px -70% 0px", threshold: 0 });
    sections.forEach(s => obs.observe(s));
  }

  function openDrawer() {
    const d = document.getElementById("mobile-drawer");
    const o = document.getElementById("drawer-overlay");
    if (d) d.classList.remove("-translate-x-full");
    if (o) o.classList.remove("hidden");
    document.body.style.overflow = "hidden";
  }
  function closeDrawer() {
    const d = document.getElementById("mobile-drawer");
    const o = document.getElementById("drawer-overlay");
    if (d) d.classList.add("-translate-x-full");
    if (o) o.classList.add("hidden");
    document.body.style.overflow = "";
  }

  /* -------------------------------------------------------- init */
  function init() {
    applyTheme(localStorage.getItem(THEME_KEY) || (window.matchMedia("(prefers-color-scheme: dark)").matches ? "dark" : "light"));

    document.querySelectorAll("[data-theme-toggle]").forEach(btn =>
      btn.addEventListener("click", () => {
        applyTheme(document.documentElement.classList.contains("dark") ? "light" : "dark");
      }));
    document.querySelectorAll("[data-lang-btn]").forEach(btn =>
      btn.addEventListener("click", () => applyLanguage(btn.dataset.langBtn)));
    document.querySelectorAll("[data-search-open]").forEach(btn =>
      btn.addEventListener("click", openSearch));
    document.getElementById("search-input")?.addEventListener("input", e => updateSearch(e.target.value));
    document.getElementById("search-close")?.addEventListener("click", closeSearch);
    document.getElementById("search-backdrop")?.addEventListener("click", closeSearch);

    document.getElementById("menu-open")?.addEventListener("click", openDrawer);
    document.getElementById("menu-close")?.addEventListener("click", closeDrawer);
    document.getElementById("drawer-overlay")?.addEventListener("click", closeDrawer);
    document.querySelectorAll("#mobile-drawer a").forEach(a => a.addEventListener("click", closeDrawer));

    document.getElementById("abi-filter")?.addEventListener("input", renderAbi);
    document.getElementById("usecases-filter")?.addEventListener("input", renderUseCases);
    document.querySelectorAll("[data-usecat]").forEach(btn => {
      btn.addEventListener("click", () => {
        const grid = document.getElementById("usecases-grid");
        if (grid) grid.dataset.cat = btn.dataset.usecat;
        renderUseCases();
      });
    });

    applyLanguage(lang);
    buildToc();
    setupNavObserver();

    // reading progress
    const bar = document.getElementById("read-progress");
    if (bar) {
      const update = () => {
        const h = document.documentElement.scrollHeight - window.innerHeight;
        bar.style.width = (h > 0 ? Math.round((window.scrollY / h) * 100) : 0) + "%";
      };
      window.addEventListener("scroll", update, { passive: true });
      update();
    }

    // reveal on scroll
    if ("IntersectionObserver" in window) {
      const obs = new IntersectionObserver(entries => {
        entries.forEach(e => { if (e.isIntersecting) { e.target.classList.add("visible"); obs.unobserve(e.target); } });
      }, { threshold: .05 });
      document.querySelectorAll(".reveal").forEach(el => obs.observe(el));
    } else {
      document.querySelectorAll(".reveal").forEach(el => el.classList.add("visible"));
    }
  }

  if (document.readyState === "loading") document.addEventListener("DOMContentLoaded", init);
  else init();
})();
