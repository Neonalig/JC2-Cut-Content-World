const fs = require('node:fs');
const path = require('node:path');

const [stage, repo, extension] = process.argv.slice(2).map(value => path.resolve(value));
const { escapeXml, file, writePackage } = require(path.join(extension, 'fomod-package.js'));
const { author } = require(path.join(extension, 'info.json'));
const info = {
  author,
  category: 'Gameplay',
  description: 'Restore 3D seagulls, Challenge 32, the airport crew, Demonica Roadhog and Colonel Ken Merdeka.',
  version: '0.6.0-preview',
};

const cover = 'fomod\\cover.png';
const plugin = 'JC2CutContentWorld.asi';
const ini = 'JC2CutContentWorld.ini';
const registry = 'dropzone\\spawnsettings.bin';
const install = 'JC2CutContentWorld-Install.md';
const variants = [
  ['Improved AI', 'Use the crew with the Enhanced Edition Improved AI spawn settings. Load after Enhanced Edition.', 'Recommended',
    file('fomod\\Options\\Enhanced\\spawnsettings.bin', registry)],
  ['Vanilla Settings', 'Use the crew with the stock Steam spawn settings.', 'Optional',
    file('fomod\\Options\\Vanilla\\spawnsettings.bin', registry)],
  ['Original Civilians', 'Keep the original civilians at the terminal.', 'Optional', ''],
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
const flag = (name, choice) => '<conditionFlags><flag name="' + name + '">' + choice + '</flag></conditionFlags>';
const steps = page('World', 'Airport Crew', variants.map(([name, , type], index) =>
  option(type === 'Recommended' ? name + ' (recommended)' : name, comparison, type,
    flag('Crew', index)))) +
  page('Racing', 'Demonica Racer', [
    option('Demonica Roadhog (recommended)', 'Demonica drives a Titus ZJ on the Bandar Selekeh circuit.',
      'Recommended', flag('Racer', 1)),
    option('Original Racers', 'Keep the current drivers at Bandar Selekeh.', 'Optional', flag('Racer', 0)),
  ]) +
  page('Taxi Playtest', 'Taxi Test', [
    option('Original Traffic (recommended)', 'Keep the retail cars at Bandar Selekeh.', 'Recommended', flag('Taxi', 0)),
    option('Test Rickshaw', 'Put a driven Tuk-Tuk taxi on the Bandar Selekeh circuit for passenger-seat testing.',
      'Optional', flag('Taxi', 1)),
  ]) +
  page('Race Dialogue', 'Demonica Intro', [
    option('Race Intro (recommended)', 'Play Demonica’s original introduction with Ctrl+F8 at Bandar Selekeh. Requires Asset Composition 0.7.24.',
      'Recommended', flag('Intro', 1)),
    option('No Race Intro', 'Keep the circuit silent.', 'Optional', flag('Intro', 0)),
  ]) +
  page('Challenges', 'Challenge 32', [
    option('Retail Challenges (recommended)', 'Keep the original challenge list.', 'Recommended', flag('Challenge', 0)),
    option('Challenge 32', 'Add a start flag for the cut 19-checkpoint mountain race.', 'Optional', flag('Challenge', 1)),
  ]) +
  page('Wildlife', 'Seagull Models', [
    option('Retail Seagulls (recommended)', 'Use the current seagull renderer.', 'Recommended', flag('Seagulls', 0)),
    option('3D Seagulls', 'Render nearby coastal seagulls with their stock body and wing meshes. Requires Asset Composition.',
      'Optional', flag('Seagulls', 1)),
  ]) +
  page('Colonels', 'Colonel Merdeka', [
    option('Colonel Relutzu (recommended)', 'Use the original retail name.', 'Recommended', flag('Colonel', 0)),
    option('Colonel Ken Merdeka', 'Use the early name in the English PDA and assassination notification.',
      'Optional', flag('Colonel', 1)),
  ]) +
  page('Diagnostics', 'Diagnostic Logging', [
    option('Enabled', 'Logging is enabled in this preview.', 'Required'),
    option('Disabled', 'Available in release builds.', 'NotUsable'),
  ]);
fs.copyFileSync(path.join(repo, 'artwork', 'cover.png'), path.join(stage, 'fomod', 'cover.png'));
function profile(files, crew, racer, taxi, intro, challenge, seagulls, colonel) {
  const selections = [crew, racer, taxi, intro, challenge, seagulls, colonel].join('-');
  const source = selections === '0-1-0-1-0-0-0' ? ini : 'fomod\\Options\\World-' + selections + '.ini';
  if (source !== ini) {
    fs.writeFileSync(path.join(stage, source.replaceAll('\\', path.sep)), '[World]\nAirportCrew=' +
      Number(crew !== 2) + '\nDemonicaRacer=' + racer + '\nTaxiTest=' + taxi + '\nDemonicaIntro=' + intro +
      '\nIntroKey=8\nChallenge32=' + challenge + '\nSeagulls3D=' + seagulls +
      '\nColonelMerdeka=' + colonel + '\nLogging=1\n');
  }
  return '<pattern><dependencies operator="And"><flagDependency flag="Crew" value="' + crew +
    '"/><flagDependency flag="Racer" value="' + racer + '"/><flagDependency flag="Taxi" value="' +
    taxi + '"/><flagDependency flag="Intro" value="' + intro +
    '"/><flagDependency flag="Challenge" value="' + challenge + '"/><flagDependency flag="Seagulls" value="' +
    seagulls + '"/><flagDependency flag="Colonel" value="' + colonel + '"/></dependencies><files>' +
    files + file(source, ini) + '</files></pattern>';
}
const settings = variants.flatMap(([, , , files], crew) => [1, 0].flatMap(racer => [0, 1].flatMap(taxi =>
  [1, 0].flatMap(intro => [0, 1].flatMap(challenge => [0, 1].flatMap(seagulls => [0, 1].map(colonel =>
    profile(files, crew, racer, taxi, intro, challenge, seagulls, colonel)))))))).join('\n');
writePackage(stage, 'Cut Content World',
  '<requiredInstallFiles>' + file(plugin) + file(install) + '</requiredInstallFiles>' +
  '<installSteps order="Explicit">' + steps + '</installSteps>' +
  '<conditionalFileInstalls><patterns>' + settings + '</patterns></conditionalFileInstalls>', info, cover);
