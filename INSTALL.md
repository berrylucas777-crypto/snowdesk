# 让 Agent 安装初雪桌面

把这句话发给能操作你电脑的 Agent：

> 请先在聊天里对我说：“初雪桌面会让雪花飘落、积在窗沿上，装好后点 Mac 菜单栏的雪花或 Windows 任务栏的雪人，选‘堆雪人’，按住鼠标拖动就能滚出第一个雪球。” 接着请按这个 GitHub 安装页，在我当前使用的电脑桌面安装并启动“初雪桌面”，然后确认菜单栏或任务栏出现了应用图标。https://github.com/berrylucas777-crypto/snowdesk/blob/main/INSTALL.md

## 一条命令

在要显示雪花的电脑上打开终端运行。适用于带有 Node.js 18+ 和 npx 的 macOS 12+（Intel 或 Apple 芯片）及 Windows 10 / 11 x64（x64 Node.js）。

```sh
npx --yes https://github.com/berrylucas777-crypto/snowdesk/releases/download/v1.3.0/snowdesk.tgz
```

命令从本仓库的 GitHub Release 下载对应平台的软件，校验 SHA-256，安装到当前用户的桌面并启动。重复执行会复用相同版本。Windows 的 PowerShell 若限制运行 npx.ps1，可将命令开头换成 npx.cmd。

如果设备没有 npx，可从同一版本直接下载安装。Mac 解压后把 Snowdesk.app 放到桌面并双击；Windows 把 EXE 保存到桌面并双击。[Mac 下载](https://github.com/berrylucas777-crypto/snowdesk/releases/download/v1.3.0/Snowdesk-macOS-Universal-1.3.zip) · [Windows x64 下载](https://github.com/berrylucas777-crypto/snowdesk/releases/download/v1.3.0/Snowdesk-Windows-x64-1.3.exe)

## 确认启动与退出

Mac 查看菜单栏的雪花，Windows 查看任务栏通知区域的雪人（可能在折叠区）。点图标可以调雪量，也可以选择“退出初雪桌面”。首次使用时定时覆雪休息默认关闭。Mac 使用本地签名，未经 Apple 公证，Windows 版未做发布者签名。系统可能要求确认来源。
