"""Link regressions must fail even when the ignored files exist locally."""
from pathlib import Path
import subprocess
import sys
import tempfile

script = Path(__file__).resolve().parents[1] / 'scripts/check-links.py'
with tempfile.TemporaryDirectory() as tmp:
    root = Path(tmp)
    subprocess.run(['git', 'init', '-q'], cwd=root, check=True)
    (root / '.gitignore').write_text('local-only/\n')
    (root / 'local-only').mkdir()
    (root / 'local-only/example.mp4').touch()
    (root / 'out').mkdir()
    (root / 'out/example.mp4').touch()
    (root / 'docs').mkdir()
    (root / 'docs/演示 1.mp4').touch()
    (root / 'docs/test.md').write_text('## 如何构建\n')
    readme = root / 'README.md'
    valid = ('[视频](docs/演示%201.mp4)\n[说明](docs/test.md#如何构建)\n'
             '[docs](docs/)\n[站点](https://example.org/)\n```\n[代码](fake)\n```\n')
    readme.write_text(valid)
    args = [sys.executable, str(script), '--root', str(root)]
    subprocess.run(args, stdout=subprocess.DEVNULL, check=True)
    readme.write_text(valid + '[本地](local-only/example.mp4)\n[目录](local-only/)\n'
                      '![临时](out/example.mp4)\n[坏链接](docs/test.md#错误)\n'
                      '[找不到](missing.png)\n[越界](../escape)\n')
    error = subprocess.run(args, capture_output=True, text=True)
    assert error.returncode and error.stderr.count('ignored or build-only') == 3, error.stderr
    assert all(reason in error.stderr for reason in ['[missing heading]', '[missing]', '[outside project]'])
print('PASS Markdown links, images, headings, encoded paths, ignored files and directories')
