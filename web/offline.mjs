// A self-contained preview for file://. Keep the public site's streaming media
// and small, cacheable WASM separate in the normal Vite build.
import { mkdirSync, readFileSync, writeFileSync } from 'node:fs';
import { build } from 'vite';

const { output } = await build({build: {
  write: false, assetsInlineLimit: 32 * 1024 * 1024, modulePreload: false, cssCodeSplit: false,
}});
function asset(name) {
  const file = output.find(entry => entry.fileName === name);
  return file?.code ?? file?.source ?? readFileSync('generated/public/' + name);
}
function inline(mime, name) {
  return 'data:' + mime + ';base64,' + Buffer.from(asset(name)).toString('base64');
}
const html = asset('index.html')
  .replace(/<link rel="stylesheet" [^>]*href="\.\/([^"]+)"[^>]*>/, (_, file) =>
    '<style>' + asset(file) + '</style>')
  .replace(/href="\.\/([^"]+\.svg)"/, (_, file) => 'href="' + inline('image/svg+xml', file) + '"')
  .replace(/src="\.\/([^"]+\.png)"/g, (_, file) => 'src="' + inline('image/png', file) + '"')
  .replace('href="./font-license.txt"', 'download="font-license.txt" href="' + inline('text/plain', 'font-license.txt') + '"')
  .replace(/<script type="module" [^>]*src="\.\/([^"]+)"[^>]*><\/script>/, (_, file) =>
    '<script type="module">' + asset(file).replaceAll('</script', '<\\/script') + '</script>');
if (/\b(?:src|href)="\.\//.test(html) || !html.includes('data:application/wasm') ||
    html.match(/data:video\/mp4/g)?.length !== 3) throw Error('Incomplete offline preview');
mkdirSync('../out', {recursive: true});
writeFileSync('../out/CAEL-offline.html', html);
