import { readFile } from 'node:fs/promises';
import ts from 'typescript';

// These modules have type-only imports, so the same source can be exercised
// under Node without making a test-only browser bundle.
export async function importSource(path) {
  const source = await readFile(new URL('../src/' + path, import.meta.url), 'utf8');
  const { outputText, diagnostics } = ts.transpileModule(source, {
    fileName: path,
    reportDiagnostics: true,
    compilerOptions: {
      target: ts.ScriptTarget.ES2022,
      module: ts.ModuleKind.ESNext,
      isolatedModules: true,
    },
  });
  if (diagnostics.length > 0) {
    throw new Error(ts.flattenDiagnosticMessageText(diagnostics[0].messageText, '\n'));
  }
  return import('data:text/javascript;base64,' + Buffer.from(outputText).toString('base64'));
}
