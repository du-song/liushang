# SPDX-License-Identifier: AGPL-3.0-only
# Both the panel and the device share generated score and font headers.
.NOTPARALLEL:
.PHONY: all prepare generator sim test firmware package dist
all: sim

prepare:
	python3 tools/prepare.py

generator: prepare
	cd generator && bash compile.sh && python3 pack.py

sim: generator
	bash tools/sim.sh

.PHONY: rfm1
rfm1: sim
	python3 rfm1/build.py

test: sim
	python3 upstream/src/tools/sizhu_engine.py
	python3 upstream/src/sizhu-engine/tools/check.py --felucca upstream/src
	python3 tools/voices_test.py
	$(CC) -std=c99 -O2 -Wall -Wextra -Werror tools/scenery_test.c -o .build/scenery-test
	.build/scenery-test
	$(CC) -std=c11 -O2 -Wall -Wextra -Werror tools/slot_test.c -o .build/slot-test
	.build/slot-test
	$(CC) -std=c11 -O2 -Wall -Wextra -Werror -Iupstream/src/firmware tools/resume_test.c -o .build/resume-test
	.build/resume-test
	python3 tools/collection_test.py
	$(CC) -std=c11 -O2 -Wall -Wextra -Werror -Wno-unused-function -I.build tools/arrangement_test.c -o .build/arrangement-test
	.build/arrangement-test
	node sim/check.cjs
	node sim/panel-test.cjs
	node sim/share-test.cjs
	cd generator && node check.cjs

firmware package: prepare
	mkdir -p .build
	cd generator && python3 pack.py
	node tools/score.cjs
	python3 tools/font.py
	python3 tools/device.py $(if $(filter package,$@),--package)

SIZHU_WEB ?= ../sizhu-web
INSTALLER := $(SIZHU_WEB)/web/installer

dist: sim package
	mkdir -p dist
	cp Liushang-FM1.html Liushang-source.zip dist/
	cp .build/liushang-ls10.fwsc .build/SHA256SUMS dist/
	node tools/lcd.cjs
	python3 "$(INSTALLER)/build.py"
	node "$(INSTALLER)/test.cjs"

.PHONY: test-install
test-install: dist
	$(CC) -std=c11 -O2 -Wall -Wextra -Werror tools/slot_test.c -o .build/slot-test
	.build/slot-test
	$(CC) -std=c11 -O2 -Wall -Wextra -Werror -Iupstream/src/firmware tools/update_test.c -o .build/update-test
	.build/update-test
	node tools/lcd.cjs --update
	$(CC) -std=c11 -O2 -Iupstream/src/firmware tools/flash_test.c -o .build/flash-test
	node "$(INSTALLER)/transfer.cjs"
