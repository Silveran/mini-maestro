// FM-1 Studio by Tim Samshuijzen, Copyright 2026. SPDX-License-Identifier: GPL-3.0-only
// Runs a compiled FM-1 program on the browser's audio thread.
//
// A program has one of two interfaces:
//   fm1.h   setup(), audio() and loop(), with the fm1_sim_ functions of fm1_runtime.c
//   web_    the functions of the browser emulators of Felucca and the firmware made from it
//           (web_boot, web_render, web_keys, ...). Such a program has its own FM-1 inside, with its
//           own clock: web_render(n) runs it until it has n frames of sound.
//
// Messages from the page:  { wasm, web }  start a program (null: stop). `web` is that part of
//                              fm1project.json, for a program with the web_ interface
//                          { key, down }  a key or button changed (0 to 40, as in fm1.h)
//                          { enc, steps } an encoder turned
//                          { master }  the position of the MASTER pot, 0 to 1023
//                          { battery }  the battery level, 0 to 4 (fm1.h interface only, see fm1.h)
//                          { midi }  a MIDI message as a 32-bit packet (see fm1.h)
// Messages to the page:    { reset }, { screen }, { error },
//                          { leds, low }  the light of each LED (see ledLight), and 1 for the darker
//                              levels ("DIM LO", which also make the breath darker)
//                          { midiOut }  the MIDI messages that the program sent (fm1.h interface only), as
//                              32-bit packets (see fm1.h)
//                          { peak, blocks, memory }  each 32 render quanta: the peak level, the
//                              count of audio blocks, and the size of the program's memory in bytes

const BLOCK = 256;            // frames in each audio() call, as in fm1.h
const SCALE = 1 / 8388608;    // signed 24-bit (Q23) sample to float
const REPORT_QUANTA = 32;     // report the level each 32 render quanta (about 93 ms)
const SCREEN_BLOCKS = 6;      // send the screen at most each 6 blocks (about 29 times a second)
const SCREEN_PIXELS = 240 * 240;
const KEYS = 41;
const BUTTONS = 14;           // key ids 0 to 13 are the buttons, the others are the note keys
const PLAY = 12;              // FM1_BTN_PLAY: the id of PLAY, and of its green LED
const LEDS = 42;              // FM1_NLED: the LED ids are the key ids, and 41 for PLAY's red LED
const PLAY_RED = 41;          // FM1_LED_PLAY_RED
const WEB_GREEN = 14;         // web_ interface: the bit of PLAY's green LED in web_lit_buttons(), as Felucca has it
const WEB_HOLD_MS = 24;       // web_ interface: a key or button change stays this long, in the time of
                              // the program, before the next one. A shorter press is not seen by the firmware.
const STORE_BYTES = 16 * 4 + 16 * 3840;  // the store of fm1_runtime.c: FM1_STORE_SLOTS lengths, then the slots

// The light of an LED, as a part of the light of a fully lit LED (the time that it is on), as felucca-bsp's
// scan makes it (boards/fm1/fm1_input.h): the glow is a pulse of 3.2 us in each frame, where a lit LED is on
// for about 95 us (1.6 us with "DIM LO"), and the mid level is lit 1 frame in 8 (in 12 with "DIM LO").
// BREATH: the LED breathes, and the page shows the breath. `low` is 1 for "DIM LO".
const GLOW = [3.2 / 95, 1.6 / 95];
const MID = [1 / 8, 1 / 12];
const BREATH = -1;
function ledLight(lit, dim, mid, breath, low) {
  if (lit) return 1;
  if (breath && !dim) return BREATH;  // felucca-bsp: an LED that is lit, or in the glow, does not breathe
  return (mid ? MID[low] : 0) + (dim ? GLOW[low] : 0);
}
// fm1.h: the levels FM1_LED_OFF, _GLOW, _MID (over the glow), _ON and _BREATH.
const LEVEL_LIGHT = [[0, 0, 0, 0], [0, 1, 0, 0], [0, 1, 1, 0], [1, 0, 0, 0], [0, 0, 0, 1]];

class Fm1Processor extends AudioWorkletProcessor {
  constructor() {
    super();
    this.program = null; // exports of the running program
    this.web = null;     // for a program with the web_ interface: the "web" part of fm1project.json
    this.queue = [];     // web_ interface: the key and button changes that wait, each [function name, bits]
    this.nextChange = 0; // web_ interface: the time of the program when the next change can go in
    this.draws = -1;     // web_ interface: the count of screen draws when the screen was sent
    this.samples = null; // the current audio block
    this.pos = BLOCK;    // read position in the current block
    this.blocks = 0;     // audio blocks since the screen was sent
    this.leds = new Float32Array(LEDS); // the light of each LED (ledLight), as the page has it
    this.low = 0;        // 1: the darker levels ("DIM LO"), as the page has it
    this.master = 0;     // position of the MASTER pot: kept here, because it stays when a program starts
    this.battery = 3;    // the battery level (FM1_BATTERY_FULL): kept here for the same reason
    this.keys = new Uint8Array(KEYS); // 1 for each key that is down: kept here for the same reason
    this.store = null;   // fm1.h interface: the bytes of the store, kept while the page is open, as an FM-1 keeps
                         // its flash (also for the next program)
    this.peak = 0;       // these three are for the report to the page
    this.count = 0;
    this.quanta = 0;
    this.port.onmessage = ({ data }) => {
      if ('wasm' in data) { this.load(data.wasm, data.web); return; }
      if ('master' in data) this.master = data.master;
      if ('battery' in data) this.battery = data.battery;
      if ('key' in data) this.keys[data.key] = data.down ? 1 : 0;
      const program = this.program;
      if (!program) return;
      if (this.web) { this.webInput(program, data); return; }
      if ('key' in data) program.fm1_sim_key(data.key, data.down);
      else if ('enc' in data) program.fm1_sim_enc(data.enc, data.steps);
      else if ('master' in data) program.fm1_sim_master(data.master);
      else if ('battery' in data) program.fm1_sim_battery(data.battery);
      else if ('midi' in data) program.fm1_sim_midi(data.midi);
    };
  }

