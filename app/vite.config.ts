import { defineConfig } from 'vitest/config';

// The server serves the build at /app/, and GitHub Pages at /<repo>/, so assets use relative paths.
export default defineConfig({
  base: './',
  build: { outDir: 'dist', target: 'es2022' },
  test: { environment: 'node', include: ['test/**/*.test.ts'] },
});
