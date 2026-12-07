# Website (Portfolio) construction rules

**Status: proposal.** These rules decide which parts of Pages go into the Website derivative (the static
portfolio product) and which stay in Pages for Business and Education. No tool enforces them yet; they are the
input the Website constructor and its checks would implement. The concrete lists in sections 2 and 3 come from an
audit of `upstream/main` at `ba9a8e67c` and rechecked at `552d1deb9` (2026-12-07) and will drift as Pages changes; the rules in sections 1, 4,
5 and 6 should not.

**Terms.** *Pages* is the full source that Business and Education are built from. *Website* is the static
derivative, for a student portfolio or an organization's simple site. A *backend call* is any request to Flask,
Spring, the socket server or LiveKit: an import of `assets/js/api/config.js` or `assets/js/login/`, a use of
`pythonURI` or `javaURI`, a request to `/api/` or `/mvc/`, or a `socket.io` or LiveKit connection.

## 1. The test every file must pass to enter Website

- **W1. No backend.** It works with Flask, Spring and the socket server unreachable, and makes no backend call.
- **W2. Partial features.** If only part of a feature needs a backend (saving a score, a balance, a leaderboard),
  the Website copy drops that part. The feature is kept only if it then works and shows no error.
- **W3. Third-party calls.** Allowed only to public services that need no key, and only if a failure is silent
  (the iTunes search in `mansionGame` and `red-riding`). An API key is never shipped: a call that needs a secret is
  removed.
- **W4. Dependencies travel with the feature.** Its layouts, includes, scripts, styles, images and data files come
  with it, and nothing else does. Directories are not copied wholesale.
- **W5. Absent, not hidden.** A page that fails W1 is left out of the build, not just out of the menu. No link may
  point to an absent page.
- **W6. Public by default.** A static site is public even where its navigation hides a page. No school names,
  rosters, student work, real accounts, email addresses, OAuth client IDs, analytics IDs, or Pages' own `CNAME`.
- **W7. The owner's after setup.** The homepage, About page, configuration, navigation, branding and domain belong
  to whoever creates a site from the template.

## 2. What goes into Website

| Part | Source | Condition |
|---|---|---|
| Styles and themes | `_sass/`, `_themes/` | Only what included pages use. Remove theme links to login pages (`_themes/cayman/_config.yml` lists `navigation/logintoolkit.md`, which no longer exists in Pages either). |
| Site files | favicons, `404.html`, `manifest.json`, referenced `images/` | Only what included pages use. |
| Homepage and About | `_projects/systems/portfolio` | Per its `docs/INTEGRATION.md`. Owner-editable from the first build. |
| Beginner lessons | `_projects/lessons/newbies` | Shared with Portfolio, as its integration policy says. |
| Browser games, as they are | `castle-game`, `heist-exe`, `nod-game`, `pirate-hunt`, `platformer`, `racing-game`, `spline-barriers`, `voidstriker` | No network calls found. |
| Browser games, public calls only | `mansionGame`, `red-riding` | They search the public iTunes API; it must fail silently (W3). |
| After a change | `escape-the-tower` | Remove its browser call to `api.anthropic.com`, which has no key and cannot work (W3). |
| After a change | `gamify` | Remove the Spring balance update in `levels/GameLevelEnd.js` (W2). Required: the Portfolio homepage redirects to `/gamify` (decision 3). |
| After a change | `systems/gamebuilder` | Local workbench only; check its runner and assets (W4). |
| Later | `systems/ui-builder` | Not in the first Website (decision 2). Today it has 14 files with Flask references and 11 with Spring. |

## 3. What stays in Pages (Business and Education only)