  // Starts a new program. Without `wasm`, stops the current one.
  load(wasm, web) {
    this.program = null;
    this.web = null;
    this.pos = BLOCK;
    this.blocks = SCREEN_BLOCKS;
    this.leds.fill(0);
    this.low = 0;
    this.port.postMessage({ reset: true });
    if (!wasm) return;
    try {
      const module = new WebAssembly.Module(wasm);
      // The C library can import system calls. An FM-1 has none, so each one fails.
      const imports = {};
      for (const { module: from, name, kind } of WebAssembly.Module.imports(module)) {
        if (kind === 'function') (imports[from] ||= {})[name] = () => 52; // ENOSYS
      }
      const program = new WebAssembly.Instance(module, imports).exports;
      (program.__wasm_call_ctors || program._initialize)(); // _initialize: a module that another compiler made
      if (program.web_render) {
        this.web = web || {};
        this.queue = [];
        this.nextChange = 0;
        this.draws = -1;
        if (program.web_nor_erase) program.web_nor_erase(); // an empty flash is all 0xFF
        program.web_master(this.master);
        program.web_boot();
        if (this.keys.some(Boolean)) { this.webKeys(true); this.webKeys(false); }
      } else {
        program.fm1_sim_master(this.master);
        program.fm1_sim_battery(this.battery);
        this.keys.forEach((down, id) => { if (down) program.fm1_sim_key(id, 1); });
        if (this.store) new Uint8Array(program.memory.buffer, program.fm1_sim_store(), STORE_BYTES).set(this.store);
        program.setup();
        // Show the screen and the LEDs now. A browser blocks the audio until a click or key press:
        // until then process() does not run, but this function does. Thus loop() runs one time
        // here, because a program can draw its screen there.
        program.loop();
        this.report(program);
      }
      this.program = program;
    } catch (error) {
      this.port.postMessage({ error: String(error) });
    }
  }

  // ---- The web_ interface ----

  // The number that the program has for button `id` of fm1.h. `list` is "buttons" or "encoders".
  webId(list, id) { return this.web[list]?.[id] ?? id; }

  // Puts the buttons, or the note keys, that are down now in the queue: one bit for each.
  webKeys(buttons) {
    let bits = 0;
    if (buttons) for (let id = 0; id < BUTTONS; id++) bits |= this.keys[id] << this.webId('buttons', id);
    else for (let id = BUTTONS; id < KEYS; id++) bits |= this.keys[id] << (id - BUTTONS);
    this.queue.push([buttons ? 'web_buttons' : 'web_keys', bits]);
  }

  webInput(program, data) {
    if ('key' in data) this.webKeys(data.key < BUTTONS);
    else if ('enc' in data) program.web_enc(this.webId('encoders', data.enc), data.steps);
    else if ('master' in data) program.web_master(data.master);
    else if ('midi' in data) program.web_midi((data.midi >> 8) & 0xFF, (data.midi >> 16) & 0xFF, data.midi >>> 24);
  }

  // One render quantum of `left.length` frames.
  webProcess(program, left, right) {
    const now = program.web_now_ms();
    if (this.queue.length && now - this.nextChange >= 0) {
      const [name, bits] = this.queue.shift();
      program[name](bits);
      this.nextChange = now + WEB_HOLD_MS;
    }
    const frames = left.length;
    program.web_render(frames);
    const memory = program.memory.buffer;
    left.set(new Float32Array(memory, program.web_out_l(), frames));
    right.set(new Float32Array(memory, program.web_out_r(), frames));
    for (let i = 0; i < frames; i++) this.peak = Math.max(this.peak, Math.abs(left[i]), Math.abs(right[i]));
    this.count += frames / BLOCK;
    this.blocks += frames / BLOCK;
    if (this.blocks < SCREEN_BLOCKS) return;
    this.blocks = 0;
    const draws = program.web_screen_draws();
    if (draws !== this.draws) {
      this.draws = draws;
      const screen = new Uint16Array(memory, program.web_screen(), SCREEN_PIXELS).slice();
      // Felucca keeps the two bytes of a pixel in the sequence that the display gets them.
      if (this.web.screen === 'swapped') for (let i = 0; i < SCREEN_PIXELS; i++) screen[i] = screen[i] >> 8 | screen[i] << 8;
      this.port.postMessage({ screen: screen.buffer }, [screen.buffer]);
    }
    this.webLeds(program, memory);
  }

