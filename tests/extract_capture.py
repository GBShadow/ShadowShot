from pathlib import Path

source = Path('main.c').read_text(encoding='utf-8')
start = source.index('int take_shot(')
end = source.index('\nstatic int valid_picture_format(', start)
Path('tests/build/take_shot.inc').write_text(source[start:end], encoding='utf-8')
start = source.index('static int valid_picture_format(')
end = source.index('\nint get_eboot_gameid(', start)
Path('tests/build/filename.inc').write_text(source[start:end], encoding='utf-8')
