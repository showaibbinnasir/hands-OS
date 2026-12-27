// Builds the website into dist/. Only the parts of the install library for the ESP32-P4 are kept.
import { build } from 'esbuild'; import fs from 'fs'
fs.rmSync('dist', { recursive: true, force: true }); fs.cpSync('public', 'dist', { recursive: true })
const others = { name: 'only-p4', setup(b) { b.onResolve({ filter: /esp-flasher-stub\/.+\.json$/ }, a => a.path.includes('esp32p4') ? undefined : { path: a.path, namespace: 'none' }); b.onLoad({ filter: /.*/, namespace: 'none' }, () => ({ contents: 'throw Error("not for this board")', loader: 'js' })) } }
await build({ entryPoints: { app: 'src/app.js' }, bundle: true, minify: true, format: 'esm', splitting: true, outdir: 'dist/js', target: 'es2022', plugins: [others], loader: { '.json': 'json' }, legalComments: 'linked', logLevel: 'warning' })
for (const f of fs.readdirSync('dist/js')) console.log(f, fs.statSync('dist/js/' + f).size)