  // The LEDs of a program with the web_ interface, as Felucca's emulator gives them: one bit for each LED that
  // is lit (bit WEB_GREEN: PLAY's green LED; PLAY's own bit is its red one), and, from the firmwares that
  // have them, those in the glow, those that breathe, the keys at the mid level, "DIM LO", and the light of
  // each LED while the firmware's power-on sweep or idle animation runs.
  webLeds(program, memory) {
    const get = (name) => (program[name] ? program[name]() : 0);
    const lit = (program.web_leds_buttons || program.web_lit_buttons)(), litKeys = (program.web_leds_keys || program.web_lit_keys)();
    const dim = get('web_dim_buttons'), dimKeys = get('web_dim_keys');
    const breath = get('web_breath_buttons'), breathKeys = get('web_breath_keys'), midKeys = get('web_mid_keys');
    const low = get('web_dim_level') === 1 ? 1 : 0;
    const anim = get('web_anim_levels');  // 0 when no animation runs
    const levels = anim ? new Uint8Array(memory, anim, KEYS) : null;  // 0..64 of 64 of lit, 0x80: the glow under it
    const leds = new Float32Array(LEDS);
    for (let id = 0; id < LEDS; id++) {
      if (id >= BUTTONS && id < KEYS) {
        const k = id - BUTTONS;
        leds[id] = levels ? Math.min(1, (levels[id] & 0x7F) / 64 + (levels[id] & 0x80 ? GLOW[low] : 0))
          : ledLight(litKeys >> k & 1, dimKeys >> k & 1, midKeys >> k & 1, breathKeys >> k & 1, low);
        continue;
      }
      const bit = id === PLAY ? WEB_GREEN : this.webId('buttons', id === PLAY_RED ? PLAY : id);
      leds[id] = levels && id !== PLAY ? Math.min(1, (levels[bit] & 0x7F) / 64 + (levels[bit] & 0x80 ? GLOW[low] : 0))
        : ledLight(lit >> bit & 1, dim >> bit & 1, 0, breath >> bit & 1, low);
    }
    this.showLeds(leds, low);
  }

  // Sends the light of each LED to the page when it changed.
  showLeds(leds, low) {
    if (low === this.low && leds.every((light, id) => light === this.leds[id])) return;
    this.leds.set(leds);
    this.low = low;
    this.port.postMessage({ leds: this.leds.slice(), low });
  }

  // ---- The fm1.h interface ----

  // Sends the screen and the LEDs to the page when the program changed them, and the MIDI messages that it sent,
  // and keeps the store after a save (in setup() or loop(): this runs after them).
  report(program) {
    const memory = program.memory.buffer;
    if (program.fm1_sim_store_saved()) this.store = new Uint8Array(memory, program.fm1_sim_store(), STORE_BYTES).slice();
    const midiOut = [];
    for (let packet; (packet = program.fm1_sim_midi_out()) !== 0;) midiOut.push(packet >>> 0);
    if (midiOut.length) this.port.postMessage({ midiOut });
    if (++this.blocks >= SCREEN_BLOCKS && program.fm1_sim_screen_changed()) {
      this.blocks = 0;
      const screen = new Uint16Array(memory, program.fm1_sim_screen(), SCREEN_PIXELS).slice();
      this.port.postMessage({ screen: screen.buffer }, [screen.buffer]);
    }
    const levels = new Uint8Array(memory, program.fm1_sim_leds(), LEDS), low = program.fm1_sim_led_low() ? 1 : 0;
    this.showLeds(Float32Array.from(levels, (level) => ledLight(...LEVEL_LIGHT[level], low)), low);
  }

  process(inputs, outputs) {
    const [left, right] = outputs[0];
    const program = this.program;
    if (program) {
      try {
        if (this.web) this.webProcess(program, left, right);
        else for (let i = 0; i < left.length; i++) {
          if (this.pos === BLOCK) {
            program.loop();
            this.report(program);
            const address = program.fm1_sim_audio();
            this.samples = new Int32Array(program.memory.buffer, address, BLOCK * 2);
            this.pos = 0;
            this.count++;
          }
          left[i] = this.samples[2 * this.pos] * SCALE;
          right[i] = this.samples[2 * this.pos + 1] * SCALE;
          this.peak = Math.max(this.peak, Math.abs(left[i]), Math.abs(right[i]));
          this.pos++;
        }
      } catch (error) {
        this.program = null;
        this.port.postMessage({ error: String(error) });
      }
    }
    if (++this.quanta === REPORT_QUANTA) {
      const memory = this.program ? this.program.memory.buffer.byteLength : 0;
      this.port.postMessage({ peak: this.peak, blocks: this.count, memory });
      this.peak = 0;
      this.count = 0;
      this.quanta = 0;
    }
    return true;
  }
}

registerProcessor('fm1', Fm1Processor);