| Group | Projects and folders |
|---|---|
| Accounts and identity | `systems/login`, `profile`, `onboarding`, `microblog`, `events`, and the backend parts of `blogs` |
| Communication | `systems/messages`, `calls` (LiveKit), `calendar`, `help-desk`, `lesson-feedback`; `games/tag-game-multiplayer`; `node_backend/` |
| Classroom | `systems/courses`, `grades`, `class_manage`, `capstone`, `topics`, `auto-generator`, `auto-generator-ui`, `scraper`, `ai-ab-engine`; `games/cs-pathway` |
| Course content | Every lesson collection except `newbies`: `csa1`, `csa2`, `cs112`, `cs113`, `ds2`, `java`, `python`, `javascript`, `flask`, `sass`, and the rest |
| Site-wide content | `_posts/`, `_notebooks/`, `hacks/`, `navigation/`, `media/`, `design/`, `docs/`, `make-debug/`, `tests/`, and school data in `_data/` |

## 4. What Website replaces instead of reusing

- **R1. Header.** The Pages header (`_includes/themes/minima/header.html`) imports `config.js` and starts the navbar
  login on every page, so it contacts Flask and Spring on every page load. Website needs its own header with no
  login, session or backend import.
- **R2. Head scripts.** `_includes/head-custom.html` loads CodeMirror, Tailwind (twice), DataTables and face-api on
  every page. Website loads only what each page uses, and never face-api by default.
- **R3. `_config.yml`.** Website's own: title, `url`, `baseurl` and owner details, with no `kit.backend`, no
  `google_client_id` and no backend switches. `spring: false` alone does not make a site static.
- **R4. Homepage and About.** From `systems/portfolio`, owned by the site's owner (W7).
- **R5. `CNAME`.** None by default; only the owner's domain. `open-coding-society/website` could take
  `open-codingsociety.com` once its DNS moves.
- **R6. README, Makefile, deployment workflow.** A `build-website` entry point that runs the project build and
  Jekyll, with no Docker, database, Flask or Spring.
- **R7. Navigation.** Generated from the included parts only (W5).

## 5. Checks a constructed Website must pass

- **V1. Source scan.** No file in the staged tree matches `pythonURI`, `javaURI`, `api/config.js`,
  `assets/js/login/`, `/api/`, `/mvc/`, `socket.io` or `livekit`.
- **V2. Browser run.** Every page is opened with network logging on: no request reaches a backend host, and no
  console error appears.
- **V3. Links.** Every internal link resolves inside the Website; none points to an excluded page.
- **V4. Clean build.** It builds from a fresh clone with Ruby, and Python for notebook conversion only (decision 5),
  without Docker, a database, Flask or Spring.
- **V5. Scrub scan.** No Pages `CNAME`, OAuth client ID, analytics ID, school name or example account remains.

## 6. Rules for Pages, so that Website stays possible

- **P1. Declare products.** Each new project states which products it belongs to (website, business, education).
  A project that fails W1 cannot list website.
- **P2. One way to reach a backend.** Backend access goes through `assets/js/api/config.js` and the login module.
  Shared layouts, includes and games never contain backend URLs of their own.
- **P3. Shared layouts survive without a backend.** With every backend unreachable, a shared layout still renders
  without blocking errors.
- **P4. Optional backend parts are isolated.** In a game or tool, a backend-dependent part (a score or balance
  update) lives in one function or file that Website can drop.
- **P5. No secrets in Pages.** No API keys or credentials in any file.

## 7. Decisions

Settled on 2026-12-07 from the audit; each can be revisited in Pages.

1. **Lesson collections: `newbies` only.** Website is a personal or organization site, not a course site. The other
   collections carry school material that W6 would require scrubbing, and they stay Education's. An owner adds their
   own content instead.
2. **UI Builder: not in the first Website.** It has 25 files with backend calls. It joins Website once its local
   mode is separated from Flask and Spring (P4) and passes V1 and V2.
3. **`gamify` is required in the first Website.** The Portfolio homepage redirects to `/gamify`, so its Spring
   balance update (W2) must be removed before Website can ship.
4. **`open-coding-society/website` becomes the default Website** and replaces `open-codingsociety.com`, but only
   after a constructed Website passes V1 to V5. The current site stays up until then, and the domain moves last.
5. **A Website build may require Python, for notebook conversion only.** The `newbies` lessons include three
   notebooks. Nothing else in the build may need Python packages, and nothing may need Docker, a database, Flask
   or Spring (V4).
