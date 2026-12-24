// Playwright with the Chromium of this machine (CI installs its own).
let pw; try { pw = require('playwright'); } catch (e) { pw = require('/opt/node22/lib/node_modules/playwright'); }
module.exports = pw.chromium;
