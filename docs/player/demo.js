import tunes from "./tunes.js";

const byId = (id) => document.getElementById(id);
const keyboard = byId("keys");
const status = byId("hint");
const lcd = byId("screen").getContext("2d");
const image = lcd.createImageData(240, 240);
const speeds = tunes.map((tune) => tune.bpm);
const modes = {
  en: ["Free Play", "By Ear", "Fireflies", "In Rhythm"],
  fr: ["Jeu libre", "À l’oreille", "Lucioles", "En rythme"],
};
const instructions = {
  en: [
    "Play any notes you like.",
    "Find the next note by ear.",
    "Tap the glowing key. Try the letter keys on your keyboard, too.",
    "Tap any key to play the next note of the tune.",
  ],
  fr: [
    "Joue les notes de ton choix.",
    "Trouve la prochaine note à l’oreille.",
    "Touche la note éclairée. Tu peux aussi utiliser les lettres du clavier.",
    "Touche une note au choix pour jouer la suite de l’air.",
  ],
};
const keys = new Map();
const held = new Map();
const releaseTimers = new Map();
const pressedAt = new Map();
const codeToNote = new Map();
const symbols = [
  "C",
  "C♯",
  "D",
  "D♯",
  "E",
  "F",
  "F♯",
  "G",
  "G♯",
  "A",
  "A♯",
  "B",
];
// Letter keys run from C4 to E5; the row immediately above plays the black keys.
const shortcuts = {
  60: "A",
  61: "W",
  62: "S",
  63: "E",
  64: "D",
  65: "F",
  66: "T",
  67: "G",
  68: "Y",
  69: "H",
  70: "U",
  71: "J",
  72: "K",
  73: "O",
  74: "L",
  75: "P",
};
let context, node;
let phase = "off";
let language = "en";
let mode = 2;
let song = 0;
let listening = false;
let litNote = "";

