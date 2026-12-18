#!/usr/bin/env python3
"""Generate a self-contained HTML viewer (docs/level_viewer.html) for all ITP game levels."""

import glob
import json
import os
import re

GAME_ORDER = [
    ("basics_of_itp", "Basics of ITP"),
    ("advanced_repl_commands", "Advanced REPL Commands"),
    ("natural_number_game", "Natural Number Game"),
    ("set_theory", "Set Theory"),
]


def parse_level(path):
    txt = open(path, encoding="utf-8").read()
    title_m = re.search(r"^#\s+(.+)$", txt, re.M)
    title = title_m.group(1).strip() if title_m else os.path.basename(path)

    theory_m = re.search(r"^##\s+Theory:\s*(.+)$", txt, re.M)
    theory = theory_m.group(1).strip() if theory_m else "ZFC"

    def grab_list(header):
        m = re.search(rf"^##\s+{header}\n(.*?)(?=\n##\s|\Z)", txt, re.M | re.S)
        if not m:
            return []
        items = []
        for line in m.group(1).splitlines():
            s = line.strip()
            if s.startswith("- "):
                items.append(s[2:].strip())
            elif re.match(r"^\d+\.\s+", s):
                items.append(re.sub(r"^\d+\.\s+", "", s))
        return items

    def grab_block(header, lang):
        m = re.search(rf"^##\s+{header}\n```{lang}\n(.*?)\n```", txt, re.M | re.S)
        return m.group(1).strip() if m else ""

    init_b64 = grab_block("Initial State", "zfcstate")
    preloaded = grab_block("Preloaded Environment", "text")
    walkthrough = grab_block("Walkthrough", "itp")

    goal_terms = grab_list("Goal Terms")
    goal_formulas = grab_list("Goal Formulas")
    allowed_cmds = grab_list("Allowed Commands")
    locked_cmds = grab_list("Locked Commands")
    allowed_axs = grab_list("Allowed Axioms")
    locked_axs = grab_list("Locked Axioms")
    allowed_rules = grab_list("Allowed Rules")
    locked_rules = grab_list("Locked Rules")
    hints = grab_list("Hints")

    return {
        "file": path,
        "title": title,
        "theory": theory,
        "init_b64": init_b64,
        "preloaded": preloaded,
        "goal_terms": goal_terms,
        "goal_formulas": goal_formulas,
        "allowed_cmds": allowed_cmds,
        "locked_cmds": locked_cmds,
        "allowed_axs": allowed_axs,
        "locked_axs": locked_axs,
        "allowed_rules": allowed_rules,
        "locked_rules": locked_rules,
        "hints": hints,
        "walkthrough": walkthrough,
    }


def collect_games():
    games = []
    for folder, label in GAME_ORDER:
        gpath = os.path.join("games", folder)
        if not os.path.isdir(gpath):
            continue
        files = sorted(
            glob.glob(os.path.join(gpath, "level_*.md")),
            key=lambda p: int(re.search(r"(\d+)", os.path.basename(p)).group(1)),
        )
        levels = [parse_level(f) for f in files]
        games.append({"id": folder, "name": label, "levels": levels})
    return games


