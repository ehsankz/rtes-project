import {readFileSync, writeFileSync, mkdirSync, copyFileSync} from "node:fs";
import {fileURLToPath} from "node:url";
process.chdir(fileURLToPath(new URL('../', import.meta.url)));
const read = f => readFileSync(f, "utf8").replace(/\r/g, "");
const sources = ["sorter.h", "hw-5-main.c", "main.c", "sketch.ino"];
const sketch = "#include <Arduino.h>\n" + sources.map(read).join("\n")
  .replace(/#include "sorter.h"/g, "")
  .replace(/#ifdef __cplusplus\n.*?\n#endif/g, "");
mkdirSync("wokwi", {recursive: true});
writeFileSync("wokwi/sketch.ino", sketch);
copyFileSync("diagram.json", "wokwi/diagram.json");
