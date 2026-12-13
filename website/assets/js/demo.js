/* OrcaAudit — интерактивная демонстрация интерфейса.
   Всё работает локально: сеть, файлы и система не затрагиваются. */

(function () {
  "use strict";

  var $ = function (sel, root) { return (root || document).querySelector(sel); };
  var $$ = function (sel, root) { return Array.prototype.slice.call((root || document).querySelectorAll(sel)); };

  /* ── Иконки ───────────────────────────────────────────── */

  var ICONS = {
    dashboard: '<svg width="20" height="20" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.6" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true"><rect x="3" y="3" width="7" height="7" rx="1.5"/><rect x="14" y="3" width="7" height="7" rx="1.5"/><rect x="3" y="14" width="7" height="7" rx="1.5"/><rect x="14" y="14" width="7" height="7" rx="1.5"/></svg>',
    scan: '<svg width="20" height="20" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.6" stroke-linecap="round" aria-hidden="true"><circle cx="12" cy="12" r="9"/><circle cx="12" cy="12" r="4.5"/><path d="M12 12 18.5 5.5"/></svg>',
    protocols: '<svg width="20" height="20" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.6" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true"><path d="m12 3 9 5-9 5-9-5 9-5Z"/><path d="m3 13 9 5 9-5"/></svg>',
    web: '<svg width="20" height="20" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.6" aria-hidden="true"><circle cx="12" cy="12" r="9"/><path d="M3 12h18M12 3c3 3.4 3 14.6 0 18M12 3c-3 3.4-3 14.6 0 18"/></svg>',
    wireless: '<svg width="20" height="20" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.6" stroke-linecap="round" aria-hidden="true"><path d="M2.5 8.8a15 15 0 0 1 19 0"/><path d="M5.6 12.2a10.5 10.5 0 0 1 12.8 0"/><path d="M8.7 15.6a6 6 0 0 1 6.6 0"/><circle cx="12" cy="19" r="1" fill="currentColor" stroke="none"/></svg>',
    lab: '<svg width="20" height="20" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.6" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true"><path d="M9 3h6"/><path d="M10 3v6.2L4.6 19a2 2 0 0 0 1.7 3h11.4a2 2 0 0 0 1.7-3L14 9.2V3"/><path d="M7.5 15h9"/></svg>',
    rules: '<svg width="20" height="20" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.6" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true"><path d="M12 3 5 6v6c0 4.2 3 7.4 7 9 4-1.6 7-4.8 7-9V6l-7-3Z"/><path d="m9 12 2 2 4-4"/></svg>',
    plugins: '<svg width="20" height="20" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.6" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true"><path d="M9 3h4v2.6a2.4 2.4 0 1 0 4 0V3h4v6h-2.6a2.4 2.4 0 1 0 0 4H21v8h-8v-2.6a2.4 2.4 0 1 0-4 0V21H3v-6h2.6a2.4 2.4 0 1 0 0-4H3V3h6"/></svg>',
    findings: '<svg width="20" height="20" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.6" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true"><path d="M12 3 2.6 20.2h18.8L12 3Z"/><path d="M12 9v5"/><circle cx="12" cy="17.6" r="1" fill="currentColor" stroke="none"/></svg>'
  };

  $$("[data-icon]").forEach(function (el) {
    el.innerHTML = ICONS[el.getAttribute("data-icon")] || "";
  });

  /* ── Служебное ────────────────────────────────────────── */

  function nowTime() {
    return new Date().toLocaleTimeString("ru-RU", { hour: "2-digit", minute: "2-digit", second: "2-digit", hour12: false });
  }

  function nowShort() {
    return new Date().toLocaleTimeString("ru-RU", { hour: "2-digit", minute: "2-digit", hour12: false });
  }

  function plural(n, forms) {
    var a = Math.abs(n) % 100;
    var b = a % 10;
    if (a > 10 && a < 20) return forms[2];
    if (b > 1 && b < 5) return forms[1];
    if (b === 1) return forms[0];
    return forms[2];
  }

  function toast(message, kind, ms) {
    var box = $("#toasts");
    if (!box) return;
    var el = document.createElement("div");
    el.className = "toast" + (kind ? " " + kind : "");
    el.setAttribute("role", "status");
    el.textContent = message;
    box.appendChild(el);
    setTimeout(function () {
      el.style.transition = "opacity .18s ease, transform .18s ease";
      el.style.opacity = "0";
      el.style.transform = "translateY(4px)";
      setTimeout(function () { el.remove(); }, 200);
    }, ms || 2800);
  }

  function copyText(text) {
    if (navigator.clipboard && navigator.clipboard.writeText) {
      return navigator.clipboard.writeText(text);
    }
    return new Promise(function (resolve, reject) {
      try {
        var ta = document.createElement("textarea");
        ta.value = text;
        ta.setAttribute("readonly", "");
        ta.style.position = "fixed";
        ta.style.top = "-1000px";
        document.body.appendChild(ta);
        ta.select();
        document.execCommand("copy");
        ta.remove();
        resolve();
      } catch (err) { reject(err); }
    });
  }

  function downloadFile(name, text, mime) {
    var blob = new Blob([text], { type: mime || "text/plain;charset=utf-8" });
    var url = URL.createObjectURL(blob);
    var a = document.createElement("a");
    a.href = url;
    a.download = name;
    document.body.appendChild(a);
    a.click();
    a.remove();
    setTimeout(function () { URL.revokeObjectURL(url); }, 1500);
  }

  function logLine(text, kind) {
    var body = $("#logBody");
    if (!body) return;
    var row = document.createElement("div");
    var time = document.createElement("span");
    time.className = "t";
    time.textContent = nowTime();
    row.appendChild(time);
    var msg = document.createElement("span");
    if (kind) msg.className = kind;
    msg.textContent = text;
    row.appendChild(msg);
    body.appendChild(row);
    body.scrollTop = body.scrollHeight;
  }

  function setStatus(text) {
    var el = $("#statusText");
    if (el) el.textContent = text;
  }

  /* ── Журнал ───────────────────────────────────────────── */

  var logOpen = false;

  function toggleLog(open) {
    logOpen = typeof open === "boolean" ? open : !logOpen;
    var dock = $("#logDock");
    var btn = $("#logToggle");
    if (!dock || !btn) return;
    dock.classList.toggle("is-open", logOpen);
    btn.classList.toggle("is-on", logOpen);
    btn.setAttribute("aria-pressed", logOpen ? "true" : "false");
    if (logOpen) {
      var body = $("#logBody");
      if (!body.children.length) logLine("Журнал очищен");
      body.scrollTop = body.scrollHeight;
    }
  }

  $("#logToggle").addEventListener("click", function () { toggleLog(); });
  $("#logClose").addEventListener("click", function () { toggleLog(false); });
  $("#logClear").addEventListener("click", function () {
    $("#logBody").innerHTML = "";
    logLine("Журнал очищен");
    toast("Журнал очищен");
  });

  /* ── Модальные окна ───────────────────────────────────── */

  var modalAction = null;
  var lastFocus = null;

  function openModal(title, bodyHTML, footHTML, action) {
    lastFocus = document.activeElement;
    $("#modalTitle").textContent = title;
    $("#modalBody").innerHTML = bodyHTML;
    $("#modalFoot").innerHTML = footHTML || '<button class="btn" type="button" data-modal-act="close">Закрыть</button>';
    modalAction = action || null;
    $("#modalLayer").hidden = false;
    document.body.style.overflow = "hidden";
    $("#modalClose").focus();
  }

  function closeModal() {
    $("#modalLayer").hidden = true;
    document.body.style.overflow = "";
    modalAction = null;
    if (lastFocus && lastFocus.focus) lastFocus.focus();
  }

  $("#modalClose").addEventListener("click", closeModal);
  $("#modalLayer").addEventListener("click", function (e) {
    if (e.target === $("#modalLayer")) closeModal();
  });
  $("#modalFoot").addEventListener("click", function (e) {
    var btn = e.target.closest("[data-modal-act]");
    if (!btn) return;
    var act = btn.getAttribute("data-modal-act");
    if (act === "close") { closeModal(); return; }
    if (modalAction) modalAction(act, btn);
  });

  function openAbout() {
    openModal("О программе",
      '<div style="display:flex;gap:14px;align-items:center;margin-bottom:14px">' +
        '<img src="assets/img/icon.png" alt="" width="56" height="56" style="border-radius:12px">' +
        '<div><b style="font-size:17px;color:#F1F5F9">OrcaAudit 1.0.0</b>' +
        '<div style="color:#94A3B8;font-size:12px;margin-top:2px">Аудит сети и веб-приложений · C++17 · Qt 6</div></div>' +
      '</div>' +
      '<p>Демонстрационная страница повторяет интерфейс настольного приложения. Ни один запрос не уходит в сеть: все результаты, адреса и находки — показательные.</p>' +
      '<h3>Лицензия</h3><p>GPL-3.0-or-later. Исходный код открыт, сборка возможна на Windows и Linux.</p>' +
      '<h3>Ссылки</h3><p><a href="index.html">Сайт проекта</a> · <a href="download.html">Загрузка</a> · <a href="docs.html">Документация</a></p>',
      '<button class="btn" type="button" data-modal-act="close">Закрыть</button>');
  }

  function openSettings() {
    openModal("Параметры",
      '<label style="display:block;margin-bottom:12px"><span class="field-label">Язык отчёта</span>' +
        '<select class="select" id="setLang"><option>Русский</option><option>English</option></select></label>' +
      '<label style="display:block;margin-bottom:12px"><span class="field-label">Таймаут по умолчанию, мс</span>' +
        '<input class="input" id="setTimeout" type="number" value="900" min="100" step="100"></label>' +
      '<label style="display:block;margin-bottom:12px"><span class="field-label">Формат отчёта по умолчанию</span>' +
        '<select class="select" id="setFormat"><option>HTML</option><option>JSON</option></select></label>' +
      '<label class="check" style="margin:12px 0"><input type="checkbox" checked>Открывать журнал при запуске</label>' +
      '<label class="check" style="margin:12px 0"><input type="checkbox" checked>Сохранять историю сканирований</label>' +
      '<label class="check" style="margin:12px 0"><input type="checkbox">Проверять обновления при запуске</label>' +
      '<p style="color:#64748B;font-size:12px;margin-top:14px">В демонстрации настройки не сохраняются между перезагрузками страницы.</p>',
      '<button class="btn ghost" type="button" data-modal-act="close">Отмена</button>' +
      '<button class="btn primary" type="button" data-modal-act="save">Сохранить</button>',
      function (act) {
        if (act !== "save") return;
        var lang = $("#setLang").value;
        toast("Настройки сохранены · отчёт: " + lang, "ok");
        logLine("Настройки сохранены · язык отчёта: " + lang);
        closeModal();
      });
  }

  function openHistory() {
    var rows = [
      ["12:41", "192.168.1.10", "1–1024", "17", "7"],
      ["11:58", "10.0.2.15", "22, 80, 443, 5432", "6", "2"],
      ["10:22", "эта машина", "1–1024", "4", "0"],
      ["09:47", "192.168.1.0/24", "1–1024", "38", "12"]
    ].map(function (r) {
      return "<tr><td>" + r[0] + "</td><td>" + r[1] + "</td><td>" + r[2] + "</td><td>" + r[3] + "</td><td>" + r[4] + "</td></tr>";
    }).join("");
    openModal("История сканирований",
      '<p style="margin-top:0">Последние запуски этого рабочего пространства. Отчёт можно открыть повторно из списка.</p>' +
      '<table><thead><tr><th>Время</th><th>Цель</th><th>Порты</th><th>Открыто</th><th>Находки</th></tr></thead><tbody>' + rows + '</tbody></table>',
      '<button class="btn" type="button" data-modal-act="close">Закрыть</button>');
  }

  function openSavedNetworks() {
    openModal("Сохранённые сети",
      '<p style="margin-top:0">Профили NetworkManager. Пароли хранятся в <code>/etc/NetworkManager/system-connections</code> и доступны только root — в демонстрации они не читаются.</p>' +
      '<table><thead><tr><th>SSID</th><th>Защита</th><th>Последнее подключение</th></tr></thead><tbody>' +
      '<tr><td>OrcaLab</td><td>WPA2</td><td>сегодня, 12:38</td></tr>' +
      '<tr><td>MTS_Home</td><td>WPA2</td><td>вчера, 21:14</td></tr>' +
      '</tbody></table>',
      '<button class="btn" type="button" data-modal-act="close">Закрыть</button>');
  }

  /* ── Экспорт отчёта ───────────────────────────────────── */

  function openExport() {
    openModal("Экспорт отчёта",
      '<p style="margin-top:0">Отчёт собирается из последнего сканирования. В демонстрации файл скачается по-настоящему — его можно открыть и посмотреть.</p>' +
      '<label style="display:block;margin-bottom:12px"><span class="field-label">Формат</span>' +
        '<select class="select" id="exportFormat"><option value="html">HTML — читаемый отчёт</option><option value="json">JSON — машинный формат</option></select></label>' +
      '<label class="check" style="margin:10px 0"><input type="checkbox" id="exportFindings" checked>Находки и рекомендации</label>' +
      '<label class="check" style="margin:10px 0"><input type="checkbox" id="exportPorts" checked>Открытые порты и сервисы</label>' +
      '<label class="check" style="margin:10px 0"><input type="checkbox" id="exportWs" checked>Рабочее пространство и разрешение</label>',
      '<button class="btn ghost" type="button" data-modal-act="close">Отмена</button>' +
      '<button class="btn primary" type="button" data-modal-act="export">Экспортировать</button>',
      function (act) {
        if (act !== "export") return;
        var format = $("#exportFormat").value;
        var withFindings = $("#exportFindings").checked;
        var withPorts = $("#exportPorts").checked;
        var withWs = $("#exportWs").checked;
        var stamp = new Date();

        if (format === "json") {
          var payload = {
            tool: "OrcaAudit",
            version: "1.0.0",
            generated: stamp.toISOString(),
            note: "Демонстрационные данные",
            target: "192.168.1.10",
            workspace: withWs ? { permission: "Учебный стенд OrcaAudit", scope: "127.0.0.1, локальная сеть" } : undefined,
            ports: withPorts ? PORTS : undefined,
            findings: withFindings ? FINDINGS : undefined
          };
          downloadFile("OrcaAudit-demo-report.json", JSON.stringify(payload, null, 2), "application/json;charset=utf-8");
        } else {
          var findingsHTML = withFindings ? FINDINGS.map(function (f) {
            return '<section class="f"><h3>' + esc(f.title) + '</h3>' +
              '<p class="m">ID: ' + esc(f.id) + ' · Уровень: ' + esc(f.sevLabel) + ' · Хост: ' + esc(f.host) + ' · Порт: ' + f.port + '</p>' +
              '<p>' + esc(f.desc) + '</p>' +
              '<p><b>Доказательства:</b> <code>' + esc(f.evidence) + '</code></p>' +
              '<p class="r"><b>Рекомендация:</b> ' + esc(f.reco) + '</p></section>';
          }).join("") : "";
          var portsHTML = withPorts ? '<table><thead><tr><th>Хост</th><th>Порт</th><th>Протокол</th><th>Состояние</th><th>Сервис</th><th>Версия</th></tr></thead><tbody>' +
            PORTS.map(function (p) {
              return '<tr><td>' + esc(p.host) + '</td><td>' + p.port + '</td><td>' + esc(p.proto) + '</td><td>' + esc(p.state) + '</td><td>' + esc(p.service) + '</td><td>' + esc(p.version) + '</td></tr>';
            }).join("") + '</tbody></table>' : "";
          var html = '<!DOCTYPE html><html lang="ru"><head><meta charset="utf-8"><title>OrcaAudit — отчёт</title>' +
            '<style>body{font:14px/1.6 -apple-system,Segoe UI,sans-serif;max-width:900px;margin:40px auto;padding:0 20px;color:#1e293b}h1{margin:0 0 4px}h2{margin-top:34px}table{width:100%;border-collapse:collapse;font-size:12px}th,td{padding:7px 9px;border-bottom:1px solid #e2e8f0;text-align:left}th{background:#f8fafc}.f{border-top:1px solid #e2e8f0;padding-top:12px;margin-top:16px}.m{color:#64748b;font-size:12px}.r{background:#f0fdf4;border-left:3px solid #10b981;padding:8px 12px}code{background:#f1f5f9;padding:1px 5px;border-radius:4px}.note{color:#64748b;font-size:12px}</style></head><body>' +
            '<h1>OrcaAudit — отчёт</h1><p class="note">Сформирован ' + stamp.toLocaleString("ru-RU") + ' · версия 1.0.0 · демонстрационные данные</p>' +
            '<h2>Цель</h2><p>192.168.1.10 · диапазон портов 1–1024, 3306, 5432, 6379, 8080, 8443</p>' +
            (withWs ? '<h2>Разрешение</h2><p>Учебный стенд OrcaAudit · область: 127.0.0.1, локальная сеть · до 31.12.2026</p>' : "") +
            (withFindings ? '<h2>Находки · ' + FINDINGS.length + '</h2>' + findingsHTML : "") +
            (withPorts ? '<h2>Порты</h2>' + portsHTML : "") +
            '<p class="note" style="margin-top:36px">OrcaAudit · GPL-3.0-or-later · демонстрационная страница</p>' +
            '</body></html>';
          downloadFile("OrcaAudit-demo-report.html", html, "text/html;charset=utf-8");
        }

        closeModal();
        toast("Отчёт сформирован · " + (format === "json" ? "JSON" : "HTML"), "ok");
        logLine("Экспортирован отчёт demo-report." + format);
        setStatus("Отчёт сформирован · " + nowShort());
      });
  }

  function esc(s) {
    return String(s).replace(/[&<>"']/g, function (c) {
      return ({ "&": "&amp;", "<": "&lt;", ">": "&gt;", '"': "&quot;", "'": "&#39;" })[c];
    });
  }

  /* ── Навигация по экранам ─────────────────────────────── */

  var screens = $$(".screen");
  var navButtons = $$(".nav-btn");

  function setScreen(name, silent) {
    var screen = $("#screen-" + name);
    if (!screen) return;

    screens.forEach(function (s) { s.classList.toggle("is-active", s === screen); });
    navButtons.forEach(function (b) {
      var on = b.getAttribute("data-screen") === name;
      b.classList.toggle("is-active", on);
      if (on) b.setAttribute("aria-current", "page");
      else b.removeAttribute("aria-current");
    });

    var crumb = screen.getAttribute("data-crumb");
    if (crumb) $("#crumb").textContent = crumb;
    screen.scrollTop = 0;

    if (!silent) {
      var title = screen.getAttribute("data-title") || name;
      setStatus("Открыт раздел «" + title + "»");
      try { history.replaceState(null, "", "#" + name); } catch (e) {}
      closeMenu();
    }
  }

  navButtons.forEach(function (btn) {
    var label = btn.querySelector("span");
    if (label) {
      btn.setAttribute("aria-label", label.textContent);
      btn.title = label.textContent;
    }
    btn.addEventListener("click", function () {
      setScreen(btn.getAttribute("data-screen"));
    });
  });

  $$("[data-goto]").forEach(function (card) {
    function go() { setScreen(card.getAttribute("data-goto")); }
    card.addEventListener("click", function (e) {
      if (e.target.closest("a, button")) return;
      go();
    });
    card.addEventListener("keydown", function (e) {
      if (e.key === "Enter" || e.key === " ") { e.preventDefault(); go(); }
    });
  });

  function routeFromHash() {
    var h = (location.hash || "").replace("#", "");
    if (h.indexOf("screen-") === 0) h = h.slice(7);
    if ($("#screen-" + h)) setScreen(h);
  }

  window.addEventListener("hashchange", routeFromHash);

  /* ── Меню приложения ──────────────────────────────────── */

  function closeMenu() {
    var pop = $("#menuPop");
    var btn = $("#menuBtn");
    if (!pop || !btn) return;
    pop.hidden = true;
    btn.setAttribute("aria-expanded", "false");
  }

  $("#menuBtn").addEventListener("click", function (e) {
    e.stopPropagation();
    var pop = $("#menuPop");
    var open = pop.hidden;
    pop.hidden = !open;
    $("#menuBtn").setAttribute("aria-expanded", open ? "true" : "false");
  });

  document.addEventListener("click", function (e) {
    if (!e.target.closest(".menu-wrap")) closeMenu();
  });

  $$("#menuPop [data-menu]").forEach(function (item) {
    item.addEventListener("click", function () {
      var action = item.getAttribute("data-menu");
      closeMenu();
      if (action === "export") openExport();
      else if (action === "history") openHistory();
      else if (action === "workspace") { toast("Workspace сохранён · lab-workspace.json", "ok"); logLine("Workspace сохранён"); }
      else if (action === "log") toggleLog(true);
      else if (action === "settings") openSettings();
      else if (action === "about") openAbout();
      else if (action === "site") location.href = "index.html";
    });
  });

  $("#exportBtn").addEventListener("click", openExport);

  /* ── Сканирование ─────────────────────────────────────── */

  var PORTS = [
    { host: "192.168.1.10", port: 21, proto: "tcp", state: "открыт", service: "ftp", version: "vsftpd 2.3.4", banner: "220 (vsFTPd 2.3.4)" },
    { host: "192.168.1.10", port: 22, proto: "tcp", state: "открыт", service: "ssh", version: "OpenSSH 7.4", banner: "SSH-2.0-OpenSSH_7.4" },
    { host: "192.168.1.10", port: 53, proto: "tcp", state: "открыт", service: "domain", version: "dnsmasq 2.80", banner: "dnsmasq-2.80" },
    { host: "192.168.1.10", port: 80, proto: "tcp", state: "открыт", service: "http", version: "nginx 1.18.0", banner: "HTTP/1.1 200 OK · Server: nginx/1.18.0" },
    { host: "192.168.1.10", port: 443, proto: "tcp", state: "открыт", service: "https", version: "nginx 1.18.0", banner: "TLS 1.2 · Let's Encrypt" },
    { host: "192.168.1.10", port: 445, proto: "tcp", state: "открыт", service: "smb", version: "Samba 4.11.6", banner: "SMB2 · signing disabled" },
    { host: "192.168.1.10", port: 161, proto: "udp", state: "открыт", service: "snmp", version: "net-snmp 5.7.3", banner: "SNMPv1 · community public" },
    { host: "192.168.1.10", port: 3306, proto: "tcp", state: "открыт", service: "mysql", version: "MySQL 5.7.33", banner: "5.7.33-0ubuntu0.18.04.1" },
    { host: "192.168.1.10", port: 8080, proto: "tcp", state: "открыт", service: "http-proxy", version: "Apache Tomcat 9.0.31", banner: "HTTP/1.1 200 · X-Powered-By: JSP/2.3" },
    { host: "10.0.2.15", port: 22, proto: "tcp", state: "открыт", service: "ssh", version: "OpenSSH 8.9", banner: "SSH-2.0-OpenSSH_8.9p1" },
    { host: "10.0.2.15", port: 5432, proto: "tcp", state: "открыт", service: "postgresql", version: "PostgreSQL 14.5", banner: "PostgreSQL 14.5 on x86_64-pc-linux-gnu" },
    { host: "10.0.2.15", port: 6379, proto: "tcp", state: "открыт", service: "redis", version: "Redis 6.0.16", banner: "redis_version:6.0.16" },
    { host: "192.168.1.10", port: 179, proto: "tcp", state: "закрыт", service: "bgp", version: "—", banner: "—" }
  ];

  var scanStep = 0;
  var scanRunning = false;
  var scanTimer = null;

  function showScanStep(i) {
    scanStep = Math.max(0, Math.min(2, i));
    $$(".wstep").forEach(function (el, idx) { el.classList.toggle("is-active", idx === scanStep); });
    $("#stepLabel").textContent = "Шаг " + (scanStep + 1) + " из 3 · " + ["Цель", "Методы", "Результат"][scanStep];
    $("#wizBack").disabled = scanStep === 0;
    $("#wizNext").style.display = scanStep === 2 ? "none" : "";
    $("#wizNext").textContent = scanStep === 0 ? "Далее" : "К результату";
    updatePreview();
    if (scanStep === 2) $("#scanStart").focus();
  }

  function targetValue() {
    return ($("#scanTarget").value || "").trim();
  }

  function updatePreview() {
    var target = targetValue();
    var ports = ($("#scanPorts").value || "").trim() || "1-1024";
    var exclude = ($("#scanExclude").value || "").trim();
    var timeout = ($("#scanTimeout").value || "").trim() || "900";
    var threads = ($("#scanThreads").value || "").trim() || "64";
    var safe = $("#safeMode").checked;
    var perm = $("#permCheck").checked;

    var targetLabel = target ? esc(target) : "эта машина";
    var summary = "Цель: <b>" + targetLabel + "</b><br>Порты: " + esc(ports) +
      (exclude ? "<br>Исключено: " + esc(exclude) : "") +
      "<br>Режим: " + (safe ? "безопасный" : "SYN + баннеры") + " · " + esc(threads) + " потоков";

    var summary2 = "Цель: <b>" + targetLabel + "</b><br>Методы: " +
      (safe ? "TCP connect, ICMP" : "ICMP, SYN, баннеры, TTL, HTTP") +
      "<br>Проверки: " + (safe ? "без активных проверок" : "TLS, SMB, CVE");

    if ($("#previewSummary")) $("#previewSummary").innerHTML = summary;
    if ($("#previewSummary2")) $("#previewSummary2").innerHTML = summary2;

    var command = "orcaaudit scan " + (target ? "--target " + target : "--local") +
      " --ports " + ports.replace(/\s+/g, "") +
      (exclude ? " --exclude " + exclude.replace(/\s+/g, "") : "") +
      " --timeout " + timeout + " --threads " + threads +
      (safe ? " --safe" : " --syn --banners --os-ttl --web-headers --checks tls,smb,cve");

    $$(".js-cmd").forEach(function (el) { el.textContent = command; });

    var ok = !target || perm;
    ["#readyNote", "#readyNote2"].forEach(function (sel) {
      var el = $(sel);
      if (!el) return;
      el.classList.toggle("ok", ok);
      el.textContent = ok ? "Готово к запуску · права root" : "Нужно разрешение владельца";
    });
  }

  $("#wizNext").addEventListener("click", function () {
    if (scanStep === 0 && targetValue() && !$("#permCheck").checked) {
      toast("Укажите разрешение владельца или очистите цель", "err");
      return;
    }
    if (scanStep < 2) showScanStep(scanStep + 1);
    if (scanStep === 2) {
      setStatus("Шаг 3 · запустите сканирование");
      setTimeout(function () { $("#scanStart").scrollIntoView({ block: "nearest", behavior: "smooth" }); }, 60);
    }
  });

  $("#wizBack").addEventListener("click", function () {
    if (scanStep > 0) showScanStep(scanStep - 1);
  });

  ["#scanTarget", "#scanPorts", "#scanExclude", "#scanTimeout", "#scanThreads", "#safeMode", "#permCheck"].forEach(function (sel) {
    var el = $(sel);
    if (el) el.addEventListener("input", updatePreview);
    if (el) el.addEventListener("change", updatePreview);
  });

  $("#refreshAddr").addEventListener("click", function () {
    toast("Адреса обновлены · 3 активных интерфейса", "ok");
    logLine("Обновлён список адресов: 127.0.0.1, 192.168.1.10, 10.0.2.15");
  });

  function scanPercent(value) {
    $("#scanFill").style.width = value + "%";
    $("#scanPct").textContent = Math.round(value) + "%";
  }

  function startScan() {
    if (scanRunning) return;
    if (targetValue() && !$("#permCheck").checked) {
      toast("Без разрешения владельца удалённая проверка запрещена", "err");
      showScanStep(0);
      return;
    }

    scanRunning = true;
    $("#scanStart").disabled = true;
    $("#scanStop").disabled = false;
    $("#scanHint").textContent = "Сканирование " + (targetValue() || "этой машины") + " · SYN + баннеры";
    setStatus("Сканирование…");
    $("#scanRows").innerHTML = '<tr class="empty-row"><td colspan="7">Идёт сканирование…</td></tr>';
    $("#portDetail").textContent = "Детали порта: выберите строку в таблице.";
    scanPercent(0);
    logLine("Старт сканирования: " + (targetValue() || "эта машина") + " · порты 1–1024, 3306, 5432, 6379, 8080, 8443");

    var pct = 0;
    scanTimer = setInterval(function () {
      pct = Math.min(100, pct + 5 + Math.random() * 8);
      scanPercent(pct);
      if (pct >= 100) {
        clearInterval(scanTimer);
        scanTimer = null;
        setTimeout(finishScan, 260);
      }
    }, 90);
  }

  function finishScan() {
    scanRunning = false;
    $("#scanStart").disabled = false;
    $("#scanStop").disabled = true;
    $("#scanHint").textContent = "Готово · найдено 12 открытых портов, 7 замечаний";
    setStatus("Сканирование завершено · 12 открытых портов");

    var tbody = $("#scanRows");
    tbody.innerHTML = "";
    PORTS.forEach(function (p, i) {
      var tr = document.createElement("tr");
      tr.setAttribute("data-port", String(i));
      [p.host, String(p.port), p.proto, p.state, p.service, p.version, p.banner].forEach(function (value, col) {
        var td = document.createElement("td");
        if (col === 2 || col === 6) td.className = "mono";
        td.textContent = value;
        if (col === 3) td.style.color = p.state === "открыт" ? "#34D399" : "#7A9AB0";
        tr.appendChild(td);
      });
      tbody.appendChild(tr);
    });

    $("#kpiTime").textContent = nowShort();
    $("#kpiPorts").textContent = "17";
    logLine("Сканирование завершено: 12 открытых портов, 7 находок", "ok");
    toast("Сканирование завершено · 7 находок", "ok");
    selectPort(0);
  }

  function stopScan() {
    if (!scanRunning) return;
    clearInterval(scanTimer);
    scanTimer = null;
    scanRunning = false;
    $("#scanStart").disabled = false;
    $("#scanStop").disabled = true;
    $("#scanHint").textContent = "Остановлено пользователем на " + $("#scanPct").textContent;
    setStatus("Сканирование остановлено");
    logLine("Сканирование остановлено пользователем", "warn");
    toast("Сканирование остановлено", "warn");
  }

  function selectPort(index) {
    var p = PORTS[index];
    if (!p) return;
    $$("#scanRows tr[data-port]").forEach(function (tr) {
      tr.classList.toggle("is-selected", Number(tr.getAttribute("data-port")) === index);
    });
    $("#portDetail").textContent =
      "Порт: " + p.port + "/" + p.proto + "\n" +
      "Состояние: " + p.state + "\n" +
      "Служба: " + p.service + " (" + p.version + ")\n" +
      "Баннер: " + p.banner + "\n" +
      "ОС по TTL: Linux (64) · задержка 1.2 мс";
  }

  $("#scanStart").addEventListener("click", startScan);
  $("#scanStop").addEventListener("click", stopScan);
  $("#scanRows").addEventListener("click", function (e) {
    var tr = e.target.closest("tr[data-port]");
    if (tr) selectPort(Number(tr.getAttribute("data-port")));
  });

  /* ── Протоколы ────────────────────────────────────────── */

  function wireSegment(buttonAttr, paneAttr) {
    var buttons = $$("[" + buttonAttr + "]");
    buttons.forEach(function (btn) {
      btn.addEventListener("click", function () {
        var value = btn.getAttribute(buttonAttr);
        buttons.forEach(function (b) {
          var on = b === btn;
          b.classList.toggle("is-active", on);
          if (b.hasAttribute("role")) b.setAttribute("aria-selected", on ? "true" : "false");
        });
        $$("[" + paneAttr + "]").forEach(function (pane) {
          pane.classList.toggle("is-active", pane.getAttribute(paneAttr) === value);
        });
      });
    });
  }

  wireSegment("data-ptab", "data-pane");
  wireSegment("data-wtab", "data-wpane");

  function dnsAnswer() {
    var type = $("#dnsType").value;
    var name = ($("#dnsName").value || "example.org").trim();
    var server = ($("#dnsServer").value || "8.8.8.8").trim();
    var answer = {
      A: name + ".  3600  IN  A  93.184.216.34",
      AAAA: name + ".  3600  IN  AAAA  2606:2800:220:1:248:1893:25c8:1946",
      MX: name + ".  3600  IN  MX  10 mail." + name,
      TXT: name + '.  300  IN  TXT  "v=spf1 include:_spf.example.org -all"',
      NS: name + ".  86400  IN  NS  a.iana-servers.net.\n" + name + ".  86400  IN  NS  b.iana-servers.net."
    }[type] || "";
    return ";; ->>HEADER<<- opcode: QUERY, status: NOERROR, id: 42117\n" +
      ";; QUESTION SECTION:\n;" + name + ".  IN  " + type + "\n\n" +
      ";; ANSWER SECTION:\n" + answer + "\n\n" +
      ";; Query time: 24 ms\n;; SERVER: " + server + "#53\n;; WHEN: " + new Date().toLocaleString("ru-RU");
  }

  function snmpAnswer() {
    return "SNMPv1 GET  " + $("#snmpTarget").value.trim() + ":161  community=" + $("#snmpCommunity").value.trim() + "\n" +
      "OID: " + $("#snmpOid").value.trim() + "\n" +
      "Тип: OCTET STRING (4)\n" +
      'Значение: "Linux router 5.10.0 x86_64"\n\n' +
      "BER: 30 2e 02 01 00 04 06 70 75 62 6c 69 63 a2 21\n" +
      "     02 01 01 02 01 00 02 01 00 30 13 30 11 06 0d\n" +
      "     2b 06 01 02 01 01 01 00 04 00\n\n" +
      "Время ответа: 11 мс · пакетов: 1 отправлен, 1 получен";
  }

  function smbAnswer() {
    return "SMB NEGOTIATE → " + $("#smbTarget").value.trim() + ":" + $("#smbPort").value.trim() + "\n\n" +
      "Диалекты: SMB 2.0.2, 2.1, 3.0, 3.0.2, 3.1.1\n" +
      "Выбран: SMB 3.1.1\n" +
      "Подпись: включена (required)\n" +
      "SMBv1: не поддерживается\n" +
      "Шифрование: доступно\n\n" +
      "[!] Гостевая сессия разрешена\n" +
      "Сервер: SAMBA 4.11.6 · домен WORKGROUP";
  }

  function tlsAnswer() {
    return "TLS handshake → " + $("#tlsTarget").value.trim() + ":" + $("#tlsPort").value.trim() + "\n\n" +
      "Версия: TLS 1.3\n" +
      "Шифр: TLS_AES_256_GCM_SHA384\n" +
      "Ключ: ECDSA P-256\n\n" +
      "Сертификат: CN=" + $("#tlsTarget").value.trim() + "\n" +
      "Издатель: Let's Encrypt R3\n" +
      "Действует: 2026-01-14 → 2027-03-14\n" +
      "SAN: " + $("#tlsTarget").value.trim() + ", www." + $("#tlsTarget").value.trim() + "\n\n" +
      "Цепочка: 2 сертификата · проверка пройдена\n" +
      "OCSP: good · HSTS: max-age=31536000";
  }

  function traceAnswer() {
    var target = $("#traceTarget").value.trim();
    var max = $("#traceHops").value.trim();
    return "traceroute to " + target + ", " + max + " hops max, 60 byte packets\n" +
      " 1  192.168.1.1        1.214 ms   1.108 ms   1.031 ms\n" +
      " 2  10.10.0.1          4.882 ms   4.713 ms   4.690 ms\n" +
      " 3  172.16.4.9         7.441 ms   7.208 ms   7.116 ms\n" +
      " 4  195.34.12.1       12.902 ms  12.744 ms  12.610 ms\n" +
      " 5  72.14.209.81      18.337 ms  18.204 ms  18.118 ms\n" +
      " 6  108.170.250.33    22.601 ms  22.488 ms  22.350 ms\n" +
      " 7  142.250.46.94     24.117 ms  24.002 ms  23.884 ms\n" +
      " 8  " + target + "      25.006 ms  24.871 ms  24.733 ms\n\n" +
      "Узлов: 8 · потерь: 0% · средняя задержка: 14.8 мс";
  }

  $$("[data-run]").forEach(function (btn) {
    btn.addEventListener("click", function () {
      var key = btn.getAttribute("data-run");
      var out = $("#" + key + "Out");
      var status = $("#" + key + "Status");
      if (!out || !status) return;

      btn.disabled = true;
      status.className = "pill info";
      status.textContent = "выполняется";
      out.textContent = "Запрос отправлен…";
      logLine("Протокол " + key.toUpperCase() + ": запрос отправлен");

      setTimeout(function () {
        var text = "";
        if (key === "dns") text = dnsAnswer();
        else if (key === "snmp") text = snmpAnswer();
        else if (key === "smb") text = smbAnswer();
        else if (key === "tls") text = tlsAnswer();
        else if (key === "trace") text = traceAnswer();
        out.textContent = text;
        status.className = "pill ok";
        status.textContent = "готово";
        btn.disabled = false;
        logLine("Протокол " + key.toUpperCase() + ": ответ получен", "ok");
      }, 650 + Math.random() * 450);
    });
  });

  /* ── Web: прокси ──────────────────────────────────────── */

  var CAPTURES = [
    {
      method: "GET", status: 200, path: "/api/v1/users", size: "1,8 КБ",
      req: "GET /api/v1/users HTTP/1.1\nHost: example.org\nAccept: application/json\nUser-Agent: OrcaAudit/1.0",
      resp: "HTTP/1.1 200 OK\nContent-Type: application/json\nServer: nginx/1.18.0\n\n{\n  \"users\": [\n    { \"id\": 1, \"login\": \"admin\", \"role\": \"owner\" },\n    { \"id\": 2, \"login\": \"auditor\", \"role\": \"viewer\" }\n  ],\n  \"total\": 2\n}"
    },
    {
      method: "POST", status: 201, path: "/api/v1/login", size: "412 Б",
      req: "POST /api/v1/login HTTP/1.1\nHost: example.org\nContent-Type: application/json\n\n{ \"login\": \"auditor\", \"password\": \"••••••\" }",
      resp: "HTTP/1.1 201 Created\nContent-Type: application/json\nSet-Cookie: sid=8f2a…; HttpOnly; SameSite=Lax\n\n{ \"ok\": true, \"role\": \"viewer\" }"
    },
    {
      method: "GET", status: 403, path: "/admin/config.php", size: "287 Б",
      req: "GET /admin/config.php HTTP/1.1\nHost: example.org\nCookie: sid=8f2a…",
      resp: "HTTP/1.1 403 Forbidden\nContent-Type: text/html\nServer: Apache/2.4.41\n\n<h1>403 Forbidden</h1>\n<p>You don't have permission to access this resource.</p>"
    },
    {
      method: "GET", status: 200, path: "/static/app.js", size: "84,1 КБ",
      req: "GET /static/app.js HTTP/1.1\nHost: example.org\nAccept: */*",
      resp: "HTTP/1.1 200 OK\nContent-Type: application/javascript\nCache-Control: public, max-age=31536000\n\n(()=>{const t=document.querySelector('#app');…})();"
    },
    {
      method: "GET", status: 404, path: "/.env", size: "196 Б",
      req: "GET /.env HTTP/1.1\nHost: example.org\nUser-Agent: curl/8.4.0",
      resp: "HTTP/1.1 404 Not Found\nContent-Type: text/html\nServer: nginx/1.18.0\n\n<html><body><h1>404 Not Found</h1></body></html>"
    },
    {
      method: "POST", status: 413, path: "/api/v1/upload", size: "312 Б",
      req: "POST /api/v1/upload HTTP/1.1\nHost: example.org\nContent-Type: multipart/form-data\nContent-Length: 10485760",
      resp: "HTTP/1.1 413 Payload Too Large\nContent-Type: application/json\n\n{ \"error\": \"file too large\", \"limit\": 5242880 }"
    }
  ];

  var proxyRunning = false;
  var proxyTimer = null;
  var proxyIndex = 0;
  var proxyCount = 0;

  function proxyBytes() {
    return (proxyCount * 1.9).toFixed(1).replace(".", ",") + " КБ";
  }

  function addCapture(item) {
    var list = $("#captureList");
    var empty = $(".capture-empty", list);
    if (empty) empty.remove();

    var btn = document.createElement("button");
    btn.type = "button";
    btn.className = "capture-item";
    var head = document.createElement("b");
    head.textContent = item.method + " · " + item.status;
    btn.appendChild(head);
    btn.appendChild(document.createTextNode(item.path));
    btn.addEventListener("click", function () {
      $$(".capture-item", list).forEach(function (b) { b.classList.remove("is-active"); });
      btn.classList.add("is-active");
      $("#proxyReq").value = item.req;
      $("#proxyResp").value = item.resp;
    });
    list.appendChild(btn);

    // Первый перехваченный запрос сразу показываем в редакторах.
    if (!list.querySelector(".capture-item.is-active")) {
      btn.classList.add("is-active");
      $("#proxyReq").value = item.req;
      $("#proxyResp").value = item.resp;
    }
    list.scrollTop = list.scrollHeight;
  }

  function proxyStats() {
    $("#proxyStats").textContent = proxyCount + " " + plural(proxyCount, ["запрос", "запроса", "запросов"]) + " · " + proxyBytes();
  }

  function startProxy() {
    proxyRunning = true;
    var btn = $("#proxyToggle");
    btn.textContent = "Остановить";
    btn.classList.remove("primary");
    btn.classList.add("danger");
    $("#proxyStats").textContent = "слушаю " + $("#proxyAddr").value.trim() + ":" + $("#proxyPort").value.trim();
    logLine("Прокси запущен на " + $("#proxyAddr").value.trim() + ":" + $("#proxyPort").value.trim(), "ok");
    toast("Прокси слушает " + $("#proxyAddr").value.trim() + ":" + $("#proxyPort").value.trim(), "ok");

    var capture = function () {
      addCapture(CAPTURES[proxyIndex % CAPTURES.length]);
      proxyIndex++;
      proxyCount++;
      proxyStats();
      if ($("#captureList").children.length > 20) {
        $("#captureList").firstElementChild.remove();
      }
    };
    capture();
    proxyTimer = setInterval(capture, 1800);
  }

  function stopProxy() {
    proxyRunning = false;
    clearInterval(proxyTimer);
    proxyTimer = null;
    var btn = $("#proxyToggle");
    btn.textContent = "Запустить";
    btn.classList.add("primary");
    btn.classList.remove("danger");
    proxyStats();
    logLine("Прокси остановлен · перехвачено " + proxyCount + " " + plural(proxyCount, ["запрос", "запроса", "запросов"]));
    toast("Прокси остановлен", "warn");
  }

  $("#proxyToggle").addEventListener("click", function () {
    if (proxyRunning) stopProxy(); else startProxy();
  });

  $("#proxyClear").addEventListener("click", function () {
    $("#captureList").innerHTML = '<div class="capture-empty">История очищена. Новые запросы появятся здесь.</div>';
    $("#proxyReq").value = "";
    $("#proxyResp").value = "";
    proxyCount = 0;
    proxyStats();
    toast("Перехваченные запросы очищены");
  });

  /* ── Web: запросы ─────────────────────────────────────── */

  var REQ_HISTORY = [
    { method: "GET", path: "/api/v1/users", status: 200, time: "84 мс", size: "1,8 КБ", body: '{\n  "users": [\n    { "id": 1, "login": "admin", "role": "owner" },\n    { "id": 2, "login": "auditor", "role": "viewer" }\n  ],\n  "total": 2\n}', note: "200 OK" },
    { method: "POST", path: "/api/v1/login", status: 200, time: "132 мс", size: "412 Б", body: '{\n  "ok": true,\n  "token": "eyJhbGciOiJIUzI1NiJ9…",\n  "role": "viewer"\n}', note: "200 OK" },
    { method: "GET", path: "/admin/config.php", status: 403, time: "61 мс", size: "287 Б", body: "<h1>403 Forbidden</h1>\n<p>You don't have permission to access this resource.</p>", note: "403 Forbidden" },
    { method: "GET", path: "/.env", status: 404, time: "38 мс", size: "196 Б", body: "<html><body><h1>404 Not Found</h1></body></html>", note: "404 Not Found" }
  ];

  $("#reqRows").addEventListener("click", function (e) {
    var tr = e.target.closest("tr[data-req]");
    if (!tr) return;
    var item = REQ_HISTORY[Number(tr.getAttribute("data-req"))];
    if (!item) return;
    $$("#reqRows tr").forEach(function (row) { row.classList.remove("is-active"); });
    tr.classList.add("is-active");
    $("#reqMethod").value = item.method;
    $("#reqUrl").value = "https://example.org" + item.path;
    $("#reqOut").textContent = item.body;
    var pill = $("#reqStatus");
    pill.textContent = item.note;
    pill.className = "pill " + (item.status < 300 ? "ok" : item.status < 400 ? "warn" : "danger");
    setStatus("Запрос из истории: " + item.method + " " + item.path);
    logLine("Открыт запрос из истории: " + item.method + " " + item.path);
  });

  $("#reqSend").addEventListener("click", function () {
    var btn = $("#reqSend");
    var method = $("#reqMethod").value;
    var url = $("#reqUrl").value.trim() || "https://example.org/";
    var path = url.replace(/^https?:\/\/[^/]+/i, "") || "/";

    btn.disabled = true;
    btn.textContent = "Отправка…";
    $("#reqOut").textContent = "Запрос отправлен, ждём ответ…";
    $("#reqStatus").className = "pill info";
    $("#reqStatus").textContent = "ожидание";

    setTimeout(function () {
      var body = '{\n  "request": "' + method + " " + path + '",\n  "status": 200,\n  "server": "nginx/1.18.0",\n  "time_ms": 71,\n  "echo": true\n}';
      $("#reqOut").textContent = body;
      $("#reqStatus").className = "pill ok";
      $("#reqStatus").textContent = "200 OK";

      var tr = document.createElement("tr");
      [method, path, "200", "71 мс", "318 Б"].forEach(function (value, i) {
        var td = document.createElement("td");
        td.textContent = value;
        if (i === 2) td.className = "status-ok";
        tr.appendChild(td);
      });
      $("#reqRows").prepend(tr);
      var total = $$("#reqRows tr").length;
      $("#reqCount").textContent = total + " " + plural(total, ["запрос", "запроса", "запросов"]);
      btn.disabled = false;
      btn.textContent = "Отправить";
      toast("Запрос выполнен · 200 OK", "ok");
      logLine("Повтор запроса: " + method + " " + path + " → 200 OK", "ok");
      setStatus("Запрос выполнен · 200 OK");
    }, 700);
  });

  /* ── Web: декодер ─────────────────────────────────────── */

  function b64Encode(text) {
    var bytes = new TextEncoder().encode(text);
    var bin = "";
    bytes.forEach(function (b) { bin += String.fromCharCode(b); });
    return btoa(bin);
  }

  function b64Decode(text) {
    var clean = text.replace(/\s+/g, "");
    if (!clean || clean.length % 4 === 1 || !/^[A-Za-z0-9+/]*={0,2}$/.test(clean)) {
      throw new Error("строка не является корректным Base64");
    }
    var bin = atob(clean);
    var bytes = Uint8Array.from(bin, function (c) { return c.charCodeAt(0); });
    return new TextDecoder("utf-8", { fatal: false }).decode(bytes);
  }

  function htmlDecode(text) {
    var ta = document.createElement("textarea");
    ta.innerHTML = text;
    return ta.value;
  }

  function hexEncode(text) {
    var bytes = new TextEncoder().encode(text);
    return Array.prototype.map.call(bytes, function (b) {
      return b.toString(16).padStart(2, "0");
    }).join(" ");
  }

  function hexDecode(text) {
    var clean = text.replace(/0x/gi, "").replace(/[^0-9a-f]/gi, "");
    if (clean.length % 2 !== 0) throw new Error("нечётное число HEX-символов");
    var bytes = new Uint8Array(clean.length / 2);
    for (var i = 0; i < bytes.length; i++) bytes[i] = parseInt(clean.substr(i * 2, 2), 16);
    return new TextDecoder("utf-8", { fatal: false }).decode(bytes);
  }

  function decodeValue(kind, text) {
    if (kind === "b64") return b64Decode(text);
    if (kind === "url") return decodeURIComponent(text);
    if (kind === "html") return htmlDecode(text);
    if (kind === "hex") return hexDecode(text);
    return text;
  }

  function encodeValue(kind, text) {
    if (kind === "b64") return b64Encode(text);
    if (kind === "url") return encodeURIComponent(text);
    if (kind === "html") return text.replace(/&/g, "&amp;").replace(/</g, "&lt;").replace(/>/g, "&gt;").replace(/"/g, "&quot;").replace(/'/g, "&#39;");
    if (kind === "hex") return hexEncode(text);
    return text;
  }

  $("#decDecode").addEventListener("click", function () {
    var kind = $("#decType").value;
    try {
      $("#decOut").value = decodeValue(kind, $("#decIn").value);
    } catch (err) {
      $("#decOut").value = "Ошибка: " + err.message;
      toast("Не удалось декодировать: " + err.message, "err");
    }
  });

  $("#decEncode").addEventListener("click", function () {
    var kind = $("#decType").value;
    try {
      $("#decOut").value = encodeValue(kind, $("#decIn").value);
    } catch (err) {
      $("#decOut").value = "Ошибка: " + err.message;
      toast("Не удалось закодировать: " + err.message, "err");
    }
  });

  $("#decSample").addEventListener("click", function () {
    var kind = $("#decType").value;
    var samples = {
      b64: "SGVsbG8sIE9yY2FBdWRpdCE=",
      url: "%D0%BF%D1%80%D0%B8%D0%B2%D0%B5%D1%82%20OrcaAudit",
      html: "&lt;b&gt;OrcaAudit&lt;/b&gt; &amp; audit",
      hex: "4f 72 63 61 41 75 64 69 74"
    };
    $("#decIn").value = samples[kind] || "";
    $("#decOut").value = "";
  });

  $("#decType").addEventListener("change", function () { $("#decOut").value = ""; });

  /* ── Wi-Fi / Bluetooth ────────────────────────────────── */

  var wifiScans = 0;

  function appendRow(table, cells) {
    var tbody = table.querySelector("tbody");
    if (!tbody) return null;
    var tr = document.createElement("tr");
    cells.forEach(function (value) {
      var td = document.createElement("td");
      td.innerHTML = value;
      tr.appendChild(td);
    });
    tbody.appendChild(tr);
    return tr;
  }

  $("#wifiScan").addEventListener("click", function () {
    var btn = $("#wifiScan");
    if (btn.disabled) return;
    btn.disabled = true;
    btn.textContent = "Сканирование…";
    $("#wifiStatus").textContent = "Поиск Wi-Fi сетей и Bluetooth-устройств…";
    logLine("Сканирование беспроводных сетей через wlan0");

    setTimeout(function () {
      wifiScans++;
      if (wifiScans === 1) {
        appendRow($("#wifiTable"), ["Cafe_Free", '<span class="mono">9C:4E:20:17:AA:03</span>', "44", '<span class="pill warn">−71 dBm</span>', "WPA2"]);
        appendRow($("#btTable"), ["Pixel 8", '<span class="mono">D8:3A:DD:4C:11:20</span>', "Телефон", '<span class="pill ok">−58</span>']);
        $("#wifiStatus").textContent = "Последнее сканирование: " + nowShort() + " · найдено 6 сетей, 3 устройства";
        toast("Найдено 6 Wi-Fi сетей и 3 Bluetooth-устройства", "ok");
        logLine("Wi-Fi: 6 сетей, Bluetooth: 3 устройства", "ok");
      } else {
        $("#wifiStatus").textContent = "Последнее сканирование: " + nowShort() + " · найдено 6 сетей, 3 устройства";
        toast("Список обновлён");
        logLine("Список беспроводных сетей обновлён");
      }
      btn.disabled = false;
      btn.textContent = "Сканировать";
      setStatus("Беспроводные сети: 6 Wi-Fi, 3 Bluetooth");
    }, 1700);
  });

  $("#wifiAdapter").addEventListener("change", function () {
    var value = $("#wifiAdapter").value;
    $("#wifiStatus").textContent = "Адаптер " + value + " · готов к сканированию";
    logLine("Выбран адаптер: " + value);
    toast("Адаптер: " + value);
  });

  $("#wifiSaved").addEventListener("click", openSavedNetworks);

  /* ── Лаборатория ──────────────────────────────────────── */

  var LABS = [
    {
      title: "Открытые порты",
      text: "Найдите все открытые TCP-порты в диапазоне 1–1024 на этой машине. Не используйте SYN-скан: нужен обычный connect, чтобы задание прошло на непривилегированном запуске.",
      hint: "Подсказка: в разделе «Сканирование» оставьте цель пустой, укажите порты 1–1024 и выключите SYN-скан.",
      goal: "127.0.0.1", level: "начальная", time: "~2 мин", done: true
    },
    {
      title: "Версии сервисов",
      text: "Определите версии SSH и HTTP на узле 192.168.1.10. Сравните баннеры с известными уязвимыми выпусками и запишите две находки.",
      hint: "Подсказка: включите «Баннеры и версии» и проверку «Известные CVE по баннеру». SSH обычно отдаёт строку SSH-2.0-…",
      goal: "192.168.1.10", level: "начальная", time: "~3 мин", done: true
    },
    {
      title: "Слабые места TLS",
      text: "Проверьте сертификат example.org: срок действия, издателя и цепочку. Найдите, истекает ли сертификат в ближайшие 90 дней.",
      hint: "Подсказка: раздел «Протоколы» → TLS. Порт 443, цель example.org. Ответ содержит даты и цепочку.",
      goal: "example.org:443", level: "средняя", time: "~4 мин", done: false
    },
    {
      title: "Своё правило проверки",
      text: "Создайте правило, которое ищет в баннере строку «Server: nginx/1.18.0» на порту 80. Уровень — низкий, рекомендация — обновить nginx.",
      hint: "Подсказка: раздел «Правила» → «Новое». ID латиницей, порт 80, регулярка Server: nginx/1\\.18\\.0",
      goal: "192.168.1.10:80", level: "средняя", time: "~5 мин", done: false
    }
  ];

  var labCurrent = 0;

  function updateLabProgress() {
    var done = LABS.filter(function (l) { return l.done; }).length;
    $("#labCount").textContent = "Выполнено: " + done + " из " + LABS.length;
    $("#labFill").style.width = Math.round(done / LABS.length * 100) + "%";
    $$("#labList .lab-item").forEach(function (item, i) {
      var badge = item.querySelector(".done");
      if (badge) badge.hidden = !LABS[i].done;
    });
  }

  function selectLab(i) {
    labCurrent = (i + LABS.length) % LABS.length;
    var lab = LABS[labCurrent];
    $$("#labList .lab-item").forEach(function (item, idx) {
      item.classList.toggle("is-active", idx === labCurrent);
    });
    $("#labTitle").textContent = lab.title;
    $("#labText").textContent = lab.text;
    $("#labHint").textContent = lab.hint;
    $("#labGoal").textContent = lab.goal;
    $("#labLevel").textContent = lab.level;
    $("#labTime").textContent = lab.time;
    $("#labCheck").textContent = lab.done ? "Выполнено" : "Проверить";
    $("#labCheck").classList.toggle("ghost", lab.done);
    $("#labCheck").classList.toggle("primary", !lab.done);
  }

  $$("#labList .lab-item").forEach(function (item) {
    item.addEventListener("click", function () {
      selectLab(Number(item.getAttribute("data-lab")));
    });
  });

  $("#labCheck").addEventListener("click", function () {
    var lab = LABS[labCurrent];
    if (lab.done) {
      toast("Это задание уже выполнено", "warn");
      return;
    }
    lab.done = true;
    updateLabProgress();
    selectLab(labCurrent);
    toast("Задание проверено · «" + lab.title + "»", "ok");
    logLine("Лаборатория: выполнено задание «" + lab.title + "»", "ok");
    setStatus("Задание выполнено · " + lab.title);
  });

  $("#labNext").addEventListener("click", function () { selectLab(labCurrent + 1); });

  $("#labSave").addEventListener("click", function () {
    var fields = $$(".ws-grid .input").map(function (input) { return input.value; });
    var data = {
      tool: "OrcaAudit",
      kind: "workspace",
      demo: true,
      saved: new Date().toISOString(),
      task: LABS[labCurrent].title,
      permission: { issuer: fields[0] || "", scope: fields[1] || "", validUntil: fields[2] || "", notes: fields[3] || "" }
    };
    downloadFile("OrcaAudit-lab-workspace.json", JSON.stringify(data, null, 2), "application/json;charset=utf-8");
    toast("Workspace сохранён · lab-workspace.json", "ok");
    logLine("Workspace сохранён вместе с данными разрешения");
  });

  /* ── Правила ──────────────────────────────────────────── */

  var RULES = [
    { id: "VSFTPD-234", title: "Обнаружен vsftpd 2.3.4 (известный бэкдор)", severity: "critical", ports: "21", regex: "vsftpd 2\\.3\\.4", reco: "Немедленно обновить FTP-сервер" },
    { id: "SSH-OLD", title: "Устаревшая версия OpenSSH", severity: "high", ports: "22", regex: "openssh_[34]\\.", reco: "Обновить OpenSSH до актуальной версии" },
    { id: "WEB-OLD", title: "Устаревший веб-сервер", severity: "high", ports: "80,8080", regex: "apache/1\\.", reco: "Обновить веб-сервер и отключить ненужные модули" },
    { id: "SMB-V1", title: "Доступен SMB: возможно включён SMBv1", severity: "medium", ports: "445", regex: "smb", reco: "Отключить SMBv1, проверить подпись SMB и ограничить доступ по ACL" },
    { id: "INFO-LEAK", title: "Раскрывается технология через X-Powered-By", severity: "low", ports: "80,8080", regex: "x-powered-by", reco: "Скрыть заголовок X-Powered-By" }
  ];

  var SEV_LABEL = { critical: "критический", high: "высокий", medium: "средний", low: "низкий", info: "инфо" };
  var SEV_CLASS = { critical: "danger", high: "warn", medium: "info", low: "", info: "" };

  var ruleCurrent = 0;
  var ruleSearch = "";
  var ruleFilter = "all";

  function renderRules() {
    var tbody = $("#rulesTable").querySelector("tbody");
    tbody.innerHTML = "";
    var visible = 0;

    RULES.forEach(function (rule, index) {
      var haystack = (rule.id + " " + rule.title).toLowerCase();
      if (ruleSearch && haystack.indexOf(ruleSearch) === -1) return;
      if (ruleFilter !== "all" && rule.severity !== ruleFilter) return;

      var tr = document.createElement("tr");
      tr.className = "rules-table-row" + (index === ruleCurrent ? " is-active" : "");
      tr.setAttribute("data-rule", String(index));

      var id = document.createElement("td");
      id.className = "mono";
      id.textContent = rule.id;

      var sev = document.createElement("td");
      var pill = document.createElement("span");
      pill.className = "pill" + (SEV_CLASS[rule.severity] ? " " + SEV_CLASS[rule.severity] : "");
      pill.textContent = SEV_LABEL[rule.severity] || rule.severity;
      sev.appendChild(pill);

      var ports = document.createElement("td");
      ports.className = "mono";
      ports.textContent = rule.ports || "—";

      var regex = document.createElement("td");
      regex.className = "mono";
      regex.textContent = rule.regex || "—";

      tr.appendChild(id);
      tr.appendChild(sev);
      tr.appendChild(ports);
      tr.appendChild(regex);
      tbody.appendChild(tr);
      visible++;
    });

    if (!visible) {
      var empty = document.createElement("tr");
      empty.className = "empty-row";
      var td = document.createElement("td");
      td.colSpan = 4;
      td.textContent = "Правил не найдено";
      empty.appendChild(td);
      tbody.appendChild(empty);
    }
  }

  function ruleFromForm() {
    return {
      id: $("#ruleId").value.trim(),
      title: $("#ruleTitle").value.trim(),
      severity: $("#ruleSeverity").value,
      ports: $("#rulePorts").value.trim(),
      regex: $("#ruleRegex").value,
      reco: $("#ruleReco").value.trim()
    };
  }

  function updateRuleJson() {
    var rule = ruleFromForm();
    var payload = {
      id: rule.id,
      title: rule.title,
      severity: rule.severity,
      ports: rule.ports,
      bannerRegex: rule.regex,
      recommendation: rule.reco
    };
    $("#ruleJson").value = JSON.stringify(payload, null, 2);
    var status = $("#ruleJsonStatus");
    status.textContent = "Синтаксис проверен";
    status.style.color = "var(--success)";
  }

  function selectRule(index) {
    ruleCurrent = Math.max(0, Math.min(RULES.length - 1, index));
    var rule = RULES[ruleCurrent];
    if (!rule) return;
    $("#ruleId").value = rule.id;
    $("#ruleTitle").value = rule.title;
    $("#ruleSeverity").value = rule.severity;
    $("#rulePorts").value = rule.ports;
    $("#ruleRegex").value = rule.regex;
    $("#ruleReco").value = rule.reco;
    updateRuleJson();
    $$("#rulesTable tbody tr[data-rule]").forEach(function (tr) {
      tr.classList.toggle("is-active", Number(tr.getAttribute("data-rule")) === ruleCurrent);
    });
  }

  $("#rulesTable").addEventListener("click", function (e) {
    var tr = e.target.closest("tr[data-rule]");
    if (tr) selectRule(Number(tr.getAttribute("data-rule")));
  });

  ["#ruleId", "#ruleTitle", "#ruleSeverity", "#rulePorts", "#ruleRegex", "#ruleReco"].forEach(function (sel) {
    var el = $(sel);
    if (el) el.addEventListener("input", updateRuleJson);
    if (el) el.addEventListener("change", updateRuleJson);
  });

  $("#ruleSearch").addEventListener("input", function () {
    ruleSearch = this.value.trim().toLowerCase();
    renderRules();
  });

  $("#ruleFilter").addEventListener("change", function () {
    ruleFilter = this.value;
    renderRules();
  });

  $("#ruleSave").addEventListener("click", function () {
    var rule = ruleFromForm();
    if (!rule.id) { toast("ID правила не может быть пустым", "err"); return; }
    if (!rule.title) { toast("Укажите название правила", "err"); return; }
    RULES[ruleCurrent] = rule;
    renderRules();
    selectRule(ruleCurrent);
    toast("Правило " + rule.id + " сохранено", "ok");
    logLine("Правило сохранено: " + rule.id);
    setStatus("Правило сохранено · " + rule.id);
  });

  $("#ruleDelete").addEventListener("click", function () {
    var rule = RULES[ruleCurrent];
    if (!rule) return;
    RULES.splice(ruleCurrent, 1);
    if (!RULES.length) {
      $("#ruleId").value = "";
      $("#ruleTitle").value = "";
      $("#rulePorts").value = "";
      $("#ruleRegex").value = "";
      $("#ruleReco").value = "";
      $("#ruleJson").value = "";
      $("#ruleJsonStatus").textContent = "Правил нет";
      toast("Все правила удалены", "warn");
      logLine("Удалено правило: " + rule.id, "warn");
      return;
    }
    ruleCurrent = Math.min(ruleCurrent, RULES.length - 1);
    renderRules();
    selectRule(ruleCurrent);
    toast("Правило " + rule.id + " удалено", "warn");
    logLine("Удалено правило: " + rule.id, "warn");
  });

  $("#ruleNew").addEventListener("click", function () {
    RULES.push({ id: "NEW-RULE", title: "Новое правило", severity: "low", ports: "", regex: "", reco: "" });
    ruleCurrent = RULES.length - 1;
    ruleSearch = "";
    ruleFilter = "all";
    $("#ruleSearch").value = "";
    $("#ruleFilter").value = "all";
    renderRules();
    selectRule(ruleCurrent);
    toast("Создано новое правило");
    logLine("Создано новое правило");
  });

  $("#ruleCheckJson").addEventListener("click", function () {
    var status = $("#ruleJsonStatus");
    try {
      JSON.parse($("#ruleJson").value);
      status.textContent = "Синтаксис проверен · JSON корректен";
      status.style.color = "var(--success)";
      toast("JSON корректен", "ok");
    } catch (err) {
      status.textContent = "Ошибка JSON: " + err.message;
      status.style.color = "var(--danger)";
      toast("Ошибка JSON: " + err.message, "err");
    }
  });

  $("#ruleCopyJson").addEventListener("click", function () {
    copyText($("#ruleJson").value).then(function () {
      toast("JSON скопирован", "ok");
    }).catch(function () {
      toast("Не удалось скопировать", "err");
    });
  });

  /* ── Плагины ──────────────────────────────────────────── */

  function pluginEnabledCount() {
    return $$("#pluginRows .plugin-toggle.on").length;
  }

  function updatePluginPill() {
    var pill = $(".plugin-log .pill");
    if (pill) pill.textContent = pluginEnabledCount() + " из " + $$("#pluginRows .plugin-row").length + " включено";
  }

  $("#pluginRows").addEventListener("click", function (e) {
    var btn = e.target.closest(".plugin-toggle");
    if (!btn) return;
    var on = !btn.classList.contains("on");
    btn.classList.toggle("on", on);
    btn.setAttribute("aria-pressed", on ? "true" : "false");
    btn.textContent = on ? "вкл" : "выкл";
    var name = btn.closest("tr").querySelector("td").textContent;
    logLine("Плагин " + name + ": " + (on ? "включён" : "отключён"), on ? "ok" : "warn");
    toast("Плагин " + name + (on ? " включён" : " отключён"), on ? "ok" : "warn");
    updatePluginPill();
  });

  $("#pluginOpen").addEventListener("click", function () {
    toast("В демонстрации папка не открывается", "warn");
    logLine("Запрошено открытие папки плагинов", "warn");
  });

  $("#pluginReload").addEventListener("click", function () {
    var btn = $("#pluginReload");
    btn.disabled = true;
    btn.textContent = "Поиск…";
    logLine("Сканирование папки плагинов…");
    setTimeout(function () {
      btn.disabled = false;
      btn.textContent = "Обновить";
      logLine("Найдено 4 плагина, 3 активно", "ok");
      toast("Найдено 4 плагина", "ok");
      updatePluginPill();
    }, 800);
  });

  /* ── Находки ──────────────────────────────────────────── */

  var FINDINGS = [
    {
      id: "VSFTPD-234", title: "Обнаружен vsftpd 2.3.4 (известный бэкдор)", sev: "critical", sevLabel: "критический",
      host: "192.168.1.10", port: "21", desc: "Баннер FTP-сервера содержит строку vsftpd 2.3.4. В этой версии был внедрён бэкдор: специальная последовательность в имени пользователя открывала командную оболочку на порту 6200.",
      evidence: "220 (vsFTPd 2.3.4)", reco: "Немедленно обновить FTP-сервер"
    },
    {
      id: "SSH-OLD", title: "Устаревшая версия OpenSSH", sev: "high", sevLabel: "высокий",
      host: "10.0.2.15", port: "22", desc: "SSH-сервер сообщает версию OpenSSH 7.4. Она больше не получает исправлений безопасности и содержит известные уязвимости в обвязке протокола.",
      evidence: "SSH-2.0-OpenSSH_7.4", reco: "Обновить OpenSSH до актуальной версии"
    },
    {
      id: "WEB-OLD", title: "Устаревший веб-сервер", sev: "high", sevLabel: "высокий",
      host: "192.168.1.10", port: "80", desc: "Веб-сервер представляется как nginx 1.18.0. Ветка 1.18 не поддерживается: исправления выходят только для актуальных стабильных версий.",
      evidence: "Server: nginx/1.18.0", reco: "Обновить веб-сервер и отключить ненужные модули"
    },
    {
      id: "SMB-V1", title: "Доступен SMB: возможно включён SMBv1", sev: "medium", sevLabel: "средний",
      host: "192.168.1.10", port: "445", desc: "Узел принимает SMB-соединения и не требует подписи пакетов. Если включён SMBv1, сеть уязвима к атакам класса relay и старым эксплойтам.",
      evidence: "SMB2 · signing disabled", reco: "Отключить SMBv1, проверить подпись SMB и ограничить доступ по ACL"
    },
    {
      id: "INFO-LEAK", title: "Раскрывается технология через X-Powered-By", sev: "low", sevLabel: "низкий",
      host: "192.168.1.10", port: "8080", desc: "Ответ содержит заголовок X-Powered-By: JSP/2.3. Он подсказывает атакующему стек и версию серверной платформы.",
      evidence: "X-Powered-By: JSP/2.3", reco: "Скрыть заголовок X-Powered-By"
    },
    {
      id: "MYSQL-BANNER", title: "Раскрыта версия MySQL", sev: "low", sevLabel: "низкий",
      host: "10.0.2.15", port: "3306", desc: "Приветственный пакет MySQL содержит точную версию 5.7.33. Ветка 5.7 достигла конца поддержки и не получает обновлений безопасности.",
      evidence: "5.7.33-0ubuntu0.18.04.1", reco: "Скрыть версию в конфигурации сервера"
    },
    {
      id: "UDP-OPEN", title: "Открыт UDP-порт SNMP", sev: "info", sevLabel: "инфо",
      host: "192.168.1.10", port: "161", desc: "Порт 161/udp отвечает на SNMP-запросы. Если используется community public, злоумышленник может прочитать системные параметры узла.",
      evidence: "SNMPv1 · community public", reco: "Ограничить SNMP по адресам и сменить community"
    }
  ];

  var findingCurrent = 0;

  function selectFinding(index) {
    var f = FINDINGS[index];
    if (!f) return;
    findingCurrent = index;
    $$("#findingsBody .finding-row").forEach(function (row) {
      row.classList.toggle("is-active", Number(row.getAttribute("data-finding")) === index);
    });

    var box = $("#findingDetail");
    box.innerHTML = "";
    var title = document.createElement("h3");
    title.textContent = f.title;

    var meta = document.createElement("div");
    meta.className = "meta";
    ["ID: " + f.id, "Уровень: " + f.sevLabel, "Хост: " + f.host, "Порт: " + f.port].forEach(function (text) {
      var span = document.createElement("span");
      span.textContent = text;
      meta.appendChild(span);
    });

    var desc = document.createElement("p");
    desc.textContent = f.desc;

    var evidence = document.createElement("p");
    evidence.style.color = "var(--muted)";
    evidence.style.fontSize = "12px";
    var evidenceLabel = document.createElement("b");
    evidenceLabel.textContent = "Доказательства: ";
    var evidenceCode = document.createElement("span");
    evidenceCode.className = "mono";
    evidenceCode.textContent = f.evidence;
    evidence.appendChild(evidenceLabel);
    evidence.appendChild(evidenceCode);

    var reco = document.createElement("div");
    reco.className = "reco";
    reco.textContent = "Рекомендация: " + f.reco;

    box.appendChild(title);
    box.appendChild(meta);
    box.appendChild(desc);
    box.appendChild(evidence);
    box.appendChild(reco);
  }

  $("#findingsBody").addEventListener("click", function (e) {
    var row = e.target.closest(".finding-row");
    if (row) selectFinding(Number(row.getAttribute("data-finding")));
  });

  $("#findingsFilter").addEventListener("change", function () {
    var level = this.value;
    var shown = 0;

    $$("#findingsBody .finding-row").forEach(function (row) {
      var match = level === "all" || row.getAttribute("data-sev") === level;
      row.hidden = !match;
      if (match) shown++;
    });

    $$("#findingsBody .group-row").forEach(function (group) {
      var count = 0;
      var el = group.nextElementSibling;
      while (el && el.classList.contains("finding-row")) {
        if (!el.hidden) count++;
        el = el.nextElementSibling;
      }
      group.hidden = count === 0;
    });

    $("#findingsCount").textContent = shown + " " + plural(shown, ["находка", "находки", "находок"]);

    if (!shown) {
      $("#findingDetail").innerHTML = '<h3>Находок этого уровня нет</h3><p style="color:var(--muted)">Выберите другой уровень или запустите новое сканирование.</p>';
    } else {
      var first = $$("#findingsBody .finding-row").filter(function (row) { return !row.hidden; })[0];
      if (first) selectFinding(Number(first.getAttribute("data-finding")));
    }

    setStatus("Фильтр находок: " + (level === "all" ? "все уровни" : SEV_LABEL[level] || level));
  });

  /* ── Горячие клавиши ──────────────────────────────────── */

  document.addEventListener("keydown", function (e) {
    if (e.key === "Escape") {
      if (!$("#modalLayer").hidden) { closeModal(); return; }
      closeMenu();
      return;
    }
    if ((e.ctrlKey || e.metaKey) && e.key.toLowerCase() === "l") {
      e.preventDefault();
      toggleLog();
    }
    if ((e.ctrlKey || e.metaKey) && e.key === ",") {
      e.preventDefault();
      openSettings();
    }
  });

  /* ── Запуск ───────────────────────────────────────────── */

  updatePreview();
  updatePluginPill();
  selectLab(0);
  updateLabProgress();
  selectRule(0);
  selectFinding(0);
  $("#findingsCount").textContent = FINDINGS.length + " " + plural(FINDINGS.length, ["находка", "находки", "находок"]);
  routeFromHash();
}());
