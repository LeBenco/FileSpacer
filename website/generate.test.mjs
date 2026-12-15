import test from 'node:test';
import assert from 'node:assert/strict';
import fs from 'node:fs/promises';
import os from 'node:os';
import path from 'node:path';
import {fileURLToPath} from 'node:url';
import {createHash} from 'node:crypto';
import {generate as generateSite} from './generate.mjs';
import {cachedFlags, downloadFlags} from './flags.mjs';
import lunr from 'lunr';

const repository = path.dirname(path.dirname(fileURLToPath(import.meta.url)));
const documentFiles = ['index.html', 'user-guide.html', 'changelog.html', 'third-party-notices.html'];
const flagSvg = '<?xml version="1.0"?>\n<!-- Original artwork -->\n<!DOCTYPE svg PUBLIC "-//W3C//DTD SVG 1.1//EN" "http://www.w3.org/Graphics/SVG/1.1/DTD/svg11.dtd">\n<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 50 30"><path d="M0 0h50v30H0z"/></svg>';
async function flagRequest(value) {
  const url = new URL(value);
  if (url.hostname === 'query.wikidata.org') {
    const codes = [...url.searchParams.get('query').matchAll(/"([A-Z]{2})"/g)].map(match => match[1]);
    return Response.json({results: {bindings: codes.map(code => ({code: {value: code},
      flag: {value: `http://commons.wikimedia.org/wiki/Special:FilePath/Flag_of_${code}.svg`}}))}});
  }
  if (url.hostname === 'commons.wikimedia.org') {
    return Response.json({query: {pages: Object.fromEntries(url.searchParams.get('titles').split('|').map((title, index) => [index, {
      title, imageinfo: [{url: `https://upload.wikimedia.org/wikipedia/commons/${title.slice(5).replaceAll(' ', '_')}`,
        extmetadata: {LicenseShortName: {value: 'Public domain'}, AttributionRequired: {value: 'false'}}}],
    }]))}});
  }
  assert.equal(url.hostname, 'upload.wikimedia.org');
  return new Response(flagSvg);
}
const generate = (root, output, options) => generateSite(root, output, {
  flagRequest, ...options,
});
// Content and anchor invariants apply across the four generated documents.
async function readDocuments(directory) {
  return (await Promise.all(documentFiles.map(file => fs.readFile(path.join(directory, file), 'utf8')))).join('\n');
}
async function fixture(t) {
  const root = await fs.mkdtemp(path.join(os.tmpdir(), 'filespacer-site-fixture-'));
  t.after(() => {
    assert.equal(path.dirname(root), os.tmpdir());
    return fs.rm(root, {recursive: true, force: true});
  });
  for (const source of ['README.md', 'docs/user-guide.md', 'docs/privacy-policy.md', 'CHANGELOG.md', 'THIRD_PARTY_NOTICES.md', 'src/res/FileSpacer.svg']) {
    await fs.mkdir(path.dirname(path.join(root, source)), {recursive: true});
    const actual = source.startsWith('docs/') ? source.replace('docs/', 'docs/en/') : source;
    let content = await fs.readFile(path.join(repository, actual));
    if (source.endsWith('.md')) content = Buffer.from(content.toString('utf8').replaceAll('docs/en/tests/', 'tests/').replaceAll('docs/en/website/', 'website/').replaceAll('docs/en/', 'docs/'));
    // The flat fixture moves the guide up one directory, closer to examples/.
    if (source === 'docs/user-guide.md') content = content.toString('utf8').replaceAll('../../examples/', '../examples/');
    await fs.writeFile(path.join(root, source), content);
  }
  await fs.cp(path.join(repository, 'docs/en/images'), path.join(root, 'docs/images'), {recursive: true});
  await fs.copyFile(path.join(repository, 'docs/fr/images/spatial-windows.png'), path.join(root, 'docs/images/spatial-windows-fr.png'));
  return root;
}
test('real documents keep guide nesting, local anchors, images and GitHub references', async t => {
  const output = await fs.mkdtemp(path.join(os.tmpdir(), 'filespacer-site-'));
  t.after(() => {
    assert.equal(path.dirname(output), os.tmpdir());
    return fs.rm(output, {recursive: true, force: true});
  });
  const result = await generate(repository, output, {onWarning: () => {}});
  assert.equal(result.documents, 4);
  const overview = await fs.readFile(path.join(output, 'index.html'), 'utf8');
  const guide = await fs.readFile(path.join(output, 'user-guide.html'), 'utf8');
  assert.doesNotMatch(overview, /data-source="docs\/user-guide.md"/);
  assert.doesNotMatch(guide, /data-source="README.md"/);
  assert.match(overview, /<h1 id="overview">[^]*?FileSpacer — Spatial file manager for Windows<\/h1>/);
  assert.match(guide, /<h1 id="user-guide">/);
  const html = await readDocuments(path.join(output));
  const nav = await fs.readFile(path.join(output, '_includes/sections/user-guide.html'), 'utf8');
  assert.match(html, /href="user-guide.html#user-guide--moving-and-resizing"/);
  assert.match(html, /href="user-guide.html#user-guide--everything"/);
  assert.match(html, /href="user-guide.html#user-guide--nilesoft-shell"/);
  assert.match(html, /https:\/\/github\.com\/LeBenco\/FileSpacer\/blob\/main\/docs\/en\/build\.md/);
  assert.match(html, /https:\/\/github\.com\/LeBenco\/FileSpacer\/blob\/main\/docs\/en\/tests\/regression\/README\.md/);
  assert.doesNotMatch(html, /data-source="(?:docs\/(?:build|native-shell-view)|tests\/)/);
  assert.match(nav, /href="#user-guide--integration"/);
  assert.doesNotMatch(nav, /href="#(?:user-guide--(?:customization|windows-integration|changing-the-interface|automation|powertoys|everything|nilesoft-shell)|overview--copyright-and-license)"/);
  assert.match(guide, /<div id="user-guide--customization"><\/div>/);
  const integration = guide.match(/<h2 id="user-guide--integration">[^]*?(?=<h2 |<\/section>)/)?.[0];
  assert.ok(integration, 'Integration is a main section of the user guide');
  assert.deepEqual([...integration.matchAll(/<h3 id="user-guide--([^"]+)">/g)].map(match => match[1]),
    ['windows-integration', 'changing-the-interface', 'automation', 'powertoys', 'everything', 'nilesoft-shell']);
  const windows = html.match(/<h2 id="user-guide--window-navigation-and-layout">[^]*?(?=<h2 |<\/section>)/)?.[0];
  assert.ok(windows, 'The user guide groups window navigation and locking');
  assert.match(windows, /<div id="user-guide--locking-a-saved-layout"><\/div>/);
  assert.match(html, /<div id="user-guide--moving-and-resizing"><\/div>/);
  assert.match(html, /href="user-guide.html#user-guide--locking-a-saved-layout"/);
  assert.match(html, /assets\/content\/src\/res\/FileSpacer\.svg/);
  assert.doesNotMatch(nav, /href="#privacy-policy"/);
  assert.match(nav, /href="#user-guide--privacy"/);
  for (const [alias, target] of [
    ['privacy-policy', 'privacy'], ['privacy-policy--local-data', 'updates-and-troubleshooting'],
    ['privacy-policy--resetting-preferences', 'updates-and-troubleshooting'],
    ['privacy-policy--update-checks', 'updates-and-troubleshooting'],
    ['privacy-policy--windows-and-external-applications', 'privacy'],
  ]) assert.ok(html.includes(`id="${alias}" data-alias-for="user-guide--${target}"`));
  const screenshots = [...html.matchAll(/<a class="screenshot-link"[^>]+><img\b[^>]+><\/a>/g)];
  assert.equal(screenshots.length, [...html.matchAll(/<img\b[^>]*src="[^"]+\.(?:png|gif|webp)\?v=[a-f0-9]{12}"/g)].length);
  assert.ok(screenshots.length > 0);
  assert.ok(screenshots.every(([link]) => link.includes('loading="lazy"')));
  assert.ok(screenshots.every(([link]) => /<img[^>]*width="\d+"/.test(link) && /<img[^>]*height="\d+"/.test(link)));
  assert.ok(screenshots.every(([link]) => !link.includes('.svg')));
  assert.match(html, /screenshot-link" href="assets\/content\/docs\/images\/spatial-windows\.png\?v=[a-f0-9]{12}"/);
  await fs.access(path.join(output, 'assets/content/src/res/FileSpacer.svg'));
  const icon = await fs.readFile(path.join(output, 'assets/content/src/res/FileSpacer.svg'), 'utf8');
  assert.doesNotMatch(icon, /inkscape:|sodipodi:|<metadata\b/);
  assert.match(icon, /SPDX-License-Identifier: GPL-3.0-only; Copyright/);
});

test('optimized animations replace GIFs only while their source hash matches', async t => {
  const root = await fixture(t);
  const gif = 'docs/images/move-window.gif';
  const original = await fs.readFile(path.join(root, gif));
  const webp = await fs.readFile(path.join(root, gif.replace('.gif', '.webp')));
  await fs.mkdir(path.join(root, 'website'), {recursive: true});
  await fs.writeFile(path.join(root, 'website/animations.json'), JSON.stringify({
    [gif]: createHash('sha256').update(original).digest('hex'),
  }));
  const output = path.join(root, 'output');
  await generate(root, output);
  const guide = () => fs.readFile(path.join(output, 'user-guide.html'), 'utf8');
  assert.match(await guide(), /screenshot-link" href="assets\/content\/docs\/images\/move-window\.webp\?v=/);
  assert.deepEqual(await fs.readFile(path.join(output, 'assets/content/docs/images/move-window.webp')), webp);
  await fs.writeFile(path.join(root, gif), Buffer.concat([original, Buffer.from([0])]));
  await generate(root, output);
  assert.match(await guide(), /screenshot-link" href="assets\/content\/docs\/images\/move-window\.gif\?v=/);
  await fs.writeFile(path.join(root, gif), original);
  await fs.unlink(path.join(root, gif.replace('.gif', '.webp')));
  await generate(root, output);
  assert.match(await guide(), /screenshot-link" href="assets\/content\/docs\/images\/move-window\.gif\?v=/);
});

test('flags are downloaded once per discovered country and included locally in every language', async t => {
  const output = await fs.mkdtemp(path.join(os.tmpdir(), 'filespacer-flags-'));
  t.after(() => fs.rm(output, {recursive: true, force: true}));
  const requested = [];
  const result = await generate(repository, output, {onWarning: () => {}, flagRequest: async url => {
    requested.push(url);
    return flagRequest(url);
  }});
  const countries = [...new Set(result.languages.map(language => new Intl.Locale(language.code).region.toLowerCase()))];
  assert.equal(requested.filter(url => new URL(url).hostname === 'query.wikidata.org').length, 1);
  assert.equal(requested.filter(url => new URL(url).hostname === 'commons.wikimedia.org').length, 1);
  assert.deepEqual(requested.filter(url => new URL(url).hostname === 'upload.wikimedia.org').sort(),
    countries.map(country => `https://upload.wikimedia.org/wikipedia/commons/Flag_of_${country.toUpperCase()}.svg`).sort());
  for (const language of result.languages) {
    const directory = path.join(output, language.source);
    const nav = await fs.readFile(path.join(directory, '_includes/sections/user-guide.html'), 'utf8');
    for (const country of countries) {
      const svg = await fs.readFile(path.join(directory, `assets/flags/${country}.svg`), 'utf8');
      assert.match(svg, /viewBox="0 0 50 30"/);
      assert.doesNotMatch(svg, /<\?xml|<!DOCTYPE|Original artwork/);
      assert.ok(svg.length < flagSvg.length);
      assert.ok(nav.includes(`src="assets/flags/${country}.svg"`));
    }
    assert.doesNotMatch(nav, /https:\/\/(?:flagcdn|[^/]*wikimedia|[^/]*wikidata)/);
    assert.equal((nav.match(/loading="lazy"/g) || []).length, result.languages.length);
    await assert.rejects(fs.access(path.join(directory, 'assets/language-flags.woff2')), {code: 'ENOENT'});
  }
});

test('unavailable or invalid flag downloads fail instead of publishing missing images', async t => {
  const root = await fixture(t);
  await assert.rejects(generate(root, path.join(root, 'output'), {
    flagRequest: async () => new Response('', {status: 503}),
  }), /Flag download failed \(503\): https:\/\/query.wikidata.org\/sparql/);
  await assert.rejects(generate(root, path.join(root, 'output'), {
    flagRequest: async url => new URL(url).hostname === 'upload.wikimedia.org'
      ? new Response('<html>Error</html>') : flagRequest(url),
  }), /Invalid flag SVG: https:\/\/upload.wikimedia.org\//);
});

test('a kept flag download serves the builds made while the flag services do not answer, never an invalid answer', async t => {
  const directory = await fs.mkdtemp(path.join(os.tmpdir(), 'filespacer-flag-cache-'));
  t.after(() => fs.rm(directory, {recursive: true, force: true}));
  const unavailable = async () => new Response('', {status: 503});
  const warnings = [];
  const warn = message => warnings.push(message);
  await assert.rejects(cachedFlags(['gb', 'fr'], directory, unavailable, warn), /Flag download failed \(503\)/);
  const downloaded = await cachedFlags(['gb', 'fr'], directory, flagRequest, warn);
  assert.deepEqual([...downloaded.keys()], ['gb', 'fr']);
  assert.equal(warnings.length, 0);
  assert.deepEqual(await cachedFlags(['gb', 'fr'], directory, unavailable, warn), downloaded);
  assert.deepEqual(await cachedFlags(['fr'], directory, async () => { throw new Error('offline'); }, warn),
    new Map([['fr', downloaded.get('fr')]]));
  assert.equal(warnings.length, 2);
  assert.match(warnings[0], /using the last downloaded flags/);
  await assert.rejects(cachedFlags(['gb', 'de'], directory, unavailable, warn), /Flag download failed \(503\)/);
  await assert.rejects(cachedFlags(['gb'], directory, async () => Response.json({results: {bindings: []}}), warn),
    /Expected one current Wikimedia flag for gb/);
  assert.equal(warnings.length, 2);
});

test('an interrupted flag response body uses the cache, but invalid JSON still fails', async t => {
  const directory = await fs.mkdtemp(path.join(os.tmpdir(), 'filespacer-flag-cache-'));
  t.after(() => fs.rm(directory, {recursive: true, force: true}));
  const downloaded = await cachedFlags(['gb'], directory, flagRequest);
  for (const host of ['query.wikidata.org', 'upload.wikimedia.org']) {
    const warnings = [];
    const flags = await cachedFlags(['gb'], directory, async url => {
      if (new URL(url).hostname !== host) return flagRequest(url);
      return new Response(new ReadableStream({
        start(controller) { controller.error(new TypeError('connection interrupted')); },
      }));
    }, message => warnings.push(message));
    assert.deepEqual(flags, downloaded);
    assert.equal(warnings.length, 1);
  }
  await assert.rejects(cachedFlags(['gb'], directory, async () => new Response('{invalid JSON}')), SyntaxError);
});

test('an invalid parallel flag response prevents fallback after another request fails', async t => {
  const directory = await fs.mkdtemp(path.join(os.tmpdir(), 'filespacer-flag-cache-'));
  t.after(() => fs.rm(directory, {recursive: true, force: true}));
  await cachedFlags(['gb', 'fr'], directory, flagRequest);
  const warnings = [];
  await assert.rejects(cachedFlags(['gb', 'fr'], directory, async url => {
    if (new URL(url).hostname !== 'upload.wikimedia.org') return flagRequest(url);
    if (url.includes('Flag_of_GB.svg')) throw new Error('offline');
    await new Promise(resolve => setImmediate(resolve));
    return new Response('<html>invalid flag</html>');
  }, message => warnings.push(message)), /Invalid flag SVG/);
  assert.equal(warnings.length, 0);
});

test('flag metadata must identify one current file and permit use without attribution', async () => {
  await assert.rejects(downloadFlags(['gb'], async () => Response.json({results: {bindings: []}})),
    /Expected one current Wikimedia flag for gb/);
  await assert.rejects(downloadFlags(['gb'], async url => {
    const data = await (await flagRequest(url)).json();
    data.results.bindings.push({code: {value: 'GB'}, flag: {value: 'http://commons.wikimedia.org/wiki/Special:FilePath/Other.svg'}});
    return Response.json(data);
  }), /Expected one current Wikimedia flag for gb/);
  await assert.rejects(downloadFlags(['gb'], async url => {
    if (new URL(url).hostname !== 'commons.wikimedia.org') return flagRequest(url);
    const data = await (await flagRequest(url)).json();
    data.query.pages[0].imageinfo[0].extmetadata = {
      LicenseShortName: {value: 'CC BY-SA 4.0'}, AttributionRequired: {value: 'true'},
    };
    return Response.json(data);
  }), /Flag requires a public-domain or CC0 source without required attribution/);
  const flags = await downloadFlags(['gb', 'gb'], async url => {
    if (new URL(url).hostname !== 'commons.wikimedia.org') return flagRequest(url);
    const data = await (await flagRequest(url)).json(), page = data.query.pages[0];
    data.query.redirects = [{from: page.title, to: 'File:Current flag.svg'}];
    page.title = 'File:Current flag.svg';
    page.imageinfo[0].extmetadata.LicenseShortName.value = 'CC0';
    return Response.json(data);
  });
  assert.deepEqual([...flags.keys()], ['gb']);
  assert.match(flags.get('gb'), /viewBox="0 0 50 30"/);
});

test('GitHub publication dates localize changelog headings and navigation without changing notes or existing anchors', async t => {
  const output = await fs.mkdtemp(path.join(os.tmpdir(), 'filespacer-release-dates-'));
  t.after(() => {
    assert.equal(path.dirname(output), os.tmpdir());
    return fs.rm(output, {recursive: true, force: true});
  });
  const baseline = await generate(repository, output, {onWarning: () => {}});
  const oldIds = new Map();
  const ids = html => [...html.matchAll(/\sid="([^"]+)"/g)].map(match => match[1]);
  for (const language of baseline.languages) {
    oldIds.set(language.code, ids(await readDocuments(path.join(output, language.source))));
  }
  const result = await generate(repository, output, {
    onWarning: () => {}, releaseDates: {'1.3.2': '2026-11-05T23:59:59Z'},
  });
  for (const language of result.languages) {
    const html = await readDocuments(path.join(output, language.source));
    const nav = await fs.readFile(path.join(output, language.source, '_includes/sections/changelog.html'), 'utf8');
    assert.deepEqual(ids(html), oldIds.get(language.code), language.code);
    const date = new Intl.DateTimeFormat(language.code, {year: 'numeric', month: '2-digit', day: '2-digit', timeZone: 'UTC'})
      .format(new Date('2026-11-05T23:59:59Z'));
    assert.ok(html.includes(`1.3.2 — ${date}</h2>`), language.code);
    assert.ok(nav.includes(`1.3.2 — ${date}</a>`), language.code);
    assert.match(html, /1\.3\.1<\/h2>/, 'A version not yet published on GitHub is shown without an invented date');
    if (language.code === 'fr-FR') assert.match(html, /Ajouter le polonais/);
    if (language.code === 'en-GB') assert.match(html, /Add Polish/);
  }
});

test('replacing an image changes both its thumbnail and popup URL while unchanged images keep their cache key', async t => {
  const root = await fixture(t);
  const output = path.join(root, 'output');
  await generate(root, output);
  const before = await readDocuments(path.join(output));
  const imageUrl = (html, name) => html.match(new RegExp(`href="(assets/content/docs/images/${name}\\.png\\?v=[a-f0-9]{12})"`))[1];
  await fs.copyFile(path.join(root, 'docs/images/selected-name.png'), path.join(root, 'docs/images/spatial-windows.png'));
  await generate(root, output);
  const after = await readDocuments(path.join(output));
  const updated = imageUrl(after, 'spatial-windows');
  assert.notEqual(updated, imageUrl(before, 'spatial-windows'));
  assert.ok(after.includes(`src="${updated}"`));
  assert.equal(imageUrl(after, 'selected-name'), imageUrl(before, 'selected-name'));
});

test('the horizontal menu links to GitHub while download links stay in Markdown', async t => {
  const root = await fixture(t);
  await fs.appendFile(path.join(root, 'README.md'), '\n[Download](https://github.com/LeBenco/FileSpacer/releases/latest)\n');
  await generate(root, path.join(root, 'output'));
  const config = await fs.readFile(path.join(root, 'output/_config.yml'), 'utf8');
  assert.doesNotMatch(config, /^aux_links:/m);
  const menu = await fs.readFile(path.join(root, 'output/_includes/components/top_nav.html'), 'utf8');
  assert.doesNotMatch(menu, /releases\/latest|Download/);
  assert.match(menu, /https:\/\/github.com\/LeBenco\/FileSpacer/);
  const html = await readDocuments(path.join(root, 'output'));
  assert.match(html, /href="https:\/\/github.com\/LeBenco\/FileSpacer\/releases\/latest">Download<\/a>/);
});

test('language directories use the root English README and require their own images', async t => {
  const root = await fixture(t);
  await fs.rename(path.join(root, 'docs'), path.join(root, 'english'));
  await fs.mkdir(path.join(root, 'docs'));
  await fs.rename(path.join(root, 'english'), path.join(root, 'docs/en'));
  await fs.copyFile(path.join(repository, 'docs/en/user-guide.md'), path.join(root, 'docs/en/user-guide.md'));
  const readme = path.join(root, 'README.md');
  await fs.writeFile(readme, (await fs.readFile(readme, 'utf8')).replaceAll('docs/', 'docs/en/'));
  await fs.appendFile(readme, '\nCanonical root README.\n');
  await fs.writeFile(path.join(root, 'docs/en/README.md'), '# Technical index\n\nNot the project overview.\n');
  await fs.cp(path.join(repository, 'docs/fr'), path.join(root, 'docs/fr'), {recursive: true});
  const output = path.join(root, 'output');
  await generate(root, output, {onWarning: () => {}});
  const english = await readDocuments(path.join(output));
  const example = 'https://github.com/LeBenco/FileSpacer/blob/main/examples/automation/';
  assert.ok(english.includes(example + 'SpacerDemo.ps1'));
  assert.ok(english.includes('blob/main/docs/en/automation.md"'));
  const frenchGuide = await fs.readFile(path.join(output, '_locales/fr-FR/user-guide.html'), 'utf8');
  assert.ok(frenchGuide.includes(example + 'SpacerDemo.ps1'));
  assert.ok(frenchGuide.includes('blob/main/docs/fr/automation.md"'));
  assert.match(english, /Canonical root README/);
  assert.doesNotMatch(english, /Not the project overview/);
  const french = await fs.readFile(path.join(output, '_locales/fr-FR/index.html'), 'utf8');
  assert.match(french, /assets\/content\/docs\/images\/spatial-windows\.png/);
  const localized = await fs.readFile(path.join(output, '_locales/fr-FR/assets/content/docs/images/spatial-windows.png'));
  assert.deepEqual(localized, await fs.readFile(path.join(root, 'docs/fr/images/spatial-windows.png')));
  assert.notDeepEqual(localized, await fs.readFile(path.join(root, 'docs/en/images/spatial-windows.png')));
  await fs.unlink(path.join(root, 'docs/fr/images/spatial-windows.png'));
  await assert.rejects(generate(root, output, {onWarning: () => {}}), /Missing localized media \(fr-FR\)/);
});

test('broken source anchors fail generation instead of publishing broken navigation', async t => {
  const root = await fixture(t);
  await fs.appendFile(path.join(root, 'README.md'), '\n[Broken](docs/user-guide.md#not-a-real-heading)\n');
  await assert.rejects(generate(root, path.join(root, 'output')), /Missing heading/);
});

test('repeated headings keep unique IDs and links to numbered occurrences', async t => {
  const root = await fixture(t);
  await fs.appendFile(path.join(root, 'docs/user-guide.md'), '\n## Repeated topic\n\nFirst.\n\n## Repeated topic\n\nSecond.\n');
  await fs.appendFile(path.join(root, 'README.md'), '\n[Second topic](docs/user-guide.md#repeated-topic-1)\n');
  await generate(root, path.join(root, 'output'));
  const html = await readDocuments(path.join(root, 'output'));
  assert.match(html, /id="user-guide--repeated-topic"/);
  assert.match(html, /id="user-guide--repeated-topic-1"/);
  assert.match(html, /href="#user-guide--repeated-topic-1"/);
});

test('explicit HTML anchors and raw HTML links are resolved without cross-document collisions', async t => {
  const root = await fixture(t);
  await fs.appendFile(path.join(root, 'README.md'), '\n<a id="custom-anchor"></a>\n[Jump](#custom-anchor)\n<a href="docs/user-guide.md#custom-anchor">Guide</a>\n<div data-id="not-an-anchor">Data</div>\n');
  await fs.appendFile(path.join(root, 'docs/user-guide.md'), "\n<div id='custom-anchor'>Target</div>\n");
  const output = path.join(root, 'output');
  await generate(root, output);
  const html = await readDocuments(path.join(output));
  assert.match(html, /id="overview--custom-anchor"/);
  assert.match(html, /href="#overview--custom-anchor"/);
  assert.match(html, /id='user-guide--custom-anchor'/);
  assert.match(html, /href="user-guide.html#user-guide--custom-anchor"/);
  assert.match(html, /data-id="not-an-anchor"/);
  await fs.appendFile(path.join(root, 'README.md'), '\n<a id="custom-anchor"></a>\n');
  await assert.rejects(generate(root, output), /Duplicate source anchor/);
});

test('explicit English heading anchors survive title edits without adding empty source-anchor paragraphs', async t => {
  const root = await fixture(t);
  const file = path.join(root, 'docs/user-guide.md');
  await fs.appendFile(file, '\n<a id="stable-display-settings"></a>\n\n## Initial wording\n\n[Settings](#stable-display-settings)\n');
  const output = path.join(root, 'output');
  await generate(root, output);
  const first = await readDocuments(path.join(output));
  assert.match(first, /<h2 id="user-guide--stable-display-settings">/);
  assert.match(first, /href="#user-guide--stable-display-settings"/);
  assert.doesNotMatch(first, /<p><a id="user-guide--stable-display-settings"><\/a><\/p>/);
  await fs.writeFile(file, (await fs.readFile(file, 'utf8')).replace('## Initial wording', '## Entirely different wording'));
  await generate(root, output);
  const updated = await readDocuments(path.join(output));
  assert.match(updated, /<h2 id="user-guide--stable-display-settings">/);
  assert.ok(updated.includes('Entirely different wording'));
});

async function translatedFixture(t) {
  const root = await fixture(t);
  const target = path.join(root, 'website/translations/fr-FR');
  await fs.mkdir(path.dirname(target), {recursive: true});
  await fs.cp(path.join(repository, 'docs/fr'), target, {recursive: true});
  await fs.mkdir(path.join(target, 'docs'), {recursive: true});
  await fs.copyFile(path.join(repository, 'docs/fr/nilesoft-shell.md'), path.join(target, 'docs/nilesoft-shell.md'));
  await fs.copyFile(path.join(repository, 'docs/fr/privacy-policy.md'), path.join(target, 'docs/privacy-policy.md'));
  // Keep policy fixtures independent of whether the live translations lag
  // behind the live English documentation at the time the tests run.
  for (const [source, english, french] of [
    ['README.md', '# FileSpacer\n\n<img src="docs/images/spatial-windows.png" alt="Folders">\n\n## Features\n\nEnglish.', '# FileSpacer\n\n<img src="docs/images/spatial-windows.png" alt="Dossiers">\n\n## Fonctionnalités\n\nFrançais.'],
    ['docs/user-guide.md', '# User guide\n\n## Privacy\n\nPolicy.', '# Guide\n\n## Confidentialité\n\nPolitique.'],
    ['CHANGELOG.md', '# Changelog\n\n## 1.3.1\n\nReleased.', '# Historique\n\n## 1.3.1\n\nPublié.'],
    ['THIRD_PARTY_NOTICES.md', '# Third-party notices\n\n## Components\n\nCredits.', '# Composants tiers\n\n## Composants\n\nCrédits.'],
  ]) {
    await fs.writeFile(path.join(root, source), english + '\n');
    await fs.writeFile(path.join(target, source), french + '\n');
  }
  await generate(root, path.join(root, 'initial'), {recordTranslations: ['fr-FR']});
  return {root, target};
}

test('technical references use an available translation and preserve its section link', async t => {
  const {root, target} = await translatedFixture(t);
  const output = path.join(root, 'output');
  await fs.appendFile(path.join(root, 'README.md'), '\n[Build guide](docs/build.md#releases).\n');
  await fs.appendFile(path.join(target, 'README.md'), '\n[Guide de compilation](docs/build.md#releases).\n');
  await generate(root, output, {recordTranslations: ['fr-FR']});
  const page = path.join(output, '_locales/fr-FR/index.html');
  const canonical = 'https://github.com/LeBenco/FileSpacer/blob/main/docs/build.md#releases';
  assert.ok((await fs.readFile(page, 'utf8')).includes(`href="${canonical}"`));
  const technical = path.join(target, 'docs/build.md');
  await fs.writeFile(technical, '# Compilation\n\n<a id="releases"></a>\n\n## Publications\n');
  await generate(root, output);
  assert.ok((await fs.readFile(page, 'utf8')).includes('href="https://github.com/LeBenco/FileSpacer/blob/main/website/translations/fr-FR/docs/build.md#releases"'));
  assert.ok((await readDocuments(path.join(output))).includes(`href="${canonical}"`));
  await fs.unlink(technical);
  await generate(root, output);
  assert.ok((await fs.readFile(page, 'utf8')).includes(`href="${canonical}"`));
});

test('English text and structure updates retain translated text and historical section IDs with warnings', async t => {
  const {root} = await translatedFixture(t);
  const output = path.join(root, 'output');
  await generate(root, output);
  const translated = await fs.readFile(path.join(output, '_locales/fr-FR/index.html'), 'utf8');
  const messages = [];
  await fs.appendFile(path.join(root, 'README.md'), '\nFresh English information.\n');
  let result = await generate(root, output, {onWarning: message => messages.push(message)});
  assert.equal(result.warnings.length, 1);
  assert.equal(result.warnings[0].source, 'README.md');
  assert.equal(messages.length, 1);
  await fs.appendFile(path.join(root, 'README.md'), '\n## Newly published section\n\nNew English structure.\n');
  result = await generate(root, output, {onWarning: () => {}});
  assert.equal(result.warnings.length, 1);
  assert.match(await readDocuments(path.join(output)), /New English structure/);
  assert.equal(await fs.readFile(path.join(output, '_locales/fr-FR/index.html'), 'utf8'), translated);
});

test('recording synchronized sources updates only selected locales and clears stale-source warnings', async t => {
  const {root, target} = await translatedFixture(t);
  await fs.appendFile(path.join(root, 'README.md'), '\n## New section\n\nEnglish.\n');
  const output = path.join(root, 'output');
  await assert.rejects(generate(root, output, {recordTranslations: ['fr-FR']}), /Translation heading/);
  await fs.appendFile(path.join(target, 'README.md'), '\n## Nouvelle rubrique\n\nFrançais.\n');
  await generate(root, output, {recordTranslations: ['fr-FR']});
  const result = await generate(root, output);
  assert.deepEqual(result.warnings, []);
  assert.match(await fs.readFile(path.join(output, '_locales/fr-FR/index.html'), 'utf8'), /id="overview--new-section"/);
  await assert.rejects(generate(root, output, {recordTranslations: ['zz-ZZ']}), /Unknown translation locale/);
});

test('all available translations keep recorded section IDs, localized navigation and their own search configuration', async t => {
  const output = await fs.mkdtemp(path.join(os.tmpdir(), 'filespacer-languages-'));
  t.after(() => {
    assert.equal(path.dirname(output), os.tmpdir());
    return fs.rm(output, {recursive: true, force: true});
  });
  const result = await generate(repository, output, {onWarning: () => {}});
  const applicationLanguages = (await fs.readdir(path.join(repository, 'src')))
    .filter(name => /^resource\.[a-z]{2}\.rc$/.test(name))
    .map(name => name.split('.')[1]).sort();
  assert.deepEqual(result.languages.map(language => language.code.split('-')[0]).sort(), applicationLanguages);
  const englishHtml = await readDocuments(path.join(output));
  const englishIds = [...englishHtml.matchAll(/\bid="([^"]+)"/g)].map(match => match[1]);
  for (const language of result.languages) {
    const directory = path.join(output, language.source);
    const html = await readDocuments(path.join(directory));
    const nav = await fs.readFile(path.join(directory, '_includes/sections/user-guide.html'), 'utf8');
    const config = await fs.readFile(path.join(directory, '_config.yml'), 'utf8');
    const guide = await fs.readFile(path.join(directory, 'user-guide.html'), 'utf8');
    assert.match(guide, /<table>\s*<thead>[^]*?<td>[^<]*\+N<\/td>/, language.code + ': shortcut table must render as HTML');
    assert.doesNotMatch(guide, /\*\*(?:Ctrl|Strg)\+/, language.code + ': shortcut emphasis must render as HTML');
    for (const document of documentFiles) {
      const page = await fs.readFile(path.join(directory, document), 'utf8');
      const ui = language.path
        ? JSON.parse(await fs.readFile(path.join(repository, 'docs', language.path, 'locale.json'), 'utf8'))
        : JSON.parse(await fs.readFile(path.join(repository, 'website/locale.json'), 'utf8'));
      const descriptionKey = {'index.html': 'overviewDescription', 'user-guide.html': 'guideDescription',
        'changelog.html': 'changelogDescription', 'third-party-notices.html': 'noticesDescription'}[document];
      assert.equal(JSON.parse(page.match(/^description: (.+)$/m)[1]), ui[descriptionKey]);
      const alternates = JSON.parse(page.match(/^fs_alternates: (.+)$/m)[1]);
      assert.equal(alternates.length, result.languages.length + 1);
      assert.equal(new Set(alternates.map(item => item.lang)).size, alternates.length);
      for (const target of result.languages) {
        const suffix = target.path ? target.path + '/' : '';
        const route = document === 'index.html' ? '' : document;
        assert.ok(alternates.some(item => item.lang === target.code.split('-')[0]
          && item.url === 'https://lebenco.github.io/FileSpacer/' + suffix + route));
      }
      assert.ok(alternates.some(item => item.lang === 'x-default'));
      const id = page.match(/^fs_section: (.+)$/m)[1];
      const sectionNav = await fs.readFile(path.join(directory, `_includes/sections/${id}.html`), 'utf8');
      for (const [, href] of sectionNav.matchAll(/data-language-href="([^"]+)"/g)) {
        assert.ok(document === 'index.html' ? href.endsWith('/') : href.endsWith('/' + document));
      }
    }
    const topNav = await fs.readFile(path.join(directory, '_includes/components/top_nav.html'), 'utf8');
    assert.equal((topNav.match(/data-section=/g) || []).length, 4);
    assert.match(topNav, /<a href="https:\/\/github.com\/LeBenco\/FileSpacer">GitHub<\/a><\/nav>/);
    if (!language.path) assert.deepEqual([...html.matchAll(/\bid="([^"]+)"/g)].map(match => match[1]), englishIds);
    else {
      const state = JSON.parse(await fs.readFile(path.join(repository, 'docs/' + language.path, 'source-state.json'), 'utf8'));
      for (const [, id, source, section] of html.matchAll(/<section aria-labelledby="([^"]+)" data-source="([^"]+)">([^]*?)<\/section>/g)) {
        const expected = state.sources[source].headings.map(([anchor], index) => index ? `${id}--${anchor}` : id);
        assert.deepEqual([...section.matchAll(/<h[1-6] id="([^"]+)"/g)].map(match => match[1]), expected);
      }
    }
    assert.equal((nav.match(/data-language-href=/g) || []).length, result.languages.length);
    assert.ok(nav.indexOf('language-picker') < nav.indexOf('<ul class="nav-list fs-section-links">'));
    assert.ok(nav.includes('hreflang="' + language.code.split('-')[0] + '"'));
    assert.ok(config.includes('lang: ' + language.code));
    const ui = JSON.parse(config.match(/^fs_ui: (.+)$/m)[1]);
    assert.equal(ui.download, undefined);
    assert.doesNotMatch(config, /\{version\}/);
    assert.match(html, /class="screenshot-link"[^>]+aria-label="[^"]+"/);
    assert.ok(config.includes('baseurl: /FileSpacer' + (language.path ? '/' + language.path : '')));
    for (const [, asset] of html.matchAll(/(?:src|href)="(assets\/content\/[^"?]+)(?:\?[^"]*)?"/g)) {
      await fs.access(path.join(directory, asset));
    }
    const reference = `docs/${language.path || 'en'}/nilesoft-shell.md`;
    assert.ok(html.includes('href="https://github.com/LeBenco/FileSpacer/blob/main/' + reference + '"'), 'Nilesoft reference must use the selected language');
    await fs.access(path.join(repository, reference));
  }
  const localizedImage = await fs.readFile(path.join(output, '_locales/fr-FR/assets/content/docs/images/spatial-windows.png'));
  assert.deepEqual(localizedImage, await fs.readFile(path.join(repository, 'docs/fr/images/spatial-windows.png')));
  const sitemap = await fs.readFile(path.join(output, 'sitemap.xml'), 'utf8');
  assert.equal((sitemap.match(/<url>/g) || []).length, result.languages.length * documentFiles.length);
  assert.doesNotMatch(sitemap, /<loc>[^<]*#/);
  assert.equal((sitemap.match(/<xhtml:link /g) || []).length, result.languages.length * documentFiles.length * (result.languages.length + 1));
});

test('a translation with a missing document is rejected rather than partially published', async t => {
  const {root, target} = await translatedFixture(t);
  const policy = await fs.readFile(path.join(target, 'docs/privacy-policy.md'));
  await fs.unlink(path.join(target, 'docs/privacy-policy.md'));
  await assert.rejects(generate(root, path.join(root, 'output')), /Incomplete translation fr-FR: missing docs\/privacy-policy\.md/);
  await fs.writeFile(path.join(target, 'docs/privacy-policy.md'), policy);
  await fs.unlink(path.join(target, 'docs/nilesoft-shell.md'));
  await assert.rejects(generate(root, path.join(root, 'output')), /Incomplete translation fr-FR: missing docs\/nilesoft-shell\.md/);
});

test('missing localized media and mismatched translation headings fail the build', async t => {
  const {root, target} = await translatedFixture(t);
  const image = path.join(root, 'docs/images/spatial-windows-fr.png');
  const bytes = await fs.readFile(image);
  await fs.unlink(image);
  await assert.rejects(generate(root, path.join(root, 'output')), /Missing localized media \(fr-FR\)/);
  await fs.writeFile(image, bytes);
  await fs.appendFile(path.join(target, 'docs/user-guide.md'), '\n## Une rubrique supplémentaire\n');
  await assert.rejects(generate(root, path.join(root, 'output')), /Translation heading (?:structure|count) differs from English/);
});

test('translated search keeps Greek and accented words through indexing and querying', async () => {
  const hook = (await fs.readFile(path.join(repository, 'website/_includes/lunr/custom-index.js'), 'utf8'))
    .replace(/{%[^]*?%}/g, '');
  const customize = new Function('lunr', 'docs', 'i', hook);
  const docs = {
    0: {title: 'Μετακίνηση και αλλαγή μεγέθους', content: 'Κλειδώστε την αποθηκευμένη διάταξη.'},
    1: {title: 'Déplacement et redimensionnement', content: 'Éléments et sélection.'},
    2: {title: 'Verschieben und Größenänderung', content: 'Fenstergrößen ändern.'},
    3: {title: 'Movimiento y cambio de tamaño', content: 'Configuración y selección.'},
  };
  const index = lunr(function () {
    this.ref('id');
    this.field('title');
    this.field('content');
    for (const i in docs) {
      customize.call(this, lunr, docs, i);
      this.add({id: i, ...docs[i]});
    }
  });
  for (const [query, expected] of [['μετακίνηση', '0'], ['αποθηκευμένη', '0'], ['déplacement', '1'], ['éléments', '1'], ['größenänderung', '2'], ['tamaño', '3'], ['configuración', '3']]) {
    assert.equal(index.search(query)[0]?.ref, expected, query);
  }
});
