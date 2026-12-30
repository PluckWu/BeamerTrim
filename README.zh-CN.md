<h1 align="center">
  <img src="docs/icon.svg" width="56" height="56" align="absmiddle" alt="" />
  &nbsp;BeamerTrim
</h1>

<p align="center">
  <a href="https://github.com/PluckWu/BeamerTrim/stargazers"><img alt="GitHub stars" src="https://img.shields.io/github/stars/PluckWu/BeamerTrim?style=flat&amp;color=292929" /></a>
  <a href="https://github.com/PluckWu/BeamerTrim/releases/latest"><img alt="Release" src="https://img.shields.io/github/v/release/PluckWu/BeamerTrim?label=release&amp;color=292929" /></a>
  <img alt="Windows x64" src="https://img.shields.io/badge/Windows-x64-292929" />
  <img alt="Portable EXE" src="https://img.shields.io/badge/EXE-portable-292929" />
  <a href="LICENSE"><img alt="MIT license" src="https://img.shields.io/badge/license-MIT-292929" /></a>
</p>

<p align="center"><a href="README.md">English</a> &nbsp;·&nbsp; <strong>简体中文</strong></p>

<p align="center">
  去掉 LaTeX Beamer 课件里的逐步动画页，每组只保留最后一页，另存为新 PDF。
</p>

<p align="center">
  <a href="https://github.com/PluckWu/BeamerTrim/releases/latest/download/BeamerTrim.exe"><strong>下载 BeamerTrim.exe</strong></a> &nbsp;·&nbsp; Windows 10/11 x64 &nbsp;·&nbsp; 400.5 KiB
</p>

<p align="center"><img src="docs/window.jpg" alt="BeamerTrim 的 PDF 拖放区、输出目录和 Trim 按钮" width="411" /></p>

## 使用方法

1. 双击 **BeamerTrim.exe**，拖入 PDF，或点击选择文件。
2. 默认保存在原文件所在目录。点击左下角的文件夹可另选目录。
3. 点击 **Trim**。完成后，按钮会短暂显示处理前后的页数，鼠标悬停即可查看保存路径。

例如，`课件.pdf` 会生成 `课件_trimmed.pdf`。同名文件已存在时自动加编号，原文件保持不变。整个程序只有一个 EXE，免安装，无需 Python，所有处理都在本机完成。界面使用 Windows 自带字体，跟随系统显示语言切换简体中文和英文。

## 哪些页会保留？

以仓库里的 [9 页示例课件](tests/pres1.pdf) 为例，处理后保留第 **1、3、6、9** 页。程序直接复制原 PDF 页面，文字和公式会保留原有清晰度。

程序优先根据 PDF 中固定的页码标签分组，缺少这类标签时会比较相邻页的文字序列。如果图表逐步变化，或前一步的内容会在后面消失，请核对输出，最后一页可能没有包含全部信息。书签和内部跳转可能发生变化。暂不支持加密 PDF。

## 从源码构建

安装 Visual Studio 2022 C++ 生成工具、Windows SDK 和 CMake，在 PowerShell 中运行 `.\build.ps1`。首次构建会下载并校验 [PDFio](https://github.com/michaelrsweet/pdfio) 和 [zlib](https://github.com/madler/zlib) 源码，静态链接后生成 `dist\BeamerTrim.exe`。

如需运行回归测试，请安装 Python 和 PyMuPDF。

```powershell
.\build.ps1 -Test
```

## 致谢

本项目基于 Joo-Hyun Kim 的 [latex-beamer-pdf-trimmer](https://github.com/pauljoohyunkim/latex-beamer-pdf-trimmer) 开发。Windows 版用 C++ 重新实现了裁剪逻辑，并沿用原项目的 [Beamer 示例](tests/pres1.tex) 做回归测试。

[MIT 许可证](LICENSE) · [第三方许可声明](src/dependencies.txt)
