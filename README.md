# 初雪桌面 Snowdesk

让雪落在你的窗口上。用鼠标滚出一个雪球，堆个戴红围巾的雪人；关闭窗口，窗沿上的积雪就会洒下来。

**[下载 Mac 版（Intel 和 Apple 芯片）](https://github.com/berrylucas777-crypto/snowdesk/releases/download/v1.1.0/Snowdesk-macOS-Universal-1.1.zip)**　·　**[下载 Windows 版（x64）](https://github.com/berrylucas777-crypto/snowdesk/releases/download/v1.1.0/Snowdesk-Windows-x64-1.1.exe)**

Mac 支持 macOS 12 及以上，解压后双击 Snowdesk.app。Windows 10 / 11 x64 双击下载的 EXE。两个版本都可离线使用。Mac 使用本地签名，未经 Apple 公证；Windows 版未签名，首次打开可能遇到系统的来源确认。

![三个雪球叠成的雪人站在窗沿彩灯上](media/snowman.png)

### 玩雪

- **滚雪球**　在 Mac 菜单栏点击雪花，或在 Windows 通知区域点击雪人，选择“堆雪人”。按住鼠标横向拖动，球会一边旋转一边变大。在有积雪的地方滚，会留下一道浅痕。也可以在积雪边缘按住 Mac 的 Option 或 Windows 的 Alt，再开始拖动。
- **堆雪人**　在窗沿上方松手，底座会落在窗沿上。在窗口下方松手，底座会落到桌面底边。再滚两个球，分别拖到已有雪球的上方，看到雪晶提示后松手。第三个雪球落稳后会出现围巾，开启彩灯时还会戴上圣诞帽。
- **扬雪与投掷**　横向扫过飘雪，附近雪花会被带偏。在“堆雪人”模式中轻点一下，会从下方抛出一个雪球，落到窗沿或地面时会溅起雪粉。
- **关窗落雪**　让雪落在主屏上最前方的普通窗口顶沿。关闭或最小化窗口后，那一层积雪会散落，窗沿雪人也会碎成雪团。

![关窗后雪粒从原来的窗沿掉落](media/snowfall.png)

### 调整与退出

菜单里可以切换三档雪量、暂停飘雪、开关圣诞装饰或清雪。玩雪模式中点击“取消堆雪人”或闲置约 30 秒即可恢复点击桌面，完成雪人后也会自动恢复。选择“退出初雪桌面”，雪花、雪人和彩灯随程序一起消失。

本版在主屏幕显示。Mac 已在 Apple 芯片设备上实际运行并验证堆雪人与关窗效果。Windows 包已交叉编译，尚未在 Windows 真机上验证。

### 从源码构建

Mac 安装 Xcode Command Line Tools 后运行 `./build-mac.sh`。Windows 在装有 MinGW-w64 GCC 和 windres 的命令提示符中运行 `build-windows.cmd`。产物位于 `build` 目录。
