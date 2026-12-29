"use strict";

const english = {
  skip: "Skip to content", navigation: "Main navigation", home: "Home",
  features: "Features", downloads: "Downloads", news: "News",
  language: "Choose language", download: "Download", menu: "Menu",
  version: "Version 1.0",
  intro: "An independent launcher for Minecraft. Create builds, install mods and make the game your own.",
  windows: "Download for Windows", screens: "Screenshots", size: "6.4 MB",
  builds: "Manage your builds",
  buildsCopy: "Create separate builds with Vanilla, Fabric, Forge, NeoForge or Quilt. Each has its own worlds and mods.",
  mods: "Modrinth and CurseForge",
  modsCopy: "Find compatible mods and review dependencies before installing. CurseForge requires an API key.",
  accounts: "Sign in with Ely.by",
  accountsCopy: "Add Ely.by accounts and offline profiles. Switch between them before you play.",
  appearance: "Personalization",
  appearanceCopy: "Switch between English and Russian. Choose a background or upload your own image.",
  expand: "Enlarge screenshot", prev: "Previous screenshot", next: "Next screenshot", close: "Close",
  archive: "Download installer", requirements: "System requirements",
  system: "System", systemCopy: "Windows 10 (1809 or later) or Windows 11, x64",
  runtime: "Runtime", storage: "Disk space",
  storageCopy: "13 MB for setup. Allow extra space for the cache, Java, the game and mods.",
  internet: "Internet", internetCopy: "Required to download the game and mods and to sign in with Ely.by",
  hardware: "Memory and graphics requirements depend on your version of Minecraft and the mods you use.",
  history: "Version history",
  historyCopy: "Repairable installation, build and account management, Java installation, memory settings, two mod catalogs and Maximum FPS. Available in English and Russian.",
  update: "New feature", fpsTitle: "Maximum FPS",
  fpsNews: "Find performance mods under My builds or Mods. Review the suggestions and install the mods you’re missing.",
  interface: "Interface", themesTitle: "Three scenes or your own",
  themesNews: "The new home screen remembers your background. Browse scenes using the arrows or open Appearance to choose a local image.",
  status: "Windows build", releaseTitle: "Release 1.0",
  releaseNews: "KrenexMC 1.0 introduces a new title bar. The app verifies downloads and keeps your build folder when you remove a build from the list.",
  questions: "Frequently asked questions",
  qInstall: "How do I install KrenexMC?",
  step1: "Download and run KrenexMC-Setup.exe. Select the language, folder and shortcuts.",
  step2: "Wait for the system check, click Install and launch KrenexMC. Run setup again to repair the app.",
  step3: "Add an account, select New build and choose a Minecraft version and loader. Select Play to launch the game.",
  qJava: "Do I need to install Java separately?",
  aJava: "KrenexMC downloads the right Java version when installing the game. To do it in advance, open Settings, select a build under Java and choose Install Java.",
  qMods: "How do I install mods?",
  aMods: "Create a Fabric, Forge, NeoForge or Quilt build. In Mods, select your build and catalog. CurseForge requires an API key in Windows Credential Manager. Click the download icon, review dependencies, select optional mods and confirm.",
  qStart: "What if the launcher won’t open?",
  aStart: "Check the Windows version and architecture. Close KrenexMC and run setup again to repair it. If the window is blank, check that Microsoft Edge WebView2 Runtime is installed.",
  qCrash: "Why does the game crash on startup?",
  aCrash: "Under My builds, select Repair build next to the affected build, then Start repair. You’ll need internet access. Your worlds, mods and settings will be kept. If crashes started after you added a mod, check its version and dependencies. For details, open minecraft.log under Settings → Logs.",
  contactTeam: "Contact Krenex Team",
  independent: "KrenexMC is an unofficial Minecraft project by Krenex Team. It is not affiliated with or approved by Mojang or Microsoft.",
  back: "Back to top"
};

const slides = [
  { file: "home", ru: "Главный экран", en: "Home screen" },
  { file: "builds", ru: "Мои сборки", en: "My builds" },
  { file: "themes", ru: "Оформление", en: "Appearance" },
  { file: "winter", ru: "Северное сияние", en: "Northern lights" }
];

const gallery = document.querySelector("#gallery");
const preview = document.querySelector("#preview");
const fullShot = document.querySelector("#full-shot");
const controls = document.querySelectorAll(".slide-controls");
let currentSlide = 0;

function showSlide(index) {
  currentSlide = (index + slides.length) % slides.length;
  const slide = slides[currentSlide];
  const lang = document.documentElement.lang;
  preview.src = "assets/" + slide.file + (lang === "en" ? "-en" : "") + ".webp";
  preview.alt = "KrenexMC — " + slide[lang];
  fullShot.src = preview.src;
  fullShot.alt = preview.alt;
  for (const row of controls) {
    row.querySelector(".caption").textContent = slide[lang];
    row.querySelectorAll(".dots button").forEach((button, i) => {
      button.setAttribute("aria-label", slides[i][lang]);
      button.setAttribute("aria-pressed", i === currentSlide);
    });
  }
}

for (const row of controls) {
  row.querySelector(".prev").onclick = () => showSlide(currentSlide - 1);
  row.querySelector(".next").onclick = () => showSlide(currentSlide + 1);
  slides.forEach((slide, i) => {
    const button = document.createElement("button");
    button.type = "button";
    button.onclick = () => showSlide(i);
    row.querySelector(".dots").append(button);
  });
}
document.querySelector("#screens").onclick = () => gallery.showModal();
document.querySelector(".frame").onclick = () => gallery.showModal();
gallery.querySelector(".close").onclick = () => gallery.close();
gallery.addEventListener("click", event => {
  if (event.target !== gallery) return;
  const box = gallery.getBoundingClientRect();
  if (event.clientX < box.left || event.clientX > box.right ||
      event.clientY < box.top || event.clientY > box.bottom) gallery.close();
});
gallery.addEventListener("keydown", event => {
  if (event.key === "ArrowRight") showSlide(currentSlide + 1);
  if (event.key === "ArrowLeft") showSlide(currentSlide - 1);
});

