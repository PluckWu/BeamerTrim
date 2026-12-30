"""Integration checks for the same native trim() used by the GUI."""
from pathlib import Path
import subprocess
from tempfile import TemporaryDirectory
import pymupdf as pdf

ROOT = Path(__file__).resolve().parents[1]
DRIVER = ROOT / "build/Release/trim-test.exe"


def run(*args, ok=True):
    result = subprocess.run([DRIVER, *args], capture_output=True, text=True, timeout=30)
    assert result.returncode in (0,) if ok else result.returncode in (1, 2, 3, 4), result
    return result.stdout.strip()


def compare(source, target):
    with pdf.open(source) as original, pdf.open(target) as trimmed:
        assert len(trimmed) == 4
        for index, page in enumerate([0, 2, 5, 8]):
            a, b = original[page], trimmed[index]
            assert a.get_pixmap().digest == b.get_pixmap().digest
            assert a.get_text() == b.get_text()


with TemporaryDirectory() as tmp:
    root = Path(tmp)
    source = root / "斐波那契 数列.PDF"
    fixture = (ROOT / "tests/pres1.pdf").read_bytes()
    source.write_bytes(fixture)
    out = root / "输出 folder"
    out.mkdir()
    assert run(source) == "9 4"
    first = root / "斐波那契 数列_trimmed.pdf"
    compare(source, first)
    previous = first.read_bytes()
    assert run(source) == "9 4"
    compare(source, root / "斐波那契 数列_trimmed (2).pdf")
    assert first.read_bytes() == previous and source.read_bytes() == fixture
    assert run(source, out) == "9 4"
    compare(source, out / first.name)
    run(source, root / "missing", ok=False)

    with pdf.open(source) as doc:
        doc.xref_set_key(doc.pdf_catalog(), "PageLabels", "null")
        doc.save(root / "unlabelled.pdf")
        doc.save(root / "locked.pdf", encryption=pdf.PDF_ENCRYPT_AES_256,
                 owner_pw="owner", user_pw="reader")
    assert run(root / "unlabelled.pdf") == "9 4"
    compare(source, root / "unlabelled_trimmed.pdf")
    run(root / "locked.pdf", ok=False)
    assert not (root / "locked_trimmed.pdf").exists()

    with pdf.open() as doc:
        for text in ("Alpha", "Alpha + beta", "Gamma", "", ""):
            page = doc.new_page()
            if text:
                page.insert_text((90, 90), text)
        doc.set_page_labels([{"startpage": 0, "style": "D"}])
        doc.save(root / "plain.pdf")
    assert run(root / "plain.pdf") == "5 4"
    with pdf.open(root / "plain_trimmed.pdf") as doc:
        assert doc[0].get_text().strip() == "Alpha + beta"
    with pdf.open() as doc:
        doc.new_page()
        doc.save(root / "one.pdf")
    assert run(root / "one.pdf") == "1 1"
    assert (root / "one.pdf").read_bytes() == (root / "one_trimmed.pdf").read_bytes()
    (root / "bad.pdf").write_bytes(b"not a PDF")
    run(root / "bad.pdf", ok=False)
    assert not (root / "bad_trimmed.pdf").exists()
    assert not list(root.rglob("*.tmp"))
print("Native PDF checks passed.")
