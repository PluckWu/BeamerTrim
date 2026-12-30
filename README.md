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

<p align="center"><strong>English</strong> &nbsp;·&nbsp; <a href="README.zh-CN.md">简体中文</a></p>

<p align="center">
  Keep the final overlay of each LaTeX Beamer slide in a new PDF.
</p>

<p align="center">
  <a href="https://github.com/PluckWu/BeamerTrim/releases/latest/download/BeamerTrim.exe"><strong>Download BeamerTrim.exe</strong></a> &nbsp;·&nbsp; Windows 10/11 x64 &nbsp;·&nbsp; 400.5 KiB
</p>

<p align="center"><img src="docs/window-en.jpg" alt="BeamerTrim with a PDF drop area, output folder and Trim button" width="411" /></p>

## Trim a PDF

1. Run **BeamerTrim.exe** and drop a PDF into the window, or click to choose one.
2. Leave **Same folder as PDF** selected, or click the folder to choose another location.
3. Click **Trim**. The button briefly shows the page count before and after trimming. Hover over it to see the saved path.

`lecture.pdf` becomes `lecture_trimmed.pdf`. If that name is taken, BeamerTrim adds a number. The original stays untouched. Everything runs locally in one executable, with no installation or Python runtime. The interface uses Windows system fonts and follows the Windows display language (Simplified Chinese or English).

## Which pages stay?

The [sample deck](tests/pres1.pdf) has nine pages. BeamerTrim keeps **1, 3, 6 and 9**, copying the original PDF pages so text and formulas stay sharp.

BeamerTrim uses constant PDF page labels to locate frame boundaries. If those are missing, it compares adjacent text sequences. Check the result for slides with changing diagrams or content that disappears on later overlays. Earlier states can contain information absent from the final page. Bookmarks and internal navigation may change. Encrypted PDFs are unsupported.

## Build

With Visual Studio 2022 C++ Build Tools, the Windows SDK and CMake installed, run `.\build.ps1` in PowerShell. The first build fetches [PDFio](https://github.com/michaelrsweet/pdfio) and [zlib](https://github.com/madler/zlib), verifies the archives and links them statically. The output is `dist\BeamerTrim.exe`.

Optional regression tests require Python and PyMuPDF.

```powershell
.\build.ps1 -Test
```

## Credits

Based on Joo-Hyun Kim’s [latex-beamer-pdf-trimmer](https://github.com/pauljoohyunkim/latex-beamer-pdf-trimmer). This Windows version reimplements the trimming logic in C++ and uses the original project's [Beamer example](tests/pres1.tex) for regression tests.

[MIT license](LICENSE) · [Third-party notices](src/dependencies.txt)