let startTouch;
fullShot.addEventListener("touchstart", event => {
  startTouch = event.touches.length === 1 ? event.touches[0] : null;
}, { passive: true });
fullShot.addEventListener("touchend", event => {
  if (!startTouch) return;
  const endTouch = event.changedTouches[0];
  const dx = endTouch.clientX - startTouch.clientX;
  if (Math.abs(dx) > 45 && Math.abs(dx) > Math.abs(endTouch.clientY - startTouch.clientY)) {
    showSlide(currentSlide - Math.sign(dx));
  }
  startTouch = null;
}, { passive: true });

const nav = document.querySelector("#navigation");
const burger = document.querySelector(".burger");
const languageToggle = document.querySelector(".language-toggle");
const languages = document.querySelector("#languages");
const links = [...nav.querySelectorAll("a")];
const sections = links.map(link => document.querySelector(link.hash));

function setMenu(active) {
  nav.classList.toggle("open", active === nav);
  burger.setAttribute("aria-expanded", active === nav);
  burger.querySelector("use").setAttribute("href", active === nav ? "#i-x" : "#i-menu");
  languages.hidden = active !== languages;
  languageToggle.setAttribute("aria-expanded", active === languages);
}

burger.onclick = () => {
  setMenu(nav.classList.contains("open") ? null : nav);
  if (nav.classList.contains("open")) nav.querySelector("[aria-current]").focus();
};
languageToggle.onclick = () => setMenu(languages.hidden ? languages : null);
nav.addEventListener("click", event => {
  if (event.target.closest("a")) setMenu(null);
});
function closeOutsideMenu(event) {
  if (nav.classList.contains("open") && !event.target.closest(".burger, nav")) setMenu(null);
  if (!languages.hidden && !event.target.closest(".language")) setMenu(null);
}
document.addEventListener("click", closeOutsideMenu);
document.addEventListener("focusin", closeOutsideMenu);
document.addEventListener("keydown", event => {
  if (event.key !== "Escape") return;
  if (nav.classList.contains("open")) burger.focus();
  if (!languages.hidden) languageToggle.focus();
  setMenu(null);
});
matchMedia("(max-width: 980px)").addEventListener("change", () => setMenu(null));

function highlightSection() {
  const threshold = document.querySelector("header").offsetHeight + 48;
  const atEnd = window.scrollY + window.innerHeight >= document.documentElement.scrollHeight - 2;
  let active = 0;
  sections.forEach((section, i) => {
    if (section.getBoundingClientRect().top <= threshold) active = i;
  });
  if (atEnd) {
    const target = links.findIndex(link => link.hash === location.hash);
    const visible = target >= 0 && sections[target].getBoundingClientRect().top >= threshold - 20;
    active = visible ? target : links.length - 1;
  }
  const previous = nav.querySelector("[aria-current]");
  if (previous !== links[active]) {
    previous?.removeAttribute("aria-current");
    links[active].setAttribute("aria-current", "location");
  }
}

window.addEventListener("scroll", highlightSection, { passive: true });
window.addEventListener("resize", highlightSection);
window.addEventListener("hashchange", highlightSection);
document.addEventListener("toggle", highlightSection, true);

const translated = [...document.querySelectorAll("[data-t], [data-label]")].map(node => ({
  node,
  key: node.dataset.t || node.dataset.label,
  original: node.dataset.t ? node.textContent : node.getAttribute("aria-label")
}));
const titleRu = document.title;
const description = document.querySelector('meta[name="description"]');
const descriptionRu = description.content;
const preference = "krenexmc.site.language";

function setLanguage(lang) {
  document.documentElement.lang = lang;
  for (const { node, key, original } of translated) {
    const copy = lang === "en" ? english[key] : original;
    if (node.dataset.t) node.textContent = copy;
    else node.setAttribute("aria-label", copy);
  }
  document.querySelector("#current-language").textContent = lang.toUpperCase();
  for (const option of languages.children) option.setAttribute("aria-pressed", lang === option.lang);
  document.title = lang === "ru" ? titleRu : "KrenexMC — Minecraft launcher for Windows";
  description.content = lang === "ru" ? descriptionRu :
    "Download KrenexMC 1.0 for Windows x64. Manage Minecraft builds, install mods from Modrinth, sign in with Ely.by and customize your game.";
  document.querySelector('[property="og:title"]').content = document.title;
  document.querySelector('[property="og:description"]').content = description.content;
  showSlide(currentSlide);
  highlightSection();
}

for (const option of languages.children) {
  option.onclick = () => {
    setMenu(null);
    languageToggle.focus();
    setLanguage(option.lang);
    const url = new URL(location.href);
    url.searchParams.set("lang", option.lang);
    history.replaceState(null, "", url);
    try { localStorage.setItem(preference, option.lang); } catch { /* Storage can be disabled. */ }
  };
}

let initialLanguage = new URL(location.href).searchParams.get("lang");
if (!["ru", "en"].includes(initialLanguage)) {
  try { initialLanguage = localStorage.getItem(preference); } catch { /* Use Russian. */ }
}
setLanguage(initialLanguage === "en" ? "en" : "ru");
