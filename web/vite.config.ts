import { defineConfig } from 'vite';

export default defineConfig({
  base: './',
  publicDir: 'generated/public',
  // The two films are also used by the README and release package.
  server: { fs: { allow: ['.', '../docs/media'] } },
});