function local(english, french) {
  return language === "en" ? english : french;
}
function send(message) {
  node.port.postMessage(message);
}
function tap(id) {
  send({ key: id, down: true });
  send({ key: id, down: false });
}
function hint() {
  if (mode === 2 && !listening && matchMedia("(pointer: coarse)").matches) {
    status.textContent = local(
      "Tap the glowing key to play the next note.",
      "Touche la note éclairée pour jouer la suite.",
    );
    return;
  }
  status.textContent = listening
    ? local(
        "Listen to the loop, or tap a key to take over.",
        "Écoute la boucle ou touche une note pour reprendre la main.",
      )
    : instructions[language][mode];
}
function transportLabel() {
  byId("listen").textContent = listening
    ? local("■ Stop loop", "■ Arrêter")
    : local("▶ Listen to tune", "▶ Écouter l’air");
  byId("listen").setAttribute("aria-pressed", String(listening));
}
function controls() {
  document.documentElement.lang = language;
  for (const label of document.querySelectorAll("[data-en]"))
    label.textContent = label.dataset[language];
  byId("song").replaceChildren(
    ...tunes.map((tune, index) => new Option(tune[language], index)),
  );
  byId("song").value = song;
  byId("mode").textContent = modes[language][mode] + " ↻";
  byId("tempo").textContent = speeds[song];
  transportLabel();
  if (phase === "playing") hint();
}
function screen(buffer) {
  const pixels = new Uint16Array(buffer);
  for (let i = 0; i < pixels.length; i++) {
    const pixel = pixels[i],
      offset = i * 4;
    image.data[offset] = ((pixel >>> 11) * 255) / 31;
    image.data[offset + 1] = (((pixel >>> 5) & 63) * 255) / 63;
    image.data[offset + 2] = ((pixel & 31) * 255) / 31;
    image.data[offset + 3] = 255;
  }
  lcd.putImageData(image, 0, 0);
}
function report({ data }) {
  if (data.error) {
    failed(data.error);
    return;
  }
  if (data.screen) {
    screen(data.screen);
    if (phase === "starting") {
      phase = "playing";
      byId("start").hidden = true;
      byId("listen").hidden = false;
      byId("settings").disabled = false;
      byId("extra").disabled = false;
      byId("language").disabled = false;
      for (const key of keys.values()) key.disabled = false;
      controls();
    }
  }
  if (data.leds) {
    let next = "";
    for (const [pitch, key] of keys) {
      const lit = data.leds[14 + pitch - 53] >= 0.9;
      key.classList.toggle("lit", lit);
      if (lit) next = key.dataset.note;
    }
    const nowListening = data.leds[12] >= 0.9;
    if (nowListening !== listening) {
      listening = nowListening;
      transportLabel();
      hint();
    }
    if (litNote !== next) {
      litNote = next;
      byId("next-note").textContent =
        next && !listening ? local("Next note ", "Note suivante ") + next : "";
    }
  }
}
function failed(error) {
  console.error(error);
  releaseAll();
  const oldContext = context;
  if (node) {
    node.port.onmessage = null;
    node.disconnect();
  }
  if (oldContext && oldContext.state !== "closed")
    oldContext.close().catch(() => {});
  context = node = null;
  phase = "off";
  mode = 2;
  song = 0;
  listening = false;
  language = "en";
  litNote = "";
  speeds.splice(0, speeds.length, ...tunes.map((tune) => tune.bpm));
  byId("next-note").textContent = "";
  for (const key of keys.values()) {
    key.disabled = true;
    key.classList.remove("lit", "held");
  }
  byId("listen").hidden = true;
  byId("start").hidden = false;
  byId("start").disabled = false;
  byId("start").textContent = "↻ Try again";
  byId("settings").disabled = true;
  byId("extra").disabled = true;
  byId("language").disabled = true;
  controls();
  status.textContent =
    "Audio could not start. Tap to retry in a browser with Web Audio.";
}
async function start() {
  if (phase !== "off") return;
  phase = "starting";
  byId("start").disabled = true;
  status.textContent = "Starting the FM-1…";
  try {
    context = new AudioContext({ sampleRate: 44100 });
    const resume = context.resume(); // Must be requested during the user's click (mobile Safari).
    const [, , bytes] = await Promise.all([
      resume,
      context.audioWorklet.addModule(
        new URL("./fm1-worklet.js", import.meta.url),
      ),
      fetch(new URL("./mini-maestro.wasm", import.meta.url)).then(
        (response) => {
          if (!response.ok)
            throw Error("Firmware download failed: " + response.status);
          return response.arrayBuffer();
        },
      ),
    ]);
    node = new AudioWorkletNode(context, "fm1", {
      numberOfInputs: 0,
      outputChannelCount: [2],
    });
    node.onprocessorerror = () => failed("Audio processor stopped");
    node.port.onmessage = report;
    node.connect(context.destination);
    send({ master: Number(byId("volume").value) });
    node.port.postMessage({ wasm: bytes }, [bytes]);
  } catch (error) {
    failed(error);
  }
}

function keyDown(source, pitch) {
  if (phase !== "playing" || held.has(source)) return;
  if (context.state === "suspended" || context.state === "interrupted")
    context.resume().catch(console.error);
  const wasHeld = [...held.values()].includes(pitch);
  held.set(source, pitch);
  if (wasHeld) return;
  const key = 14 + pitch - 53;
  if (releaseTimers.has(pitch)) {
    clearTimeout(releaseTimers.get(pitch));
    releaseTimers.delete(pitch);
    send({ key, down: false });
  }
  pressedAt.set(pitch, performance.now());
  keys.get(pitch).classList.add("held");
  send({ key, down: true });
}
function keyUp(source) {
  const pitch = held.get(source);
  if (pitch === undefined) return;
  held.delete(source);
  if ([...held.values()].includes(pitch)) return;
  keys.get(pitch).classList.remove("held");
  const delay = Math.max(0, 45 - (performance.now() - pressedAt.get(pitch)));
  releaseTimers.set(
    pitch,
    setTimeout(() => {
      releaseTimers.delete(pitch);
      if (node) send({ key: 14 + pitch - 53, down: false });
    }, delay),
  );
}
function releaseAll() {
  for (const source of [...held.keys()]) keyUp(source);
  for (const [pitch, timer] of releaseTimers) {
    clearTimeout(timer);
    if (node) send({ key: 14 + pitch - 53, down: false });
  }
  releaseTimers.clear();
}

