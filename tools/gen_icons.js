// qml/Icons.qml を Material Design Icons (@mdi/js) から生成する。
//   cd tools && npm i @mdi/js && node gen_icons.js
// 警告灯を追加するときは map に「QML 側の名前: MDI の名前」を足して再生成する。
// アイコン一覧: https://pictogrammers.com/library/mdi/
const fs = require('fs');
const path = require('path');
const m = require('@mdi/js');

const map = {
  checkEngine: 'mdiEngineOutline', oilPressure: 'mdiOil', battery: 'mdiCarBattery',
  coolant: 'mdiCoolantTemperature', traction: 'mdiCarTractionControl', boost: 'mdiCarTurbocharger',
  intakeAirTemp: 'mdiThermometerAlert', abs: 'mdiCarBrakeAbs', parkingBrake: 'mdiCarBrakeParking',
  tirePressure: 'mdiCarTireAlert', seatbelt: 'mdiSeatbelt', door: 'mdiCarDoor',
  pitLimiter: 'mdiCarSpeedLimiter', fuel: 'mdiGasStation', turnLeft: 'mdiArrowLeftBold',
  turnRight: 'mdiArrowRightBold', lowBeam: 'mdiCarLightDimmed', highBeam: 'mdiCarLightHigh',
  sensor: 'mdiAlertCircleOutline', comm: 'mdiLanDisconnect', shiftUp: 'mdiChevronTripleUp',
};

const version = require('@mdi/js/package.json').version;
let out = 'pragma Singleton\nimport QtQuick\n\n'
  + `// Material Design Icons (Pictogrammers) v${version} / Apache License 2.0\n`
  + '// 24x24 の SVG パス。tools/gen_icons.js で生成 (third_party/MaterialDesignIcons/LICENSE 参照)\n'
  + 'QtObject {\n';
for (const [key, name] of Object.entries(map)) {
  if (!m[name]) throw new Error(`アイコンが見つかりません: ${name}`);
  out += `    // ${name}\n    readonly property string ${key}: "${m[name]}"\n`;
}
out += '}\n';
fs.writeFileSync(path.join(__dirname, '..', 'qml', 'Icons.qml'), out);
console.log(`qml/Icons.qml: ${Object.keys(map).length} icons (mdi ${version})`);
