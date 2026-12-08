const REPO_OWNER = "tozhievr";
const REPO_NAME = "lunacpp-packages";
const REPO_BRANCH = "main";
const INDEX_API_URL = `https://api.github.com/repos/${REPO_OWNER}/${REPO_NAME}/contents/index.json?ref=${REPO_BRANCH}`;
const INDEX_RAW_URL = `https://raw.githubusercontent.com/${REPO_OWNER}/${REPO_NAME}/${REPO_BRANCH}/index.json`;

let allPackages = [];
let activeKind = "all";
let activeTarget = "all";
let searchQuery = "";
let activeModalPkg = null;

const $ = (sel) => document.querySelector(sel);

const KIND_LABELS = {
  lib: "Библиотека",
  app: "Приложение",
  "lint-pack": "Линтер-пак",
  extension: "Расширение",
};

function showToast(msg) {
  const t = $("#toast");
  t.textContent = msg;
  t.classList.add("show");
  clearTimeout(t._timer);
  t._timer = setTimeout(() => t.classList.remove("show"), 2000);
}

async function copyText(text) {
  try {
    await navigator.clipboard.writeText(text);
    showToast(`Скопировано: ${text}`);
  } catch {
    const ta = document.createElement("textarea");
    ta.value = text;
    document.body.appendChild(ta);
    ta.select();
    document.execCommand("copy");
    ta.remove();
    showToast(`Скопировано: ${text}`);
  }
}

function installCommand(pkg, version) {
  const isGlobal = pkg.kind === "lint-pack" || pkg.kind === "extension";
  const verSuffix = version && version !== pkg.latest ? `@${version}` : "";
  return isGlobal ? `lpm add -g ${pkg.name}${verSuffix}` : `lpm add ${pkg.name}${verSuffix}`;
}

function updateCommand(pkg, version) {
  const isGlobal = pkg.kind === "lint-pack" || pkg.kind === "extension";
  const ver = version || pkg.latest;
  return isGlobal
    ? `lpm update && lpm add -g ${pkg.name}@${ver}`
    : `lpm update && lpm add ${pkg.name}@${ver}`;
}

async function fetchIndex() {
  const grid = $("#packagesGrid");
  grid.innerHTML = `<div class="loading-state">Загрузка индекса из GitHub...</div>`;

  const sources = [
    { url: INDEX_API_URL, headers: { Accept: "application/vnd.github.raw+json" } },
    { url: INDEX_RAW_URL, headers: {} },
    { url: "../index.json", headers: {} },
  ];

  for (const src of sources) {
    try {
      const res = await fetch(src.url, { headers: src.headers, cache: "no-store" });
      if (!res.ok) continue;
      const data = await res.json();
      allPackages = Array.isArray(data.packages) ? data.packages : [];
      updateStats();
      renderPackages();
      return;
    } catch {
      // try next source
    }
  }

  grid.innerHTML = `
    <div class="empty-state">
      <h3>Не удалось загрузить index.json</h3>
      <p>Проверьте доступность репозитория <code class="inline-code">${REPO_OWNER}/${REPO_NAME}</code> и попробуйте обновить страницу.</p>
    </div>`;
}

function updateStats() {
  const total = allPackages.length;
  const libs = allPackages.filter((p) => p.kind === "lib").length;
  const lints = allPackages.filter((p) => p.kind === "lint-pack").length;
  const exts = allPackages.filter((p) => p.kind === "extension" || p.kind === "app").length;
  $("#statTotal").textContent = total;
  $("#statLibs").textContent = libs;
  $("#statLint").textContent = lints;
  $("#statExt").textContent = exts;
}

