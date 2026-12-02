import tunes from "./tunes.js";
import { mountPanel } from "./fm1-panel.js";

const byId = (id) => document.getElementById(id);
const select = byId("song"),
  status = byId("status"),
  startButton = byId("start");
const lcd = byId("screen").getContext("2d"),
  frame = lcd.createImageData(240, 240);
const pending = [],
  noteDownAt = new Map(),
  releases = new Map();
const modes = {
  en: [
    "Play from memory.",
    "Find each note by ear.",
    "Follow the lit key.",
    "Tap any note to set the rhythm.",
  ],
  fr: [
    "Joue de mémoire.",
    "Trouve chaque note à l’oreille.",
    "Suis la touche éclairée.",
    "Touche une note au choix pour donner le rythme.",
  ],
};
let audio,
  node,
  phase = "off",
  song = 0,
  mode = 2,
  lang = "en",
  listening = false;
const panel = mountPanel(handleInput);
const keyElements = [...document.querySelectorAll("#panel .note")];
const local = (en, fr) => (lang === "en" ? en : fr);
function setTunes() {
  select.replaceChildren(...tunes.map((t, i) => new Option(t[lang], i)));
  select.value = song;
}
function updateHint() {
  status.textContent = listening
    ? local(
        "Playing the tune in a loop. Tap a note to take over.",
        "L’air joue en boucle. Touche une note pour reprendre la main.",
      )
    : modes[lang][mode];
}
function toggleLanguage() {
  lang = lang === "en" ? "fr" : "en";
  document.documentElement.lang = lang;
  setTunes();
  byId("song-label").firstChild.textContent = local("Tune ", "Morceau ");
  byId("guide").textContent = local("How to play", "Comment jouer");
  byId("guide-text").textContent = local(
    "Drag a knob up or down, or use the scroll wheel. SELECT changes the tune, SCL changes the play mode, KNOB1 adjusts the tempo, and PLAY/STOP loops the tune. GLO switches between English and French. Tap the instrument’s keys or use the letters printed on them.",
    "Fais glisser un bouton rotatif vers le haut ou le bas, ou utilise la molette. SELECT change de morceau, SCL change de mode, KNOB1 règle le tempo et PLAY/STOP joue l’air en boucle. GLO change la langue. Joue avec les touches de l’instrument ou les lettres indiquées.",
  );
  byId("source").textContent = local(
    "Firmware & source",
    "Firmware et sources",
  );
}
function transmit(data) {
  // AudioWorklet processes blocks. Give even a short tap a chance to sound.
  if (data.key >= 14) {
    const id = data.key;
    if (data.down) {
      if (releases.has(id)) {
        clearTimeout(releases.get(id));
        releases.delete(id);
        node.port.postMessage({ key: id, down: false });
      }
      noteDownAt.set(id, performance.now());
    } else {
      if (!noteDownAt.has(id)) return;
      const delay = Math.max(0, 45 - (performance.now() - noteDownAt.get(id)));
      noteDownAt.delete(id);
      releases.set(
        id,
        setTimeout(() => {
          releases.delete(id);
          if (node) node.port.postMessage({ key: id, down: false });
        }, delay),
      );
      return;
    }
  }
  node.port.postMessage(data);
  if (data.enc === 0 || (data.key === 8 && data.down)) {
    const steps = data.enc === 0 ? data.steps : 1;
    song = (song + (steps % tunes.length) + tunes.length) % tunes.length;
    select.value = song;
  }
  if (data.key === 3 && data.down) {
    mode = (mode + 1) % 4;
    updateHint();
  }
  if (data.key === 7 && data.down) {
    toggleLanguage();
    updateHint();
  }
}
function handleInput(_lane, data) {
  if (phase === "playing") {
    if (audio.state === "suspended" || audio.state === "interrupted")
      audio.resume().catch(console.error);
    transmit(data);
  } else {
    if (phase === "off" && data.down === false) return;
    pending.push(data);
    if (phase === "off") start();
  }
}
function draw(buffer) {
  const pixels = new Uint16Array(buffer);
  for (let i = 0; i < pixels.length; i++) {
    const p = pixels[i],
      j = i * 4;
    frame.data[j] = ((p >>> 11) * 255) / 31;
    frame.data[j + 1] = (((p >>> 5) & 63) * 255) / 63;
    frame.data[j + 2] = ((p & 31) * 255) / 31;
    frame.data[j + 3] = 255;
  }
  lcd.putImageData(frame, 0, 0);
}
function report({ data }) {
  if (data.error) {
    failed(data.error);
    return;
  }
  if (data.screen) {
    draw(data.screen);
    if (phase === "starting") {
      phase = "playing";
      startButton.hidden = true;
      select.disabled = false;
      updateHint();
      for (const input of pending.splice(0)) transmit(input);
    }
  }
  if (data.leds) {
    panel.showLeds(data.leds, data.low);
    let next = "";
    for (const key of keyElements) {
      const on = data.leds[Number(key.dataset.key)] >= 0.9;
      key.dataset.lit = String(on);
      if (on) next = key.dataset.note;
    }
    const nowListening = data.leds[12] >= 0.9;
    if (listening !== nowListening) {
      listening = nowListening;
      updateHint();
    }
    const noteText =
      next && !listening ? local("Next note ", "Note suivante ") + next : "";
    if (byId("next-note").textContent !== noteText)
      byId("next-note").textContent = noteText;
  }
}
function failed(error) {
  console.error(error);
  for (const timer of releases.values()) clearTimeout(timer);
  releases.clear();
  noteDownAt.clear();
  pending.length = 0;
  if (node) {
    node.port.onmessage = null;
    node.disconnect();
  }
  if (audio && audio.state !== "closed") audio.close().catch(() => {});
  audio = node = null;
  phase = "off";
  song = 0;
  mode = 2;
  listening = false;
  if (lang === "fr") toggleLanguage();
  panel.showLeds([]);
  for (const key of keyElements) key.dataset.lit = "false";
  lcd.clearRect(0, 0, 240, 240);
  setTunes();
  status.textContent =
    "Audio could not start. Tap to retry in a browser with Web Audio.";
  startButton.hidden = false;
  startButton.disabled = false;
  startButton.textContent = "↻ Try again";
  select.disabled = true;
}
async function start() {
  if (phase !== "off") return;
  phase = "starting";
  startButton.disabled = true;
  status.textContent = "Starting the FM-1…";
  try {
    audio = new AudioContext({ sampleRate: 44100 });
    const resume = audio.resume(); // Initiated during the first user gesture.
    const [, , bytes] = await Promise.all([
      resume,
      audio.audioWorklet.addModule(
        new URL("./fm1-worklet.js", import.meta.url),
      ),
      fetch(new URL("./mini-maestro.wasm", import.meta.url)).then((r) => {
        if (!r.ok) throw Error("Firmware download failed: " + r.status);
        return r.arrayBuffer();
      }),
    ]);
    node = new AudioWorkletNode(audio, "fm1", {
      numberOfInputs: 0,
      outputChannelCount: [2],
    });
    node.onprocessorerror = () => failed("Audio processor stopped");
    node.port.onmessage = report;
    node.connect(audio.destination);
    node.port.postMessage({ master: 760 });
    node.port.postMessage({ wasm: bytes }, [bytes]);
  } catch (error) {
    failed(error);
  }
}
startButton.onclick = start;
select.onchange = () => panel.turnSelect(Number(select.value) - song);
setTunes();
