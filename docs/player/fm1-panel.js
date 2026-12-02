// FM-1 Studio front panel, Copyright 2026 Tim Samshuijzen, GPL-3.0-only. Adapted for Mini Maestro from 04ea4e57fdf708c5b25a0d41f879902d4e05c779.
export function mountPanel(sendInput) {
  let master = 760;
  function svg(parent, tag, attributes, content = "") {
    const element = document.createElementNS("http://www.w3.org/2000/svg", tag);
    for (const [name, value] of Object.entries(attributes))
      element.setAttribute(name, value);
    element.textContent = content;
    parent.append(element);
    return element;
  }

  // ---- FM-1 simulator: panel ----
  // The panel is an SVG picture. Positions and sizes are in its units: the FM-1 body is 1048 x 624.
  // They were measured from a picture of the device.

  const panel = document.getElementById("panel");

  // ---- Keys and buttons ----
  // Key ids as in fm1.h: 0 to 13 are buttons, 14 to 40 are the note keys (F3 to G5).

  const BUTTONS = 14; // FM1_KEY_NOTE0: the key id of note key 0
  const PLAY = 12; // FM1_BTN_PLAY
  const REC = 13; // FM1_BTN_REC
  const keyElements = []; // index: key id

  function setKey(id, down) {
    keyElements[id].classList.toggle("down", down);
    sendInput(id < BUTTONS ? "buttons" : "notes", { key: id, down });
  }

  // ---- LEDs ----
  // The worklet gives the light of each LED, as a part of the light of a fully lit LED, or -1 while it breathes
  // (ledLight in the fm1-worklet.js block). The LED ids are the key ids, and PLAY_RED for PLAY's red LED (PLAY's own
  // id is its green LED). The panel shows each light as the eye sees it: --b on the key (--r for PLAY's red LED).

  const PLAY_RED = 41; // FM1_LED_PLAY_RED
  const LEDS = 42; // FM1_NLED

  // What the eye sees of a light (a part of fully lit): its lightness, CIE L*, from 0 to 1.
  const seen = (light) =>
    light > 216 / 24389
      ? 1.16 * Math.cbrt(light) - 0.16
      : (light * 24389) / 2700;

  // The breath of felucca-bsp (boards/fm1/fm1_input.h): 1024 scan frames of 1.1 ms; a triangle, made smooth
  // (smoothstep) and squared, times the peak: 154/256 of lit, or 77/256 with "DIM LO". All LEDs breathe in step,
  // and a breath that starts when no LED breathes starts at its peak. The page sets --breath on the panel.
  const BREATH_MS = 1024 * 1.1;
  let breathStart = 0; // the time of the breath's peak (performance.now()), or 0 when no LED breathes
  let breathLow = 0; // 1: "DIM LO"

  function breathLight(ms) {
    let x = Math.floor(((ms / BREATH_MS + 0.5) % 1) * 512); // 0..511, from the peak
    x = x & 256 ? 511 - x : x; // a triangle, 0..255
    x = (x * x * (768 - 2 * x)) / 65536 / 255; // smoothstep, 0..1
    return (x * x * (breathLow ? 77 : 154)) / 256;
  }

  function breathe(now) {
    if (!breathStart) return;
    panel.style.setProperty(
      "--breath",
      seen(breathLight(now - breathStart)).toFixed(3),
    );
    requestAnimationFrame(breathe);
  }

  function showLeds(leds = [], low = 0) {
    let breathing = false;
    for (let id = 0; id < LEDS; id++) {
      const light = leds[id] ?? 0;
      breathing ||= light < 0;
      keyElements[id === PLAY_RED ? PLAY : id].style.setProperty(
        id === PLAY_RED ? "--r" : "--b",
        light < 0 ? "var(--breath)" : seen(light).toFixed(3),
      );
    }
    breathLow = low;
    if (breathing && !breathStart) {
      breathStart = performance.now();
      breathe(breathStart);
    } else if (!breathing) breathStart = 0;
  }

  // Adds a key or button with its centre at (x, y). Returns its SVG group, for the parts on top of it.
  function addKey(id, className, x, y, width, height, radius) {
    const key = svg(panel, "g", { class: "key " + className });
    svg(key, "rect", {
      class: "cap",
      x: x - width / 2,
      y: y - height / 2,
      width,
      height,
      rx: radius,
    });
    key.onpointerdown = (event) => {
      key.setPointerCapture(event.pointerId);
      setKey(id, true);
    };
    key.onpointerup = key.onpointercancel = () => setKey(id, false);
    const note = 53 + id - BUTTONS;
    const name =
      ["C", "C♯", "D", "D♯", "E", "F", "F♯", "G", "G♯", "A", "A♯", "B"][
        note % 12
      ] +
      (Math.floor(note / 12) - 1);
    key.dataset.key = id;
    key.setAttribute("role", "button");
    key.setAttribute("tabindex", "0");
    if (id >= BUTTONS) {
      key.dataset.note = name;
      key.setAttribute("aria-label", name);
    }
    key.onkeydown = (event) => {
      if (!["Enter", " "].includes(event.key)) return;
      event.preventDefault();
      if (!event.repeat) setKey(id, true);
    };
    key.onkeyup = (event) => {
      if (["Enter", " "].includes(event.key)) {
        event.preventDefault();
        setKey(id, false);
      }
    };
    key.onblur = () => {
      if (key.classList.contains("down")) setKey(id, false);
    };
    key.onlostpointercapture = () => {
      if (key.classList.contains("down")) setKey(id, false);
    };
    keyElements[id] = key;
    return key;
  }

  // `label` can have two lines. They get a rule between them, as PLAY and STOP have on the device.
  // The LED of a button lights its text (the styles of .key): REC's in red (.btn.rec), and PLAY's two LEDs light
  // PLAY and STOP (.btn.play).
  function addButton(id, label, x, y, width, height) {
    const key = addKey(
      id,
      id === PLAY ? "btn play" : id === REC ? "btn rec" : "btn",
      x,
      y,
      width,
      height,
      8,
    );
    key.setAttribute("aria-label", label.replace("\n", " / "));
    const lines = label.split("\n");
    lines.forEach((line, i) =>
      svg(
        key,
        "text",
        { x, y: y + 5 + (2 * i + 1 - lines.length) * 8.5 },
        line,
      ),
    );
    if (lines.length === 2)
      svg(key, "line", {
        class: "rule",
        x1: x - 17,
        x2: x + 17,
        y1: y + 0.5,
        y2: y + 0.5,
      });
  }

  addButton(0, "OCT-", 100, 296, 62, 32);
  addButton(1, "OCT+", 181, 296, 62, 32);
  [
    "FX",
    "SCL",
    "ENV",
    "LFO",
    "EDIT",
    "GLO",
    "HOME",
    "SAVE",
    "ARP",
    "SEQ",
    "PLAY\nSTOP",
    "REC",
  ].forEach((label, i) =>
    addButton(
      2 + i,
      label,
      605 + (i % 6) * 65.6,
      215 + Math.floor(i / 6) * 65,
      56,
      54,
    ),
  );

  // Note keys: the white keys in the lower row, the black keys between them in the upper row.
  // Each key has a light bar. The device has a dot where two white keys have no black key between them.
  const FIRST_NOTE = 53; // MIDI number of F3
  const KEY_PITCH = 59.47; // distance between the centres of two white keys
  const UPPER_LABELS = [
    "OP1",
    "OP2",
    "OP3",
    "OP4",
    "OP5",
    "OP6",
    "PIT",
    "GLO",
    "MONO",
    "POLY",
  ]; // as printed
  for (
    let note = 0, whites = 0, blacks = 0, afterWhite = false;
    note < 27;
    note++
  ) {
    const black = [1, 3, 6, 8, 10].includes((FIRST_NOTE + note) % 12);
    const x = 78 + (black ? whites - 0.5 : whites) * KEY_PITCH;
    if (black) {
      const key = addKey(BUTTONS + note, "note", x, 419.5, 54, 93, 27);
      const label = UPPER_LABELS[blacks++];
      svg(key, "rect", {
        class: "led",
        x: x - 2.5,
        y: label ? 397 : 393,
        width: 5,
        height: label ? 28 : 54,
        rx: 2.5,
      });
      if (label) svg(key, "text", { x, y: 444 }, label);
    } else {
      if (afterWhite)
        svg(panel, "circle", {
          class: "dot",
          cx: x - KEY_PITCH / 2,
          cy: 472.5,
          r: 2.5,
        });
      const key = addKey(BUTTONS + note, "note", x, 526.5, 50, 97, 25);
      svg(key, "rect", {
        class: "led",
        x: x - 2.5,
        y: 498,
        width: 5,
        height: 54,
        rx: 2.5,
      });
      whites++;
    }
    afterWhite = !black;
  }

  // Computer keyboard: Z and X are OCT- and OCT+. A to ' are the white keys C4 to F5, and the row
  // above has the black keys: these 18 keys are the notes C4 to F5 in sequence.
  const COMPUTER_KEYS = { KeyZ: 0, KeyX: 1 }; // event.code -> key id
  [
    "KeyA",
    "KeyW",
    "KeyS",
    "KeyE",
    "KeyD",
    "KeyF",
    "KeyT",
    "KeyG",
    "KeyY",
    "KeyH",
    "KeyU",
    "KeyJ",
    "KeyK",
    "KeyO",
    "KeyL",
    "KeyP",
    "Semicolon",
    "Quote",
  ].forEach((code, i) => {
    COMPUTER_KEYS[code] = BUTTONS + 60 - FIRST_NOTE + i;
  }); // 60: MIDI number of C4

  // Each key that a computer key plays shows the name of that key at the bottom of its cap: on a note key in the
  // middle, on a button (its legend fills the middle) at the right.
  const KEY_NAMES = { Semicolon: ";", Quote: "'" }; // the others: "KeyA" -> "A"
  for (const [code, id] of Object.entries(COMPUTER_KEYS)) {
    const cap = keyElements[id].querySelector(".cap");
    const [x, y, width, height] = ["x", "y", "width", "height"].map(
      (name) => +cap.getAttribute(name),
    );
    const at =
      id < BUTTONS
        ? { x: x + width - 8, y: y + height - 4 }
        : { x: x + width / 2, y: y + height - 5 };
    svg(
      keyElements[id],
      "text",
      { class: "shortcut", ...at },
      KEY_NAMES[code] ?? code.slice(3),
    );
  }

  const heldCodes = new Set(); // the computer keys that hold a panel key down

  function releaseComputerKey(code) {
    if (heldCodes.delete(code)) setKey(COMPUTER_KEYS[code], false);
  }

  document.addEventListener("keydown", (event) => {
    if (heldCodes.has(event.code)) {
      event.preventDefault();
      return;
    } // the key repeats
    // The keys do not play while the cursor is in a text field, or while a dialog (ABOUT, VIBE, INSTALL, DOWNLOAD, ASK) is open.
    const typing = ["TEXTAREA", "SELECT", "INPUT"].includes(
      event.target.tagName,
    );
    if (
      !(event.code in COMPUTER_KEYS) ||
      typing ||
      event.repeat ||
      event.ctrlKey ||
      event.metaKey ||
      event.altKey
    )
      return;
    event.preventDefault();
    heldCodes.add(event.code);
    setKey(COMPUTER_KEYS[event.code], true);
  });
  // A release always counts, also when the cursor is in the editor by then. A page that loses the
  // keyboard gets no release, so it releases all keys.
  document.addEventListener("keyup", (event) => releaseComputerKey(event.code));
  window.addEventListener("blur", () =>
    [...heldCodes].forEach(releaseComputerKey),
  );

  // ---- Knobs ----

  const DRAG_PIXELS = 8; // drag distance for one step
  const POT_STEP = 32; // change of the MASTER position for one step

  // Adds a knob with its centre at (x, y). One step is one wheel click or DRAG_PIXELS of drag.
  // `turn(steps)` moves the knob and returns the new angle of its mark, in degrees.
  function addKnob(className, label, x, y, turn) {
    svg(panel, "text", { class: "label", x, y: y - 42 }, label);
    const knob = svg(panel, "g", {
      class: "knob " + className,
      transform: `translate(${x} ${y})`,
    });
    svg(knob, "circle", { class: "ring", r: 26 });
    svg(knob, "circle", { class: "cap", r: 21 });
    const mark = svg(knob, "line", { class: "mark", y1: -18, y2: -9 });
    const move = (steps) =>
      mark.setAttribute("transform", `rotate(${turn(steps)})`);
    knob.setAttribute("tabindex", "0");
    knob.setAttribute("role", "group");
    knob.setAttribute("aria-label", label);
    knob.onkeydown = (event) => {
      if (
        !["ArrowUp", "ArrowDown", "ArrowLeft", "ArrowRight"].includes(event.key)
      )
        return;
      event.preventDefault();
      move(["ArrowUp", "ArrowRight"].includes(event.key) ? 1 : -1);
    };
    move(0);

    knob.addEventListener(
      "wheel",
      (event) => {
        event.preventDefault();
        move(event.deltaY < 0 ? 1 : -1);
      },
      { passive: false },
    );
    let dragY = null; // pointer position at the last step, while a drag is active
    knob.onpointerdown = (event) => {
      knob.setPointerCapture(event.pointerId);
      dragY = event.clientY;
    };
    knob.onpointermove = (event) => {
      if (dragY === null) return;
      const steps = Math.trunc((dragY - event.clientY) / DRAG_PIXELS);
      if (steps) {
        dragY -= steps * DRAG_PIXELS;
        move(steps);
      }
    };
    knob.onpointerup = knob.onpointercancel = () => {
      dragY = null;
    };
    return move;
  }

  // An encoder turns without end. Encoder ids as in fm1.h.
  function addEncoder(id, label, x, y) {
    let clicks = 0; // since the page loaded, for the picture only
    return addKnob("encoder", label, x, y, (steps) => {
      clicks += steps;
      if (steps) sendInput("enc", { enc: id, steps });
      return clicks * 18;
    });
  }

  // The MASTER pot turns 270 degrees.
  addKnob("pot", "MASTER", 84, 99, (steps) => {
    master = Math.min(1023, Math.max(0, master + steps * POT_STEP));
    if (steps) sendInput("master", { master });
    return (master / 1023) * 270 - 135;
  });
  const turnSelect = addEncoder(0, "SELECT", 196, 99);
  addEncoder(6, "PRESETS", 84, 209);
  addEncoder(1, "ALGORITHM", 196, 209);
  ["KNOB1", "KNOB2", "KNOB3", "KNOB4"].forEach((label, i) =>
    addEncoder(2 + i, label, 591 + i * 117.3, 99),
  );

  return { showLeds, turnSelect };
}
