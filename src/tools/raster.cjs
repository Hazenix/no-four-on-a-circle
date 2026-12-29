// Optional raster exports. The authoritative graphics are SVG.
const sharp = require("sharp")
const path = require("node:path")
const dir = path.resolve(__dirname, "../../docs/figures")
async function exportPng() {
  for (const [name, width] of [["overview", 3120], ["social", 1600]]) {
    const image = await sharp(path.join(dir, name + ".svg"), {density: 144})
      .resize(width).png().toFile(path.join(dir, name + ".png"))
    if (image.width !== width || image.height !== (name === "social" ? 900 : 1126))
      throw Error("unexpected aspect ratio")
  }
}
exportPng().catch(error => {console.error(error); process.exitCode = 1})