function escapeHtml(s) {
  return String(s || "")
    .replace(/&/g, "&amp;")
    .replace(/</g, "&lt;")
    .replace(/>/g, "&gt;")
    .replace(/"/g, "&quot;");
}

function renderPackages() {
  const grid = $("#packagesGrid");
  const q = searchQuery.trim().toLowerCase();

  const filtered = allPackages.filter((p) => {
    if (activeKind !== "all" && p.kind !== activeKind) return false;
    if (activeTarget !== "all" && p.target !== activeTarget) return false;
    if (q) {
      const hay = `${p.name} ${p.description || ""} ${p.kind} ${p.target}`.toLowerCase();
      if (!hay.includes(q)) return false;
    }
    return true;
  });

  if (allPackages.length === 0) {
    grid.innerHTML = `
      <div class="empty-state">
        <h3>В реестре пока нет опубликованных пакетов</h3>
        <p>Опубликуйте первую библиотеку, линтер-пак или расширение прямо из терминала командой <code class="inline-code">lpm publish --remote</code> — она мгновенно появится здесь.</p>
        <div class="cmd-box" style="max-width:440px;margin:0 auto;">
          <code>lpm init my_lib --lib &amp;&amp; cd my_lib &amp;&amp; lpm publish --remote</code>
          <button class="copy-btn" data-copy="lpm init my_lib --lib && cd my_lib && lpm publish --remote">Копировать</button>
        </div>
      </div>`;
    return;
  }

  if (filtered.length === 0) {
    grid.innerHTML = `
      <div class="empty-state">
        <h3>Ничего не найдено</h3>
        <p>По запросу «${escapeHtml(searchQuery)}» с выбранными фильтрами пакетов нет.</p>
      </div>`;
    return;
  }

  grid.innerHTML = filtered
    .map((pkg) => {
      const cmd = installCommand(pkg, pkg.latest);
      const kindClass = `badge-${pkg.kind || "lib"}`;
      const kindLabel = KIND_LABELS[pkg.kind] || pkg.kind || "lib";
      const versionsCount = Array.isArray(pkg.versions) ? pkg.versions.length : 1;
      return `
      <article class="pkg-card" data-pkg="${escapeHtml(pkg.name)}">
        <div class="pkg-head">
          <div>
            <h3 class="pkg-name">${escapeHtml(pkg.name)}</h3>
            <div class="pkg-badges">
              <span class="badge ${kindClass}">${escapeHtml(kindLabel)}</span>
              <span class="badge badge-muted">${escapeHtml(pkg.target || "win11")}</span>
            </div>
          </div>
          <span class="badge badge-version">v${escapeHtml(pkg.latest || "0.1.0")}</span>
        </div>
        <p class="pkg-desc">${escapeHtml(pkg.description || "Пакет LunaC++26/29 (NPABI)")}</p>
        <div class="cmd-box" onclick="event.stopPropagation()">
          <code>${escapeHtml(cmd)}</code>
          <button class="copy-btn" data-copy="${escapeHtml(cmd)}">Копировать</button>
        </div>
        <div class="pkg-foot">
          <span class="mono">${escapeHtml((pkg.integrity || "").slice(0, 20) || "NPABI")}</span>
          <span>${versionsCount} ${versionsCount === 1 ? "версия" : "версий"} · подробнее →</span>
        </div>
      </article>`;
    })
    .join("");
}

async function openPackageModal(pkgName) {
  const pkg = allPackages.find((p) => p.name === pkgName);
  if (!pkg) return;
  activeModalPkg = pkg;

  $("#modalTitle").textContent = pkg.name;
  $("#modalDesc").textContent = pkg.description || "Пакет LunaC++26/29 (NPABI)";

  const kindBadge = $("#modalKindBadge");
  kindBadge.className = `badge badge-${pkg.kind || "lib"}`;
  kindBadge.textContent = KIND_LABELS[pkg.kind] || pkg.kind || "lib";

  $("#modalTargetBadge").textContent = pkg.target || "win11";
  $("#modalIntegrity").textContent = pkg.integrity || "—";

  const versions = (Array.isArray(pkg.versions) && pkg.versions.length ? pkg.versions : [pkg.latest || "0.1.0"]).slice().reverse();
  const sel = $("#modalVersionSelect");
  sel.innerHTML = versions.map((v) => `<option value="${escapeHtml(v)}">v${escapeHtml(v)}</option>`).join("");
  sel.value = pkg.latest || versions[0];

  $("#cmdImportWrap").style.display = pkg.kind === "lib" ? "" : "none";
  updateModalCommands(sel.value);
  $("#pkgModal").classList.remove("hidden");

  await loadPackageReadme(pkg.name, sel.value);
}

function updateModalCommands(ver) {
  if (!activeModalPkg) return;
  const inst = installCommand(activeModalPkg, ver);
  const upd = updateCommand(activeModalPkg, ver);
  const imp = `import ${activeModalPkg.name}.core;`;

  $("#cmdInstall").textContent = inst;
  $("#copyInstallBtn").dataset.copy = inst;
  $("#cmdUpdate").textContent = upd;
  $("#copyUpdateBtn").dataset.copy = upd;
  $("#cmdImport").textContent = imp;
  $("#copyImportBtn").dataset.copy = imp;
  $("#modalGithubLink").href = `https://github.com/${REPO_OWNER}/${REPO_NAME}/tree/${REPO_BRANCH}/packages/${activeModalPkg.name}/${ver}`;
}

async function loadPackageReadme(name, ver) {
  const box = $("#modalReadme");
  box.textContent = "Загрузка README.md...";
  const url = `https://api.github.com/repos/${REPO_OWNER}/${REPO_NAME}/contents/packages/${name}/${ver}/README.md?ref=${REPO_BRANCH}`;
  try {
    const res = await fetch(url, { headers: { Accept: "application/vnd.github.raw+json" } });
    if (res.ok) {
      box.textContent = await res.text();
      return;
    }
  } catch {
    // fallback below
  }
  box.textContent = "README.md для этой версии не найден.";
}

// Event listeners
document.addEventListener("click", (e) => {
  const copyBtn = e.target.closest("[data-copy]");
  if (copyBtn) {
    e.stopPropagation();
    copyText(copyBtn.dataset.copy);
    return;
  }
  const card = e.target.closest(".pkg-card");
  if (card) {
    openPackageModal(card.dataset.pkg);
    return;
  }
  if (e.target.id === "pkgModal" || e.target.id === "modalClose") {
    $("#pkgModal").classList.add("hidden");
  }
});

$("#kindFilters").addEventListener("click", (e) => {
  const btn = e.target.closest(".filter-btn");
  if (!btn) return;
  document.querySelectorAll(".filter-btn").forEach((b) => b.classList.remove("active"));
  btn.classList.add("active");
  activeKind = btn.dataset.kind;
  renderPackages();
});

$("#targetFilter").addEventListener("change", (e) => {
  activeTarget = e.target.value;
  renderPackages();
});

$("#searchInput").addEventListener("input", (e) => {
  searchQuery = e.target.value;
  renderPackages();
});

$("#modalVersionSelect").addEventListener("change", (e) => {
  const v = e.target.value;
  updateModalCommands(v);
  if (activeModalPkg) loadPackageReadme(activeModalPkg.name, v);
});

$("#refreshBtn").addEventListener("click", () => fetchIndex());

document.addEventListener("keydown", (e) => {
  if (e.key === "/" && document.activeElement !== $("#searchInput")) {
    e.preventDefault();
    $("#searchInput").focus();
  } else if (e.key === "Escape") {
    $("#pkgModal").classList.add("hidden");
  }
});

fetchIndex();
