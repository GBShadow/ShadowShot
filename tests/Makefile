CC = gcc
PYTHON ?= python
CFLAGS = -std=c99 -Wall -Wextra -Itests/include -I.
BUILD_DIR = tests/build
EXE = $(BUILD_DIR)/test_bitmap

.PHONY: test sanitize clean
test: $(EXE) $(BUILD_DIR)/test_capture $(BUILD_DIR)/test_filename $(BUILD_DIR)/test_pbp_header $(BUILD_DIR)/test_sfo $(BUILD_DIR)/test_pbp_write $(BUILD_DIR)/test_loop $(BUILD_DIR)/test_pbp_integration $(BUILD_DIR)/test_logger $(BUILD_DIR)/test_minini $(BUILD_DIR)/test_sha1_gameid $(BUILD_DIR)/test_png
	$(EXE) $(TEST_ARGS)
	$(EXE) --dump $(BUILD_DIR)/sample_8888.bmp
	$(PYTHON) tests/verify_bmp.py $(BUILD_DIR)/sample_8888.bmp
	$(BUILD_DIR)/test_capture
	$(BUILD_DIR)/test_filename
	$(BUILD_DIR)/test_pbp_header
	$(BUILD_DIR)/test_sfo
	$(BUILD_DIR)/test_pbp_write
	$(BUILD_DIR)/test_loop
	$(BUILD_DIR)/test_pbp_integration
	$(BUILD_DIR)/test_logger
	$(BUILD_DIR)/test_minini
	$(BUILD_DIR)/test_sha1_gameid
	$(BUILD_DIR)/test_png
	$(BUILD_DIR)/test_png --dump $(BUILD_DIR)/sample_8888.png
	$(PYTHON) tests/verify_png.py $(BUILD_DIR)/sample_8888.png

$(EXE): tests/test_bitmap.c bitmap.c bitmap.h tests/include/pspkernel.h tests/include/pspdisplay.h
	$(PYTHON) -c "import os; os.makedirs('$(BUILD_DIR)', exist_ok=True)"
	$(CC) $(CFLAGS) tests/test_bitmap.c bitmap.c -o $(EXE)

$(BUILD_DIR)/test_capture: tests/test_capture.c tests/extract_capture.py main.c
	$(PYTHON) -c "import os; os.makedirs('$(BUILD_DIR)', exist_ok=True)"
	$(PYTHON) tests/extract_capture.py
	$(CC) $(CFLAGS) tests/test_capture.c -o $(BUILD_DIR)/test_capture

$(BUILD_DIR)/test_filename: tests/test_filename.c tests/extract_capture.py main.c
	$(PYTHON) -c "import os; os.makedirs('$(BUILD_DIR)', exist_ok=True)"
	$(PYTHON) tests/extract_capture.py
	$(CC) $(CFLAGS) tests/test_filename.c -o $(BUILD_DIR)/test_filename

$(BUILD_DIR)/test_pbp_header: tests/test_pbp_header.c tests/extract_capture.py pbp.c
	$(PYTHON) -c "import os; os.makedirs('$(BUILD_DIR)', exist_ok=True)"
	$(PYTHON) tests/extract_capture.py
	$(CC) $(CFLAGS) tests/test_pbp_header.c -o $(BUILD_DIR)/test_pbp_header

$(BUILD_DIR)/test_sfo: tests/test_sfo.c sfo.c sfo.h
	$(PYTHON) -c "import os; os.makedirs('$(BUILD_DIR)', exist_ok=True)"
	$(CC) $(CFLAGS) tests/test_sfo.c sfo.c -o $(BUILD_DIR)/test_sfo

$(BUILD_DIR)/test_pbp_write: tests/test_pbp_write.c tests/extract_capture.py main.c pbp.c logger.c
	$(PYTHON) -c "import os; os.makedirs('$(BUILD_DIR)', exist_ok=True)"
	$(PYTHON) tests/extract_capture.py
	$(CC) $(CFLAGS) tests/test_pbp_write.c pbp.c logger.c -o $(BUILD_DIR)/test_pbp_write

$(BUILD_DIR)/test_loop: tests/test_loop.c tests/extract_capture.py main.c
	$(PYTHON) -c "import os; os.makedirs('$(BUILD_DIR)', exist_ok=True)"
	$(PYTHON) tests/extract_capture.py
	$(CC) $(CFLAGS) tests/test_loop.c -o $(BUILD_DIR)/test_loop

$(BUILD_DIR)/test_pbp_integration: tests/test_pbp_integration.c pbp.c sfo.c logger.c
	$(PYTHON) -c "import os; os.makedirs('$(BUILD_DIR)', exist_ok=True)"
	$(CC) $(CFLAGS) tests/test_pbp_integration.c pbp.c sfo.c logger.c -o $(BUILD_DIR)/test_pbp_integration

$(BUILD_DIR)/test_logger: tests/test_logger.c logger.c logger.h
	$(PYTHON) -c "import os; os.makedirs('$(BUILD_DIR)', exist_ok=True)"
	$(CC) $(CFLAGS) tests/test_logger.c logger.c -o $(BUILD_DIR)/test_logger

$(BUILD_DIR)/test_minini: tests/test_minini.c minIni.c minIni.h minGlue.h
	$(PYTHON) -c "import os; os.makedirs('$(BUILD_DIR)', exist_ok=True)"
	$(CC) $(CFLAGS) -DNDEBUG -DINI_READONLY -DINI_FILETYPE=SceUID -DPORTABLE_STRNICMP -DINI_NOFLOAT tests/test_minini.c minIni.c -o $(BUILD_DIR)/test_minini

$(BUILD_DIR)/test_sha1_gameid: tests/test_sha1_gameid.c pbp.c sfo.c logger.c
	$(PYTHON) -c "import os; os.makedirs('$(BUILD_DIR)', exist_ok=True)"
	$(CC) $(CFLAGS) tests/test_sha1_gameid.c pbp.c sfo.c logger.c -o $(BUILD_DIR)/test_sha1_gameid

$(BUILD_DIR)/test_png: tests/test_png.c png.c png.h bitmap.c bitmap.h
	$(PYTHON) -c "import os; os.makedirs('$(BUILD_DIR)', exist_ok=True)"
	$(CC) $(CFLAGS) tests/test_png.c png.c bitmap.c -o $(BUILD_DIR)/test_png

sanitize:
	$(MAKE) -f tests/Makefile BUILD_DIR=tests/build-sanitize CFLAGS="$(CFLAGS) -fsanitize=address,undefined -fno-omit-frame-pointer" test

clean:
	$(PYTHON) -c "import shutil; shutil.rmtree('$(BUILD_DIR)', ignore_errors=True)"