let whiteCount = 0;
for (let pitch = 53; pitch <= 79; pitch++) {
  const symbol = symbols[pitch % 12];
  const black = symbol.includes("♯");
  const note = symbol + (Math.floor(pitch / 12) - 1);
  const button = document.createElement("button");
  button.type = "button";
  button.className = "key " + (black ? "black" : "white");
  button.disabled = true;
  button.dataset.note = note;
  button.setAttribute("aria-label", note);
  button.style.width = ((black ? 0.61 : 1) * 100) / 16 + "%";
  button.style.left = ((whiteCount - (black ? 0.305 : 0)) * 100) / 16 + "%";
  if (!black) whiteCount++;
  const letter = shortcuts[pitch];
  const label = document.createElement("span");
  label.textContent = note;
  if (letter) {
    codeToNote.set(letter.toLowerCase(), pitch);
    button.title = note + " · " + letter;
    const shortcut = document.createElement("small");
    shortcut.textContent = letter;
    label.append(shortcut);
  }
  button.append(label);
  button.onpointerdown = (event) => {
    if (event.button !== 0) return;
    button.setPointerCapture(event.pointerId);
    keyDown("p" + event.pointerId, pitch);
  };
  button.onpointerup =
    button.onpointercancel =
    button.onlostpointercapture =
      (e) => keyUp("p" + e.pointerId);
  // Assistive technology and keyboard activation emit a click with no pointer.
  button.onclick = (event) => {
    if (event.detail === 0) {
      const id = "a" + pitch;
      keyDown(id, pitch);
      keyUp(id);
    }
  };
  keyboard.append(button);
  keys.set(pitch, button);
}
window.addEventListener("keydown", (event) => {
  if (
    phase !== "playing" ||
    event.repeat ||
    event.ctrlKey ||
    event.metaKey ||
    event.altKey ||
    event.target.matches("select,input,textarea")
  )
    return;
  const note = codeToNote.get(event.key.toLowerCase());
  if (note !== undefined) {
    event.preventDefault();
    keyDown(event.code, note);
  }
});
window.addEventListener("keyup", (e) => keyUp(e.code));
window.addEventListener("blur", releaseAll);
document.addEventListener("visibilitychange", () => {
  if (document.hidden) releaseAll();
});

for (const button of document.querySelectorAll("[data-key]")) {
  button.onclick = () => tap(Number(button.dataset.key));
}
for (const button of document.querySelectorAll("[data-encoder]")) {
  button.onclick = () =>
    send({ enc: Number(button.dataset.encoder), steps: 1 });
}
byId("volume").oninput = (event) =>
  send({ master: Number(event.target.value) });
byId("start").onclick = start;
byId("listen").onclick = () => tap(12);
byId("song").onchange = (event) => {
  const next = Number(event.target.value);
  send({ enc: 0, steps: next - song });
  song = next;
  byId("tempo").textContent = speeds[song];
};
byId("mode").onclick = () => {
  tap(3);
  mode = (mode + 1) % 4;
  byId("mode").textContent = modes[language][mode] + " ↻";
  hint();
};
function tempo(delta) {
  speeds[song] = Math.max(30, Math.min(240, speeds[song] + delta));
  send({ enc: 2, steps: delta });
  byId("tempo").textContent = speeds[song];
}
byId("slower").onclick = () => tempo(-5);
byId("faster").onclick = () => tempo(5);
byId("language").onclick = () => {
  tap(7);
  language = language === "en" ? "fr" : "en";
  controls();
};
controls();
