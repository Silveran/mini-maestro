// Rebuild the static player with Node 22+ and the FM-1 Studio checkout documented in README.md.
const fs = require("node:fs");
const path = require("node:path");
const crypto = require("node:crypto");

const checkout = process.argv[2];
if (!checkout)
  throw Error("Usage: node tools/build-demo.cjs /path/to/fm1studiocom");
const root = path.resolve(__dirname, "..");
const src = path.resolve(checkout, "src");
const output = path.join(root, "docs/player");
const filesAtRevision = {
  "index.html": "2d5f5294800454f175707590c41dcaffbddfda1a",
  "fwsc/llvm.js": "83e63c8fc44fa4af094f0c72452c2ad3fcad92f4",
  "fwsc/llvm.wasm": "d13f777053bbe1cc1e37862dedc42271a3be7ad9",
  "fwsc/platform.json": "3e5b3f56adfcd611683fc6e8a6ad0c2bf71f46bc",
};

function readPinned(name) {
  const bytes = fs.readFileSync(path.join(src, name));
  const hash = crypto
    .createHash("sha1")
    .update("blob " + bytes.length + "\0")
    .update(bytes)
    .digest("hex");
  if (hash !== filesAtRevision[name])
    throw Error("Unexpected FM-1 Studio version of " + name);
  return bytes;
}

async function build() {
  const html = readPinned("index.html").toString();
  function block(id) {
    const tag = '<script type="text/plain" id="' + id + '">';
    const start = html.indexOf(tag);
    const end = html.indexOf("</script>", start);
    if (start < 0 || end < 0)
      throw Error("Missing FM-1 Studio component: " + id);
    return html.slice(start + tag.length, end).trimStart();
  }
  readPinned("fwsc/llvm.js");
  const compiler = require(path.join(src, "fwsc/llvm.js"));
  const platform = readPinned("fwsc/platform.json");
  const module = await WebAssembly.compile(readPinned("fwsc/llvm.wasm"));
  const files = Object.fromEntries(
    ["fm1.h", "fm1_runtime.c"].map((name) => [name, block(name)]),
  );
  const project = {};
  for (const name of fs.readdirSync(path.join(root, "fm1"))) {
    if (/\.(?:c|h|json)$/.test(name))
      project[name] = fs.readFileSync(path.join(root, "fm1", name), "utf8");
  }
  let binary;
  // Run the pinned simulator compiler worker with the same inputs as its browser host.
  const worker = new Function(
    "BASE",
    "FILES",
    "fetch",
    "importScripts",
    "createLLVM",
    "postMessage",
    "let onmessage;\n" + block("compiler-worker.js") + "\nreturn onmessage;",
  );
  const run = worker(
    "./",
    files,
    async (resource) => {
      if (resource !== "./platform.json")
        throw Error("Unknown compiler input " + resource);
      return new Response(platform);
    },
    () => {},
    (options) => compiler({ ...options, thisProgram: "llvm" }),
    (message) => {
      if (message.type === "log") process.stdout.write(message.text);
      if (message.type === "done") binary = message.wasm;
    },
  );
  await run({ data: { module } });
  await run({ data: { files: project } });
  if (!binary || !WebAssembly.validate(binary))
    throw Error("Simulator compilation failed");
  fs.mkdirSync(output, { recursive: true });
  fs.writeFileSync(path.join(output, "mini-maestro.wasm"), Buffer.from(binary));
  // Read the same two display titles and native tempo as the firmware's SONG table.
  const songs = Array.from(
    project["main.c"].matchAll(/^\s*SONG\(("[^"]+"),("[^"]+"),\w+,(\d+),/gm),
    ([, fr, en, tempo]) => ({
      en: JSON.parse(en).replace(/\n/g, " "),
      fr: JSON.parse(fr).replace(/\n/g, " "),
      bpm: Number(tempo),
    }),
  );
  if (!songs.length) throw Error("No tunes found in the firmware");
  fs.writeFileSync(
    path.join(output, "tunes.js"),
    "export default " + JSON.stringify(songs, null, 2) + ";\n",
  );
  const credit =
    "// FM-1 Studio by Tim Samshuijzen, Copyright 2026. SPDX-License-Identifier: GPL-3.0-only\n";
  fs.writeFileSync(
    path.join(output, "fm1-worklet.js"),
    credit + block("fm1-worklet.js"),
  );
}
build().catch((error) => {
  console.error(error);
  process.exitCode = 1;
});
