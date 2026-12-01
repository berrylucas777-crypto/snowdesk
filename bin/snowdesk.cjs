#!/usr/bin/env node
'use strict';

const fs = require('node:fs');
const path = require('node:path');
const { createHash } = require('node:crypto');
const { execFileSync, spawn } = require('node:child_process');
const { homedir } = require('node:os');

const release = 'https://github.com/berrylucas777-crypto/snowdesk/releases/download/v1.3.0/';
const mac = process.platform === 'darwin';
const asset = mac ? 'Snowdesk-macOS-Universal-1.3.zip' : 'Snowdesk-Windows-x64-1.3.exe';
const expected = mac
  ? '51fe75738a1ae9d480fe6088028c2ba200c995df766178165f25cf76d5354bd4'
  : '7b5006429e0f5a69d8fbc94c0b47288576770e9ef97951b8bfe586f6d3555c47';

function digest(filename) {
  return createHash('sha256').update(fs.readFileSync(filename)).digest('hex');
}

function desktopDirectory() {
  if (mac) return path.join(homedir(), 'Desktop');
  const desktop = execFileSync('powershell.exe', ['-NoProfile', '-NonInteractive', '-Command',
    '[Console]::OutputEncoding=[Text.UTF8Encoding]::new($false); [Environment]::GetFolderPath("DesktopDirectory")'
  ], { encoding: 'utf8', windowsHide: true }).trim();
  if (!path.isAbsolute(desktop)) throw new Error('无法定位当前用户的桌面。');
  return desktop;
}

function sameApplication(existing, original) {
  if (!mac) return fs.lstatSync(existing).isFile() && digest(existing) === expected;
  if (!fs.lstatSync(existing).isDirectory()) return false;
  try {
    execFileSync('/usr/bin/codesign', ['--verify', '--strict', existing], { stdio: 'pipe' });
    return ['Contents/MacOS/Snowdesk', 'Contents/Info.plist', 'Contents/_CodeSignature/CodeResources']
      .every(file => digest(path.join(existing, file)) === digest(path.join(original, file)));
  } catch { return false; }
}

function install(staging, desktop) {
  const download = path.join(staging, asset);
  execFileSync(mac ? '/usr/bin/curl' : 'curl.exe',
    ['--fail', '--silent', '--show-error', '--location', '--proto', '=https',
     '--proto-redir', '=https', '--retry', '2', '--max-time', '120', '--output', download, release + asset],
    { stdio: 'inherit', windowsHide: true });
  if (digest(download) !== expected) throw new Error('发布包 SHA-256 校验失败。');
  let original = download;
  if (mac) {
    execFileSync('/usr/bin/ditto', ['-x', '-k', download, staging]);
    original = path.join(staging, 'Snowdesk.app');
    execFileSync('/usr/bin/codesign', ['--verify', '--strict', original]);
  }
  const extension = mac ? '.app' : '.exe';
  for (const name of ['Snowdesk', 'Snowdesk-1.3.0']) {
    const target = path.join(desktop, name + extension);
    // Publish a complete staged app; concurrent installs reuse the winner.
    if (!fs.existsSync(target)) {
      try {
        if (mac) fs.renameSync(original, target);
        else fs.linkSync(original, target);
        return target;
      } catch (error) {
        if (!fs.existsSync(target)) throw error;
      }
    }
    if (sameApplication(target, original)) return target;
  }
  throw new Error('桌面上的两个安装名称均已被其他文件占用，请先为其中一个改名。');
}

async function main() {
  if (!(mac && ['arm64','x64'].includes(process.arch)) &&
      !(process.platform === 'win32' && process.arch === 'x64')) {
    throw new Error('请在 macOS Intel / Apple 芯片或 Windows x64 桌面会话运行。');
  }
  const desktop = desktopDirectory();
  const staging = fs.mkdtempSync(path.join(desktop, '.snowdesk-'));
  let target;
  try { target = install(staging, desktop); }
  finally { fs.rmSync(staging, { recursive: true, force: true }); }
  if (mac) execFileSync('/usr/bin/open', [target]);
  else await new Promise((resolve, reject) => {
    const app = spawn(target, [], { detached: true, stdio: 'ignore' });
    app.once('error', reject);
    app.once('spawn', () => { app.unref(); resolve(); });
  });
  console.log('已校验安装文件并请求启动初雪桌面：' + target);
}

main().catch(error => { console.error(error.message); process.exitCode = 1; });
