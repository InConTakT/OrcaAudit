/* OrcaAudit: общая логика сайта.
   Адрес репозитория задаётся здесь: */
const REPO = "https://github.com/InConTakT/OrcaAudit";

/* ── Язык ─────────────────────────────────────────────── */

const LANG_KEY = "orcaaudit-lang";
const HTML_LANG = { ru: "ru", en: "en" };

function detectLang() {
  const url = new URLSearchParams(location.search).get("lang");
  if (url === "ru" || url === "en") return url;
  const saved = localStorage.getItem(LANG_KEY);
  if (saved === "ru" || saved === "en") return saved;
  const nav = (navigator.language || "ru").toLowerCase();
  return nav.startsWith("en") ? "en" : "ru";
}

let lang = detectLang();

function t(key) {
  const dict = (typeof TEXTS !== "undefined" && TEXTS[lang]) || {};
  return dict[key] !== undefined ? dict[key] : key;
}

function applyLang(next) {
  lang = next === "en" ? "en" : "ru";
  try { localStorage.setItem(LANG_KEY, lang); } catch (e) {}
  document.documentElement.lang = HTML_LANG[lang];

  document.querySelectorAll("[data-i18n]").forEach(function (el) {
    const key = el.getAttribute("data-i18n");
    const text = t(key);
    if (el.tagName === "TITLE") el.textContent = text;
    else el.textContent = text;
  });

  document.querySelectorAll("[data-i18n-html]").forEach(function (el) {
    el.innerHTML = t(el.getAttribute("data-i18n-html"));
  });

  document.querySelectorAll("meta[data-i18n-content]").forEach(function (el) {
    el.setAttribute("content", t(el.getAttribute("data-i18n-content")));
  });

  document.querySelectorAll("[data-i18n-alt]").forEach(function (el) {
    el.setAttribute("alt", t(el.getAttribute("data-i18n-alt")));
  });

  document.querySelectorAll("[data-i18n-aria]").forEach(function (el) {
    el.setAttribute("aria-label", t(el.getAttribute("data-i18n-aria")));
  });

  document.querySelectorAll(".lang button").forEach(function (b) {
    const active = b.getAttribute("data-lang") === lang;
    b.classList.toggle("is-active", active);
    b.setAttribute("aria-pressed", active ? "true" : "false");
  });

  applyTheme(currentTheme(), false);
}

/* ── Тема ─────────────────────────────────────────────── */

const THEME_KEY = "orcaaudit-theme";
const META_LIGHT = "#F2EFE6";
const META_DARK = "#121417";

function currentTheme() {
  return document.documentElement.getAttribute("data-theme") === "dark" ? "dark" : "light";
}

function applyTheme(mode, persist) {
  const dark = mode === "dark";
  const root = document.documentElement;
  root.setAttribute("data-theme", dark ? "dark" : "light");

  if (persist) {
    try { localStorage.setItem(THEME_KEY, dark ? "dark" : "light"); } catch (e) {}
  }

  const meta = document.querySelector('meta[name="theme-color"]');
  if (meta) meta.setAttribute("content", dark ? META_DARK : META_LIGHT);

  const btn = document.querySelector("[data-theme-toggle]");
  if (btn) {
    const label = t(dark ? "a11y.themeToLight" : "a11y.themeToDark");
    btn.setAttribute("aria-label", label);
    btn.setAttribute("title", label);
  }
}

function wireTheme() {
  const btn = document.querySelector("[data-theme-toggle]");
  if (btn) {
    btn.addEventListener("click", function () {
      applyTheme(currentTheme() === "dark" ? "light" : "dark", true);
    });
  }

  if (!window.matchMedia) return;
  const mq = window.matchMedia("(prefers-color-scheme: dark)");
  function followSystem(e) {
    if (new URLSearchParams(location.search).get("theme")) return;
    let saved = null;
    try { saved = localStorage.getItem(THEME_KEY); } catch (err) {}
    if (!saved) applyTheme(e.matches ? "dark" : "light", false);
  }
  if (mq.addEventListener) mq.addEventListener("change", followSystem);
  else if (mq.addListener) mq.addListener(followSystem);
}

/* ── Ссылки на репозиторий ────────────────────────────── */

function wireRepo() {
  document.querySelectorAll("[data-repo]").forEach(function (el) {
    const path = el.getAttribute("data-repo");
    el.setAttribute("href", REPO + path);
    if (!el.getAttribute("target")) el.setAttribute("target", "_blank");
    el.setAttribute("rel", "noopener");
  });
}

/* ── Меню ─────────────────────────────────────────────── */

