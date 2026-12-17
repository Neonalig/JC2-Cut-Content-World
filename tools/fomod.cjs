const fs = require('node:fs');
const path = require('node:path');

const [stage, repo, extension] = process.argv.slice(2).map(value => path.resolve(value));
const { escapeXml, file, writePackage } = require(path.join(extension, 'fomod-package.js'));
const { author } = require(path.join(extension, 'info.json'));
const info = {
  author,
  category: 'Gameplay',
  description: 'Restore the unused airport crew at Panau International Airport.',
  version: '0.1.1-preview',
};

const cover = 'fomod\\cover.png';
const plugin = 'JC2CutContentWorld.asi';
const ini = 'JC2CutContentWorld.ini';
const off = 'fomod\\Options\\AirportCrew-off.ini';
const registry = 'dropzone\\spawnsettings.bin';
const install = 'JC2CutContentWorld-Install.md';
const variants = [
  ['Improved AI', 'Use the crew with the Enhanced Edition Improved AI spawn settings. Load after Enhanced Edition.', 'Recommended',
    file('fomod\\Options\\Enhanced\\spawnsettings.bin', registry) + file(ini)],
  ['Vanilla Settings', 'Use the crew with the stock Steam spawn settings.', 'Optional',
    file('fomod\\Options\\Vanilla\\spawnsettings.bin', registry) + file(ini)],
  ['Original Civilians', 'Keep the original civilians at the terminal.', 'Optional', file(off, ini)],
];

function option(name, description, type, flag = '') {
  return '<plugin name="' + escapeXml(name) + '"><description>' + escapeXml(description) + '</description>' +
    '<image path="' + cover + '"/>' + flag + '<typeDescriptor><type name="' + type + '"/></typeDescriptor></plugin>';
}

function page(name, group, choices) {
  return '<installStep name="' + name + '"><optionalFileGroups order="Explicit">' +
    '<group name="' + group + '" type="SelectExactlyOne"><plugins order="Explicit">' + choices.join('\n') +
    '</plugins></group></optionalFileGroups></installStep>';
}

const comparison = variants.map(([name, note]) => name + ' - ' + note).join('\n');
const steps = page('World', 'Airport Crew', variants.map(([name, , type], index) =>
  option(type === 'Recommended' ? name + ' (recommended)' : name, comparison, type,
    '<conditionFlags><flag name="Crew">' + index + '</flag></conditionFlags>'))) +
  page('Diagnostics', 'Diagnostic Logging', [
    option('Enabled', 'Logging is enabled in this preview.', 'Required'),
    option('Disabled', 'Available in release builds.', 'NotUsable'),
  ]);
const settings = variants.map(([, , , files], index) =>
  '<pattern><dependencies operator="And"><flagDependency flag="Crew" value="' + index +
  '"/></dependencies><files>' + files + '</files></pattern>').join('\n');

fs.copyFileSync(path.join(repo, 'artwork', 'cover.png'), path.join(stage, 'fomod', 'cover.png'));
fs.writeFileSync(path.join(stage, 'fomod', 'Options', 'AirportCrew-off.ini'), '[World]\nAirportCrew=0\nLogging=1\n');
writePackage(stage, 'Cut Content World',
  '<requiredInstallFiles>' + file(plugin) + file(install) + '</requiredInstallFiles>' +
  '<installSteps order="Explicit">' + steps + '</installSteps>' +
  '<conditionalFileInstalls><patterns>' + settings + '</patterns></conditionalFileInstalls>', info, cover);
