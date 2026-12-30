from pathlib import Path

source = Path('main.c').read_text(encoding='utf-8')
start = source.index('int take_shot(')
end = source.index('\nint update_filename(', start)
Path('tests/build/take_shot.inc').write_text(source[start:end], encoding='utf-8')