function wireMenu() {
  const burger = document.querySelector(".burger");
  const nav = document.querySelector(".nav");
  if (!burger || !nav) return;

  function setOpen(open) {
    nav.classList.toggle("is-open", open);
    burger.setAttribute("aria-expanded", open ? "true" : "false");
  }

  burger.addEventListener("click", function () {
    setOpen(!nav.classList.contains("is-open"));
  });

  nav.querySelectorAll("a").forEach(function (a) {
    a.addEventListener("click", function () { setOpen(false); });
  });

  document.addEventListener("keydown", function (e) {
    if (e.key === "Escape") setOpen(false);
  });

  document.addEventListener("click", function (e) {
    if (!nav.classList.contains("is-open")) return;
    if (nav.contains(e.target) || burger.contains(e.target)) return;
    setOpen(false);
  });
}

/* ── Копирование ──────────────────────────────────────── */

function copyText(text) {
  function legacy() {
    return new Promise(function (resolve, reject) {
      try {
        const ta = document.createElement("textarea");
        ta.value = text;
        ta.setAttribute("readonly", "");
        ta.style.position = "fixed";
        ta.style.top = "-1000px";
        document.body.appendChild(ta);
        ta.select();
        document.execCommand("copy");
        document.body.removeChild(ta);
        resolve();
      } catch (err) { reject(err); }
    });
  }

  if (navigator.clipboard && navigator.clipboard.writeText) {
    return navigator.clipboard.writeText(text).catch(legacy);
  }
  return legacy();
}

const CHECK_SVG = '<svg width="15" height="15" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2.4" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true"><path d="M20 6 9 17l-5-5"/></svg>';
const COPY_SVG = '<svg width="15" height="15" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.8" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true"><rect x="9" y="9" width="11" height="11" rx="2"/><path d="M5 15V5a2 2 0 0 1 2-2h8"/></svg>';

function wireCopy() {
  document.querySelectorAll(".copy").forEach(function (btn) {
    const targetId = btn.getAttribute("data-copy");
    const target = targetId ? document.getElementById(targetId) : null;
    if (!target) return;

    btn.innerHTML = COPY_SVG;

    btn.addEventListener("click", function () {
      copyText(target.textContent.trim()).then(function () {
        btn.classList.add("is-done");
        btn.innerHTML = CHECK_SVG;
        setTimeout(function () {
          btn.classList.remove("is-done");
          btn.innerHTML = COPY_SVG;
        }, 1600);
      }).catch(function () {});
    });
  });
}

/* ── Вкладки на странице загрузки ─────────────────────── */

function wireTabs() {
  const tabs = Array.prototype.slice.call(document.querySelectorAll(".tab"));
  if (!tabs.length) return;

  function select(name) {
    tabs.forEach(function (tab) {
      const on = tab.getAttribute("data-tab") === name;
      tab.setAttribute("aria-selected", on ? "true" : "false");
      tab.setAttribute("tabindex", on ? "0" : "-1");
    });
    document.querySelectorAll("[data-panel]").forEach(function (panel) {
      panel.hidden = panel.getAttribute("data-panel") !== name;
    });
  }

  tabs.forEach(function (tab, i) {
    tab.addEventListener("click", function () {
      select(tab.getAttribute("data-tab"));
    });
    tab.addEventListener("keydown", function (e) {
      const keys = ["ArrowRight", "ArrowLeft", "ArrowDown", "ArrowUp"];
      if (keys.indexOf(e.key) === -1) return;
      e.preventDefault();
      const forward = e.key === "ArrowRight" || e.key === "ArrowDown";
      const next = (i + (forward ? 1 : tabs.length - 1)) % tabs.length;
      tabs[next].focus();
      select(tabs[next].getAttribute("data-tab"));
    });
  });

  const fromHash = function () {
    const h = (location.hash || "").replace("#", "");
    if (h === "win" || h === "linux") select(h);
  };
  fromHash();
  window.addEventListener("hashchange", fromHash);
}

/* ── Оглавление документации ──────────────────────────── */

function wireToc() {
  const links = Array.prototype.slice.call(document.querySelectorAll(".toc a"));
  if (!links.length || !("IntersectionObserver" in window)) return;

  const map = {};
  links.forEach(function (a) {
    const id = a.getAttribute("href").slice(1);
    const section = document.getElementById(id);
    if (section) map[id] = a;
  });

  const io = new IntersectionObserver(function (entries) {
    entries.forEach(function (entry) {
      if (!entry.isIntersecting) return;
      links.forEach(function (a) { a.classList.remove("active"); });
      const link = map[entry.target.id];
      if (link) link.classList.add("active");
    });
  }, { rootMargin: "-96px 0px -70% 0px" });

  Object.keys(map).forEach(function (id) {
    io.observe(document.getElementById(id));
  });
}

/* ── Запуск ───────────────────────────────────────────── */

document.addEventListener("DOMContentLoaded", function () {
  wireRepo();
  wireTheme();
  applyLang(lang);
  wireMenu();
  wireCopy();
  wireTabs();
  wireToc();

  document.querySelectorAll(".lang button").forEach(function (b) {
    b.addEventListener("click", function () {
      applyLang(b.getAttribute("data-lang"));
    });
  });
});
