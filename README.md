# 网络报文组包工具（Qt 5）

一个纯本地的 Qt 5 Widgets 小工具，用来生成可直接粘贴到发包工具中的十六进制报文。

本次已经构建好的程序位于 `dist/PacketBuilder/PacketBuilder.exe`。运行时请保留该目录中的 DLL 和子目录。

## 功能

- 设置 1～65535 字节的报文长度。
- 按从 0 开始的字节偏移设置 `00`～`FF`。
- 按“字节偏移 + bit 0～7”设置或清除指定位，支持 `2,3,4`、`2-4` 等多位批量操作。
- 可将所选位作为数值字段写入：如 bit `4,5,6` 写入 `3` 对应 `011`，写入 `4` 对应 `100`。
- 表格中直接双击编辑任意字节。
- 鼠标悬停到表格单元格时，显示当前是第几个字节、从 0 开始的偏移，以及 `0x00010001` 格式的 8 位状态（bit 7 到 bit 0）。
- 可自定义字节表每行显示 1～64 个字节。
- 未设置和新扩展的字节默认是 `00`。
- 输出 `0A 2E 3C ...` 格式，并可一键复制。
- 缩短长度会截断尾部，增大长度会保留原有前缀并补零。

位编号采用常见的低位在前规则：`bit 0 = 0x01`，`bit 7 = 0x80`。

## 使用 qmake 构建

在已配置 Qt 5 的命令行中执行：

```powershell
qmake PacketBuilder.pro
nmake
```

如果使用的是 Qt 5 MinGW 套件，将 `nmake` 换为 `mingw32-make`。

## 使用 CMake 构建

```powershell
cmake -S . -B build -DCMAKE_PREFIX_PATH="你的Qt5目录"
cmake --build build --config Release
```

例如 `CMAKE_PREFIX_PATH` 可以是 `C:\Qt\5.15.2\msvc2019_64` 或 `C:\Qt\5.15.2\mingw81_64`，实际路径以本机安装为准。

CMake 会同时生成无额外模块依赖的 `PacketBufferTests`：

```powershell
ctest --test-dir build -C Release --output-on-failure
```

在旧版 MinGW/CMake 无法处理中文源目录时，可以直接使用 qmake 运行测试：

```powershell
cd tests
qmake PacketBufferTests.pro
mingw32-make
.\release\PacketBufferTests.exe
```