HTML_TEMPLATE = r"""<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width, initial-scale=1.0">
<title>Antigravity ITP — Game Level Viewer</title>
<style>
  :root {
    --bg: #0f172a;
    --panel: #1e293b;
    --panel-alt: #162032;
    --border: #334155;
    --text: #e2e8f0;
    --muted: #94a3b8;
    --accent: #38bdf8;
    --cmd-red: #f87171;
    --green: #4ade80;
    --orange: #fb923c;
    --p0: #f87171;
    --p1: #4ade80;
    --p2: #60a5fa;
    --p3: #e879f9;
    --p4: #2dd4bf;
    --p5: #fbbf24;
  }
  body.light {
    --bg: #f8fafc;
    --panel: #ffffff;
    --panel-alt: #f1f5f9;
    --border: #cbd5e1;
    --text: #0f172a;
    --muted: #475569;
    --accent: #0284c7;
    --cmd-red: #dc2626;
    --green: #16a34a;
    --orange: #ea580c;
    --p0: #dc2626;
    --p1: #16a34a;
    --p2: #2563eb;
    --p3: #c026d3;
    --p4: #0d9488;
    --p5: #d97706;
  }
  * { box-sizing: border-box; }
  body {
    margin: 0;
    font-family: -apple-system, BlinkMacSystemFont, "Segoe UI", Roboto, sans-serif;
    background: var(--bg);
    color: var(--text);
    display: flex;
    height: 100vh;
    overflow: hidden;
  }
  aside {
    width: 300px;
    background: var(--panel-alt);
    border-right: 1px solid var(--border);
    display: flex;
    flex-direction: column;
    overflow-y: auto;
    flex-shrink: 0;
    transition: width 0.2s ease, border-color 0.2s ease;
  }
  body.sidebar-collapsed aside {
    width: 0;
    border-right-color: transparent;
    overflow: hidden;
  }
  .sidebar-toggle {
    position: fixed;
    top: 12px;
    left: 308px;
    z-index: 20;
    background: var(--panel);
    color: var(--text);
    border: 1px solid var(--border);
    border-radius: 6px;
    padding: 5px 9px;
    font-size: 13px;
    cursor: pointer;
    box-shadow: 0 1px 4px rgba(0, 0, 0, 0.12);
    transition: left 0.2s ease;
  }
  .sidebar-toggle:hover { border-color: var(--accent); }
  body.sidebar-collapsed .sidebar-toggle {
    left: 12px;
  }
  .brand {
    padding: 16px;
    border-bottom: 1px solid var(--border);
    display: flex;
    align-items: center;
    justify-content: space-between;
    font-weight: 700;
    font-size: 15px;
  }
  .btn {
    background: var(--panel);
    color: var(--text);
    border: 1px solid var(--border);
    border-radius: 6px;
    padding: 5px 10px;
    font-size: 12px;
    cursor: pointer;
  }
  .btn:hover { border-color: var(--accent); }
  .game-group { border-bottom: 1px solid var(--border); }
  .game-header {
    padding: 10px 14px;
    font-weight: 600;
    font-size: 13px;
    color: var(--accent);
    cursor: pointer;
    display: flex;
    justify-content: space-between;
    align-items: center;
  }
  .level-list { display: none; padding-bottom: 6px; }
  .game-group.open .level-list { display: block; }
  .level-item {
    padding: 6px 14px 6px 24px;
    font-size: 13px;
    color: var(--muted);
    cursor: pointer;
    white-space: nowrap;
    overflow: hidden;
    text-overflow: ellipsis;
  }
  .level-item:hover { color: var(--text); background: rgba(56, 189, 248, 0.08); }
  .level-item.active {
    color: var(--text);
    background: rgba(56, 189, 248, 0.16);
    border-left: 3px solid var(--accent);
    font-weight: 600;
  }
  main {
    flex: 1;
    overflow-y: auto;
    padding: 28px 36px 28px 54px;
    max-width: 1080px;
  }
  .header-row {
    display: flex;
    align-items: center;
    justify-content: space-between;
    gap: 12px;
    margin-bottom: 18px;
  }
  h1 { margin: 0; font-size: 22px; }
  .badge {
    background: rgba(56, 189, 248, 0.15);
    color: var(--accent);
    border: 1px solid rgba(56, 189, 248, 0.35);
    padding: 3px 10px;
    border-radius: 999px;
    font-size: 12px;
    font-weight: 600;
  }
  .card {
    background: var(--panel);
    border: 1px solid var(--border);
    border-radius: 10px;
    padding: 16px 18px;
    margin-bottom: 16px;
  }
  .card h2 {
    margin: 0 0 10px 0;
    font-size: 14px;
    text-transform: uppercase;
    letter-spacing: 0.05em;
    color: var(--muted);
  }
  .expr {
    font-family: "JetBrains Mono", "Fira Code", Menlo, Consolas, monospace;
    font-size: 14px;
    line-height: 1.65;
    word-break: break-word;
  }
  .paren { font-weight: 700; padding: 0 1px; border-radius: 3px; }
  .depth-0 { color: var(--p0); }
  .depth-1 { color: var(--p1); }
  .depth-2 { color: var(--p2); }
  .depth-3 { color: var(--p3); }
  .depth-4 { color: var(--p4); }
  .depth-5 { color: var(--p5); }
  .paren.hovered { background: rgba(255, 255, 255, 0.2); outline: 1px solid currentColor; }
  body.light .paren.hovered { background: rgba(0, 0, 0, 0.12); }
  .goal-item {
    padding: 8px 12px;
    background: var(--panel-alt);
    border-radius: 6px;
    margin-bottom: 6px;
    border-left: 3px solid var(--green);
  }
  .preloaded-line { margin: 3px 0; }
  .preloaded-heading { color: var(--orange); font-weight: 700; margin-top: 8px; }
  .preloaded-env { color: var(--cmd-red); font-weight: 700; margin-top: 10px; }
  .meta-grid {
    display: grid;
    grid-template-columns: repeat(auto-fit, minmax(220px, 1fr));
    gap: 10px;
    font-size: 13px;
  }
  .meta-box {
    background: var(--panel-alt);
    padding: 10px 12px;
    border-radius: 6px;
  }
  .meta-box strong { display: block; color: var(--muted); font-size: 11px; text-transform: uppercase; margin-bottom: 4px; }
  .hint-item {
    padding: 8px 10px;
    border-radius: 6px;
    background: var(--panel-alt);
    margin-bottom: 8px;
    font-size: 14px;
    line-height: 1.55;
  }
  .hint-cmd {
    color: var(--cmd-red);
    font-family: "JetBrains Mono", Menlo, Consolas, monospace;
    font-weight: 600;
  }
  .walkthrough-line {
    padding: 3px 0;
    border-bottom: 1px dashed rgba(148, 163, 184, 0.15);
  }
  .walkthrough-op { color: var(--accent); font-weight: 700; }
  details summary { cursor: pointer; font-size: 13px; color: var(--muted); font-weight: 600; }
  .b64 {
    font-family: monospace;
    font-size: 11px;
    color: var(--muted);
    word-break: break-all;
    margin-top: 8px;
  }
</style>
</head>
<body class="light">
<button class="sidebar-toggle" id="sidebarToggle" title="Toggle levels sidebar">&#9776;</button>
<aside>
  <div class="brand">
    <span>Antigravity ITP</span>
    <button class="btn" id="themeBtn">Dark</button>
  </div>
  <div id="sidebar"></div>
</aside>
<main id="main"></main>

<script>
const GAMES = __GAMES_JSON__;

function escHtml(s) {
  return s.replace(/&/g, "&amp;").replace(/</g, "&lt;").replace(/>/g, "&gt;");
}

let pairCounter = 0;
function colorizeExpr(str) {
  const stack = [];
  let out = "";
  for (let i = 0; i < str.length; i++) {
    const ch = str[i];
    if (ch === "(" || ch === "{" || ch === "[") {
      const depth = stack.length;
      const pid = ++pairCounter;
      stack.push({ depth, pid });
      out += `<span class="depth-${depth % 6}"><span class="paren" data-pair="${pid}">${escHtml(ch)}</span>`;
    } else if (ch === ")" || ch === "}" || ch === "]") {
      if (stack.length) {
        const top = stack.pop();
        out += `<span class="paren" data-pair="${top.pid}">${escHtml(ch)}</span></span>`;
      } else {
        out += `<span class="paren depth-0">${escHtml(ch)}</span>`;
      }
    } else {
      out += escHtml(ch);
    }
  }
  while (stack.length) {
    stack.pop();
    out += "</span>";
  }
  return out;
}

function formatHint(h) {
  // Highlight single-quoted '...' commands in red and colorize parentheses inside them
  return escHtml(h).replace(/'([^']+)'/g, (_, inner) => {
    // inner is already escaped; unescape minimally for colorizeExpr
    const raw = inner.replace(/&lt;/g, "<").replace(/&gt;/g, ">").replace(/&amp;/g, "&");
    return `'<span class="hint-cmd">${colorizeExpr(raw)}</span>'`;
  });
}

function formatPreloaded(pre) {
  if (!pre) return "<span style='color:var(--muted)'>Empty root environment</span>";
  return pre.split("\n").map(line => {
    const t = line.trim();
    if (!t) return "";
    if (t.startsWith("--- Environment")) return `<div class="preloaded-env">${escHtml(t)}</div>`;
    if (t.endsWith(":")) return `<div class="preloaded-heading">${escHtml(t)}</div>`;
    const idx = t.indexOf(":=");
    if (idx !== -1) {
      const lhs = t.slice(0, idx).trim();
      const rhs = t.slice(idx + 2).trim();
      return `<div class="preloaded-line expr"><strong>${escHtml(lhs)}</strong> := ${colorizeExpr(rhs)}</div>`;
    }
    return `<div class="preloaded-line expr">${colorizeExpr(t)}</div>`;
  }).join("");
}

function formatWalkthrough(wt) {
  if (!wt) return "";
  return wt.split("\n").map((line, i) => {
    const t = line.trim();
    if (!t) return "";
    const sp = t.indexOf(" ");
    const op = sp === -1 ? t : t.slice(0, sp);
    const rest = sp === -1 ? "" : " " + colorizeExpr(t.slice(sp + 1));
    return `<div class="walkthrough-line expr"><span style="color:var(--muted)">${String(i + 1).padStart(2, " ")}.</span> <span class="walkthrough-op">${escHtml(op)}</span>${rest}</div>`;
  }).join("");
}

let activeGameIdx = 0;
let activeLevelIdx = 0;
let shownHints = 1;

function renderSidebar() {
  const sb = document.getElementById("sidebar");
  sb.innerHTML = GAMES.map((g, gi) => `
    <div class="game-group ${gi === activeGameIdx ? "open" : ""}">
      <div class="game-header" onclick="toggleGame(${gi})">
        <span>${escHtml(g.name)}</span>
        <span>${g.levels.length}</span>
      </div>
      <div class="level-list">
        ${g.levels.map((lv, li) => `
          <div class="level-item ${gi === activeGameIdx && li === activeLevelIdx ? "active" : ""}"
               onclick="selectLevel(${gi}, ${li})">
            ${escHtml(lv.title)}
          </div>
        `).join("")}
      </div>
    </div>
  `).join("");
}

function renderMain() {
  const g = GAMES[activeGameIdx];
  const lv = g.levels[activeLevelIdx];
  const main = document.getElementById("main");

  const metaItems = [];
  if (lv.allowed_cmds.length) metaItems.push(["Allowed Commands", lv.allowed_cmds.join(", ")]);
  if (lv.locked_cmds.length) metaItems.push(["Locked Commands", lv.locked_cmds.join(", ")]);
  if (lv.allowed_axs.length) metaItems.push(["Allowed Axioms", lv.allowed_axs.join(", ")]);
  if (lv.locked_axs.length) metaItems.push(["Locked Axioms", lv.locked_axs.join(", ")]);
  if (lv.allowed_rules.length) metaItems.push(["Allowed Rules", lv.allowed_rules.join(", ")]);
  if (lv.locked_rules.length) metaItems.push(["Locked Rules", lv.locked_rules.join(", ")]);

  const visibleHints = lv.hints.slice(0, shownHints);

  main.innerHTML = `
    <div class="header-row">
      <div>
        <div style="font-size:12px;color:var(--muted);margin-bottom:4px;">${escHtml(g.name)} &bull; ${escHtml(lv.file)}</div>
        <h1>${escHtml(lv.title)}</h1>
      </div>
      <span class="badge">${escHtml(lv.theory)}</span>
    </div>

    ${(lv.goal_terms.length || lv.goal_formulas.length) ? `
    <div class="card">
      <h2>Goals</h2>
      ${lv.goal_terms.map(t => `<div class="goal-item expr"><strong>Term:</strong> ${colorizeExpr(t)}</div>`).join("")}
      ${lv.goal_formulas.map(f => `<div class="goal-item expr"><strong>Formula:</strong> ${colorizeExpr(f)}</div>`).join("")}
    </div>` : ""}

    <div class="card">
      <h2>Preloaded Environment</h2>
      ${formatPreloaded(lv.preloaded)}
    </div>

    ${metaItems.length ? `
    <div class="card">
      <h2>Constraints</h2>
      <div class="meta-grid">
        ${metaItems.map(([k, v]) => `<div class="meta-box"><strong>${escHtml(k)}</strong><span>${escHtml(v)}</span></div>`).join("")}
      </div>
    </div>` : ""}

    <div class="card">
      <div style="display:flex;justify-content:space-between;align-items:center;margin-bottom:10px;">
        <h2 style="margin:0;">Hints (${Math.min(shownHints, lv.hints.length)} / ${lv.hints.length})</h2>
        <div style="display:flex;gap:6px;">
          <button class="btn" onclick="nextHint()">Next Hint</button>
          <button class="btn" onclick="allHints()">Show All</button>
        </div>
      </div>
      ${visibleHints.map((h, i) => `<div class="hint-item">${i + 1}. ${formatHint(h)}</div>`).join("")}
    </div>

    <div class="card">
      <details>
        <summary>Walkthrough (${lv.walkthrough.split("\n").filter(Boolean).length} steps)</summary>
        <div style="margin-top:10px;">${formatWalkthrough(lv.walkthrough)}</div>
      </details>
    </div>

    <div class="card">
      <details>
        <summary>Raw Initial State (Base64 .zfcstate)</summary>
        <div class="b64">${escHtml(lv.init_b64)}</div>
      </details>
    </div>
  `;
}

function toggleGame(gi) {
  const groups = document.querySelectorAll(".game-group");
  if (groups[gi]) groups[gi].classList.toggle("open");
}

function selectLevel(gi, li) {
  activeGameIdx = gi;
  activeLevelIdx = li;
  shownHints = 1;
  renderSidebar();
  renderMain();
}

function nextHint() {
  const lv = GAMES[activeGameIdx].levels[activeLevelIdx];
  if (shownHints < lv.hints.length) {
    shownHints++;
    renderMain();
  }
}

function allHints() {
  shownHints = GAMES[activeGameIdx].levels[activeLevelIdx].hints.length;
  renderMain();
}

const themeBtn = document.getElementById("themeBtn");
themeBtn.addEventListener("click", () => {
  const isLight = document.body.classList.toggle("light");
  themeBtn.textContent = isLight ? "Dark" : "Light";
});

document.getElementById("sidebarToggle").addEventListener("click", () => {
  document.body.classList.toggle("sidebar-collapsed");
});

document.addEventListener("mouseover", e => {
  const p = e.target.closest(".paren");
  if (!p) return;
  const pid = p.dataset.pair;
  if (!pid || pid === "0") return;
  document.querySelectorAll(`.paren[data-pair="${pid}"]`).forEach(el => el.classList.add("hovered"));
});
document.addEventListener("mouseout", e => {
  const p = e.target.closest(".paren");
  if (!p) return;
  const pid = p.dataset.pair;
  if (!pid || pid === "0") return;
  document.querySelectorAll(`.paren[data-pair="${pid}"]`).forEach(el => el.classList.remove("hovered"));
});

renderSidebar();
renderMain();
</script>
</body>
</html>
"""


def main():
    games = collect_games()
    os.makedirs("docs", exist_ok=True)
    html = HTML_TEMPLATE.replace("__GAMES_JSON__", json.dumps(games, ensure_ascii=False))
    out_path = os.path.join("docs", "level_viewer.html")
    with open(out_path, "w", encoding="utf-8") as f:
        f.write(html)
    total = sum(len(g["levels"]) for g in games)
    print(f"Generated {out_path} with {len(games)} games and {total} levels.")


if __name__ == "__main__":
    main()
